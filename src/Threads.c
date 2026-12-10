#include "Threads.h"

#include <errno.h>
#include <fcntl.h>
#include <pthread.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
#include <sys/wait.h>

#include "datacenter_utils.h"

/**
 * @brief Simplesmente liberta um thread antes da sua morte. Sempre deve ser executado que um thread do sistema termine
 * @param p Deve ser um datacenter
 */
static void releaseSlot(void *p) {
	DataCenter *dc = p;
	pthread_mutex_lock(&dc->threadCreationMutex);
	dc->availableThreads++;
	pthread_mutex_unlock(&dc->threadCreationMutex);
}
void* configLoaderThread(void* args)
{
    ConfigLoaderArgs* configArgs = args;
    //Criação do path completo
    char configFilePath[MAX_PATH_SIZE];
    if (snprintf(configFilePath, sizeof(configFilePath), "%s/%s",configArgs->inputDir, configArgs->name) >= (int)sizeof(configFilePath)) {
        fprintf(stderr, "Path too long in %s\n",    configArgs->inputDir);
        return NULL;
    }
    //Verificar que é um ficheiro e nao um diretorio
    if (!file_exists(configFilePath)) return NULL;
    int configFD = open(configFilePath, O_RDONLY);
    if (configFD < 0) {
        fprintf(stderr, "Error opening file %s: %s\n", configFilePath, strerror(errno));
        return NULL;
    }
    //Uma vez o file descriptor obtido agora é so usra as funções par ler comandos que ja existem
    process_fd(configFD,configArgs->dc);
    close(configFD);
    return NULL;
}
/**
 * @brief Esta função "substitue" a criação de um thread pois é ela quem realmente chama á função dada para o thread
 * Mas entre tanto garante a libertação de thread no sistema antes da sua destruição. É como uma função que simplifica a notificação do fim de um thread ao datacenter.
 * @param p informação nevcessaria para criar um thread e notifica-lo no sistema.
 */
static void* threadWrapper(void *p) {
	ThreadCreationArgs a = *(ThreadCreationArgs *)p;//Copia so o conteudo
	free(p);
	void *r = NULL;
	//Isto faz com que o thread chame a funñçao releaseSlot durante o cleanup. Assim quando o thread termina de forma nao esperada garante-se um correto controlo do numero de threads ativos.
	//Isto +e necessario pois se o thread utilizar pthread_exit o pthread_cancel nçao se garante o controlo do numero de threads existentes
	pthread_cleanup_push(releaseSlot, a.dc);
	r = a.func(a.arg);

	//Chama ao tal cleanup, releaseSlot
	pthread_cleanup_pop(1);
	return r;
}
int askDataCenterThread(DataCenter* dc,pthread_t* tid,void *(*func) (void *),void* args) {
	pthread_mutex_lock(&dc->threadCreationMutex);
	if (dc->availableThreads <= 0) {
		pthread_mutex_unlock(&dc->threadCreationMutex);
		return -1;
	}


	ThreadCreationArgs* a = malloc(sizeof(ThreadCreationArgs));
	if (!a)
	{
		pthread_mutex_unlock(&dc->threadCreationMutex);
		return -2;
	}
	dc->availableThreads--;//Se faz a resserva logo
	pthread_mutex_unlock(&dc->threadCreationMutex);
	a->dc = dc;
	a->func = func;
	a->arg = args;
	if (pthread_create(tid,NULL,threadWrapper,a) != 0) {
		free(a);
		pthread_mutex_lock(&dc->threadCreationMutex);
		dc->availableThreads++;//Se faz a resserva logo
		pthread_mutex_unlock(&dc->threadCreationMutex);
		return -2;
	}
	return 1;
}

void* waitingThread(void* arg) {
	DataCenter *dc = arg;
	while (1) { //Unicamente para quando o datacenter finalizar
		//Dormir o thread
		pthread_mutex_lock(&dc->lock);
		while (dc->running_vms == 0 && !dc->shutting_down) pthread_cond_wait(&dc->cond, &dc->lock); //Unicamente vai ser acordado durante a criação de um processo de uma VM OU na finalização do thread principal

		//Caso em que o thread principal anuncia o fim da execução
		if (dc->running_vms == 0 && dc->shutting_down) {
			pthread_mutex_unlock(&dc->lock);
			return NULL;
		}
		pthread_mutex_unlock(&dc->lock);
		//esta parte do cdigo apenas acontece se existe pelo menos 1 vm em execução pelo que ficamos em modo espera de esse processo
		int status;
		pid_t pid = wait(&status);
		//Existe uma condição pela qual este wait pode parar sem nenhuma VM ter terminado o seu processo
		//	Quando existe uma chamada a removeDir este wait poderia chegar a acordar no fim dessa chamada
		//	De momento o unico problmea que isso pode causar é um falso sinal de erro na propia chamada de removeDir
		if (pid < 0) {
			struct timespec ts = { .tv_sec = 0, .tv_nsec = 1000000 }; // 1 ms
			nanosleep(&ts, NULL);
			continue;
		}
		//Temos de garantir que as reservações nao estão a mudar
		pthread_mutex_lock(&dc->lock);
		//Obter a vm e a reservação
		Reservation* reservation;
		VM* vm;
		getDatacenterInfoFromPID(dc,pid,&reservation,&vm);
		if (vm ==NULL || reservation == NULL) {
			//Neste caso wait recebeu o fim de um processo que nao corresponde ao de nenhuma VM pelo que simplesmente volta-se ao inicio do while
			pthread_mutex_unlock(&dc->lock);
			continue;
		}
		pthread_cond_signal(&dc->alarmCond);
		if (WIFSIGNALED(status)) {
			fprintf(stderr, "VM %s terminated by signal %d\n", vm->id, WTERMSIG(status));
		} else if (WIFEXITED(status)) {
		#ifdef _DEBUG
			fprintf(stderr, "VM %s exited with code %d\n", vm->id, WEXITSTATUS(status));
			#else
			if (WEXITSTATUS(status) != 0)
				fprintf(stderr, "VM %s exited with code %d\n", vm->id, WEXITSTATUS(status));
#endif
		}
		vm->state = VM_STATE_TERMINATED;
		vm_release(vm);
		dc->running_vms--;
		reservation->running_vms--;
		if (reservation->running_vms <= 0) {
			reservation->state = RES_STATE_FINISHED;
			reservation_destroy(dc, reservation);   // invalida 'res'; não o uses depois
		}
		pthread_cond_broadcast(&dc->cond); //Notificar ao thread principal que um processo de uma VM terminou
		pthread_mutex_unlock(&dc->lock);
	}
}

void* alarmThread(void* arg)
{
	DataCenter* dc = arg;
	//O thread vai esperar o tempo minimo em que é precisso chamar algum signal ou ate haver alguma mudança na lista de reservas (alguma reserva foi destruida ou executada)
	//quando o thread acorda procura se existe alguma reserva que deva chamar o signal

	pthread_mutex_lock(&dc->lock);
	while (!dc->shutting_down) {
		struct timespec now, nextToDie;
		clock_gettime(CLOCK_MONOTONIC, &now);
		int found = 0;

		//Procurar quais reservations deviam morrer e qual deve ser a proxima em morrer
		for (size_t i = 0; i < dc->num_reservations; i++) {
			Reservation* res = dc->reservations[i];
			if (res->state != RES_STATE_RUNNING || res->killPhase == KILL_SENT) continue;
			if (res->maxTime+res->runTime <= now.tv_sec) //Se o tempo de criação + o tempo maximo que pode viver for menor ao tempo real
			{
				sendSignalToReservation(res);
			}
			if (!found || res->maxTime+res->runTime < nextToDie.tv_sec) //Se o tempo em que a reserve deve morrer for menor ao da mais proxima a morrer encontrada
			{
				nextToDie.tv_sec = res->maxTime+res->runTime;
				nextToDie.tv_nsec = 0;
				found = 1;
			}
		}
		if (found)
		{
			pthread_cond_timedwait(&dc->alarmCond, &dc->lock, &nextToDie); //Esperar ate alguma outra morrer ou ser destruida ou ate o tempo necessario passar
		} else
		{
			pthread_cond_wait(&dc->alarmCond, &dc->lock); //Não ha nenhuma reserva em modo running, então esperar ate aparecer alguma
		}
	}
	pthread_mutex_unlock(&dc->lock);
	return NULL;
}

void* clientWorker(void* arg) {
	DataCenter* dc = arg;
	Client c;
	while (getClient(&dc->clientsBuffer, &c)) {
		//Agora que o cliente esta a ser gerido por um thread anuncia-se ao cliente que ficopu conectado
		char response[CONNECT_RESPONSE_SIZE];
		pthread_mutex_lock(&dc->lock);
		encodeConnectionResponse(response,0,dc->num_servers,dc->servers[0].total.ram,dc->servers[0].total.disk,dc->servers[0].total.cpu); //Todos os servers tem a mesma capacidade de recursos então nao tem problema
		pthread_mutex_unlock(&dc->lock);
		if (write_all(c.resp_fd, response, sizeof(response)) <0){
			close(c.resp_fd);
			close(c.req_fd);
			//Se o write falhar o read do cliente devolve 0
			continue;
		}
		printf("Cliente %d conectado.\n", c.id);
		c.connected = 1;
		while (c.connected) { //Ciclo de esperar a mensagem e processar ate o cliente solicitar o fecho
			int op = waitForClientMessage(&c);
			processClientMessage(dc, &c, op); //Quando o cliente fica desconectado simplesmente passa-se a esperar o proximo cliente
		}
	}
	#ifdef _DEBUG
	printf("Cliente desconectado.\n");
	#endif
	return NULL;
}