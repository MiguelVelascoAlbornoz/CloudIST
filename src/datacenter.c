
#include "datacenter.h"
#include "datacenter_utils.h"
#include "utils/vector.h"
#include "MessageProcessor.h"


#include <dirent.h>
#include <stdio.h>
#include <time.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <fcntl.h>
#include <stdnoreturn.h>
#include <unistd.h>
#include <sys/stat.h>

#include "Threads.h"


void datacenter_init(DataCenter *dc) {
  dc->servers = NULL;
  dc->num_servers = 0;
  dc->running_vms = 0;
  dc->availableThreads = 0;
  dc->num_vm_types = 0;
  dc->shutting_down = 0;
  dc->maxThreads = 0;
  dc->num_reservations = 0;
  dc->configured = 0;

}

void closeSession(DataCenter* dc, Client*client)
{
  close(client->req_fd);
  close(client->resp_fd);
  client->req_fd = -1;
  client->resp_fd = -1;
  client->connected = 0;
  pthread_mutex_lock(&dc->lock);
  for (size_t i = 0; i < dc->num_reservations; ) {
    Reservation *res = dc->reservations[i];
    if (res->client.id != client->id) { i++; continue; }
    if (res->state == RES_STATE_PENDING && res->running_vms == 0) {
      reservation_destroy(dc, res);   // no incrementar i
      continue;
    }
    res->client.connected = 0;
    res->client.req_fd = res->client.resp_fd = -1;
    i++;
  }
  pthread_mutex_unlock(&dc->lock);
  printf("Cliente %d desconectado.\n",client->id);
}

void processClientMessage(DataCenter* dc, Client* client, int opcode)
{
  switch (opcode)
  {
  case DEFINE_OP_CODE:
    {
      ressolveDefine(dc, client);
      break;
    }
  case RESERVE_OP_CODE:
    {
      ressolveReserve(dc, client);
      break;
    }
  case RUN_OP_CODE:
    {
      resolveRun(dc, client);
      break;
    }
  case LIST_OP_CODE:
    {
      resolveList(dc, client);
      break;
    }
  default:
    closeSession(dc,client);
    break;
  }
}

void waitForConnection(DataCenter* dc,Client* client)
{
  while (1)
  {
    //Ficar a espera de algum cliente escrever
    char buffer[CONNECT_REQUEST_SIZE];
    int bytes;
    do
    {
      bytes = read(dc->registerFd,buffer, sizeof(buffer));
    } while (bytes < 0  && errno == EINTR);
    //Mensagem invalida, tenta outra vez
    //Nem vale a pena mandar alguma resposta
    if (bytes != CONNECT_REQUEST_SIZE || buffer[0] != CONNECT_OP_CODE){ continue;}
    //Interpretar a resposta
    char req_pipe_path[MAX_PIPE_PATH_LENGTH];
    char resp_pipe_path[MAX_PIPE_PATH_LENGTH];
    unsigned int client_id;
    pid_t pid;
    decodeConnectionRequest(buffer+1 /*Tirar o opcode*/,req_pipe_path,resp_pipe_path,&client_id,&pid);
    //Uma vez a mensagem foi interpretada obtemos os files descriptors do cliente
    //Entanto isto, o cliente fica a espera do server fazer open a ambos fd
    int req_fd = open(req_pipe_path, O_RDONLY | O_CLOEXEC);
    if (req_fd < 0) continue;

    int resp_fd = open(resp_pipe_path, O_WRONLY |  O_CLOEXEC);
    if (resp_fd < 0)
    {
      close(req_fd);
      continue;
    }

    //Não se manda resposta nenhum pois podem nao haver threads diposniveis, então o server agora fica a espera

    client->req_fd = req_fd;
    client->resp_fd = resp_fd;
    client->id = client_id;
    client->connected = 0;
    client->pid = pid;

    return;
  }
}

int waitForClientMessage(Client* client){
  char opcode = 0;

  if (read_all(client->req_fd, &opcode, sizeof(char)) != 1)
  {
    fprintf(stderr,"Cliente com o id %d desconectado (read fail)\n",client->id);
    return DISCONNECT_OP_CODE;
  }

  if (opcode < 1 || opcode > OPERATIONS_COUNT) return DISCONNECT_OP_CODE;
  return opcode;
}

void datacenter_destroy(DataCenter *dc) {
  unlink(dc->fifoPath);
  close(dc->registerFd);
  if (dc->clientsWorkers.data) {
    closeClientsBuffer(&dc->clientsBuffer);
    for (int i = 0; i < dc->numWorkers; i++)
      pthread_join(*(pthread_t*)getAtVector(&dc->clientsWorkers, i), NULL);
    destroyVector(&dc->clientsWorkers);   // pone data = NULL
  }
  if (dc->clientsBuffer.onlineClients.data) destroyVector(&dc->clientsBuffer.onlineClients);
  destroyLinkedList(&dc->clientsBuffer.clientsQueue);
  pthread_mutex_destroy(&dc->threadCreationMutex);
  pthread_mutex_destroy(&dc->lock);
  pthread_mutex_destroy(&dc->clientsBuffer.lock);
  pthread_cond_destroy(&dc->clientsBuffer.canGetItem);
  pthread_cond_destroy(&dc->cond);
  pthread_cond_destroy(&dc->alarmCond);
  pthread_mutex_destroy(&dc->alarmLock);
  if (path_exists(CLOUDIST_ROOT))
  {
    if (!removeDir(CLOUDIST_ROOT))
    {
      fprintf(stderr, "Error removing temporary files.\n");
    }
  }
  while (dc->num_reservations > 0)
    reservation_destroy(dc, dc->reservations[0]);
  for (size_t i = 0; i < dc->num_servers; i++) {
    for(size_t j = 0; j < dc->servers[i].num_hosted_vms; j++){
      free(dc->servers[i].hosted_vms[j]);
    }
  }
  free(dc->servers);
}


int datacenter_configure(DataCenter *dc, size_t num_servers, Resources *resources){

  if(dc->configured){
    fprintf(stderr, "Data Center is already configured!\n");
    return 1;
  }


  //Remove tmp dirs if exist
  if (path_exists(CLOUDIST_ROOT))
  {
    if  (!removeDir(CLOUDIST_ROOT))
    {
      fprintf(stderr, "Error removing last execution temporary files.\n");
      return 1;
    }
  }
  //Make fifo
  unlink(dc->fifoPath);
  if (mkdir(CLOUDIST_ROOT, 0777) < 0 && errno != EEXIST) //Criação do path caso nao exista
  {
    printf("%d\n",errno);
    fprintf(stderr,"Erro na criação do root path");
    return 1;
  }
  if (mkfifo(dc->fifoPath, 0777)<0)
  {
    fprintf(stderr, "Erro na criação do fifo.\n");

    return 1;
  }
  printf("regitser pipe aberto.\n");
  dc->registerFd = open(dc->fifoPath, O_RDWR | O_CLOEXEC); //Nao fica bloquiado
  if (dc->registerFd < 0)
  {
    fprintf(stderr, "Erro na abertura do fifo.\n");
    return 1;
  }
  if (num_servers == 0 || resources->ram == 0 || resources->disk == 0 || resources->cpu <= 0.0 ) {
    fprintf(stderr, "Invalid configuration values.\n");
    return 1;
  }
  dc->servers = (Server*)malloc(num_servers*sizeof(Server));
  if(dc->servers == NULL){
    fprintf(stderr, "Failed to allocate memory for servers.\n");
    return 1;
  }
  pthread_mutex_init( &dc->clientsBuffer.lock,NULL);
  pthread_cond_init(&dc->clientsBuffer.canGetItem,NULL);
  pthread_mutex_init(&dc->threadCreationMutex, NULL);
  pthread_mutex_init(&dc->lock,NULL);
  pthread_cond_init(&dc->cond,NULL);

  pthread_condattr_t attr;
  pthread_condattr_init(&attr);
  pthread_condattr_setclock(&attr, CLOCK_MONOTONIC);
  pthread_cond_init(&dc->alarmCond,&attr);
  pthread_mutex_init(&dc->alarmLock,NULL);
  pthread_condattr_destroy(&attr);
  /*Vector configFiles;//Deve conter os nomes dos ficheiros .config no diretorio especificado ordenados em ordem alfabetica
  if (!list_config_files(resources->inputDir,&configFiles))
  {
    fprintf(stderr, "Falhou a obtenção de ficheiros config\n");
    datacenter_destroy(dc);
    return 1;
  }

  #ifdef _DEBUG
  //Imprimir o vetor de ficheiros .conf apenas para saber se esta t\odo bem
  printf("Ficheiros .conf detetados em \"%s\":\n",resources->inputDir);
  for (size_t i = 0; i < configFiles.size; ++i) {
    char* path = (char*)getAtVector(&configFiles, i);
    printf("%s\n",path);
  }
  #endif*/

  //Uma vez t\odo certo podemos inicializar as variaveis e carregar os config files
  for (size_t i = 0; i < num_servers; i++) {
    dc->servers[i].id = i+1;
    dc->servers[i].total = *resources;
    dc->servers[i].available = *resources;
    dc->servers[i].num_hosted_vms = 0;
  }


  dc->num_servers = num_servers;
  dc->configured = 1;
  dc->shutting_down = 0;
  if (askDataCenterThread(dc,&dc->waitThread,waitingThread,dc) <= 0) {
    fprintf(stderr, "Falhou a criação de um thread necessario para a execução d eum programa\n");
    datacenter_destroy(dc);
    //destroyVector(&configFiles);
    return 1;
  }
  if (askDataCenterThread(dc,&dc->alarmThread,alarmThread,dc) <= 0)
  {
    fprintf(stderr, "Falhou a criação de um thread necessario para dar os timeouts\n");
    datacenter_destroy(dc);
    return 1;
  }
  dc->clientsBuffer.shouldClose =0;
  initLinkedList(&dc->clientsBuffer.clientsQueue,sizeof(Client));
  initVector(&dc->clientsBuffer.onlineClients,sizeof(Client));
  if (!reserveVector(&dc->clientsWorkers,sizeof(pthread_t),dc->maxClients))
  {
    fprintf(stderr,"Erro na criação do vector de threads\n");
    datacenter_destroy(dc);
    return 1;
  }
  //Criação dos threads workers
  size_t created = 0;
  for (int i = 0; i < dc->maxClients; i++) {
    pthread_t* tid = getAtVector(&dc->clientsWorkers, i);
    if (pthread_create(tid, NULL, clientWorker, dc) != 0) {
      fprintf(stderr, "Erro na criação do worker %d\n", i);
      break;
    }
    created++;
  }
  //Caso algum tenha falhado destroy-se o server
  dc->numWorkers = created;

  if (created == 0) {
    datacenter_destroy(dc);
    return 1;
  }

/*
  datacenterLoadConfigFiles(dc,&configFiles,resources->inputDir);
  destroyVector(&configFiles);*/


  return 0;
}

int datacenter_define_VM(DataCenter *dc, VMType *type){
  if (!dc->configured) {
    fprintf(stderr, "Data Center needs to be configured!\n");
    return 1;
  }

  if(VMType_exists(dc, type->id) != NULL){
    fprintf(stderr, "VM type with id %s already exists.\n", type->id);
    return 1;
  }

  if (!file_exists(type->exec_path)) {
    fprintf(stderr, "Invalid executable path.\n");
    return 1;
  }

  if (!path_exists(type->input_folder)) {
    fprintf(stderr, "Invalid input folder.\n");
    return 1;
  }

  if(dc->num_vm_types >= MAX_VM_TYPES){
    fprintf(stderr, "Maximum of VM types reached.\n");
    return 1;
  }
  
  dc->vm_types[dc->num_vm_types++] = *type;

  return 0;
}

int datacenter_reserve(DataCenter *dc, Reservation *reservation) {
  if (!dc->configured) {
    fprintf(stderr, "Data Center needs to be configured!\n");
    return 1;
  }
  if (reservation->maxTime < 1)
  {
    fprintf(stderr, "Invalid reservation time.\n");
    return 1;
  }
  if(reservation_validate(dc, reservation) != 0){
    return 1;
  }

  if (dc->num_reservations >= MAX_RESERVATIONS){
    fprintf(stderr, "Max number of reservations reached\n");
    return 1;
  }
  Reservation* created = malloc(sizeof(Reservation));
  if (!created) return 1;
  if (reservation_commit(dc, reservation) != 0)
  {
    free(created);
    return 1;
  }



  *created = *reservation;
  dc->reservations[dc->num_reservations] =created;
  dc->num_reservations++;

  return 0;
}

int datacenter_execute(DataCenter *dc, const char *reservation_id) {
  if(!dc->configured){
    fprintf(stderr, "Data Center needs to be configured!\n");
    return 1;
  }

  Reservation *res = find_pending_reservation(dc, reservation_id);
  if (!res) return 1;


  size_t count = spawn_all_vms(res,dc->localCoresCount,dc->num_servers,dc);
#ifdef _DEBUG
  printf("Reservation id %s executed with %ld vms\n", res->id, count);
#endif
  if (count <= 0 || res->running_vms <= 0) {
    res->state = RES_STATE_FINISHED;
    reservation_destroy(dc,res);
   }

  return 0;
}

int datacenter_list(DataCenter *dc) {
  if (!dc->configured) {
    fprintf(stderr, "Data Center needs to be configured!\n");
    return 1;
  }

  printf("=================================== DATA CENTER STATUS ===================================\n");
  printf("\n[ PHYSICAL SERVERS ] (%zu total)\n", dc->num_servers);
  printf("------------------------------------------------------------------------------------------\n");

  for (size_t i = 0; i < dc->num_servers; i++) {
    Server server = dc->servers[i];

    Resources used = server.total;
    resources_sub(&used, server.available);

    printf(" Server #%zu\n", server.id);
    printf("   ├─ Resources Total     : %6.2f vCPUs | %3zu GB RAM | %3zu GB Disk\n",
            server.total.cpu, server.total.ram, server.total.disk);
    printf("   ├─ Resources Used      : %6.2f vCPUs | %3zu GB RAM | %3zu GB Disk\n",
            used.cpu, used.ram, used.disk);
    printf("   ├─ Resources Available : %6.2f vCPUs | %3zu GB RAM | %3zu GB Disk\n",
            server.available.cpu, server.available.ram, server.available.disk);
    printf("   └─ Hosted VMs (%zu):\n", server.num_hosted_vms);

    if (server.num_hosted_vms == 0) {
      printf("        (None)\n");
    } else {
      for (size_t j = 0; j < server.num_hosted_vms; j++) {
        VM *vm = server.hosted_vms[j];
        const char *prefix = (j == server.num_hosted_vms - 1) ? "└──" : "├──";

        printf("        %s VM ID : %-16s | Type: %-10s | State: %-10s",
                prefix,
                vm->id,
                vm->type ? vm->type->id : "Unknown",
                vm_state_to_string(vm->state));

        if (vm->state == VM_STATE_RUNNING) {
          printf(" | PID: %d", (int)vm->pid);
        }
        printf("\n");
      }
    }
    printf("\n");
  }

  printf("[ DEFINED VM TYPES ] (%zu registered)\n", dc->num_vm_types);
  printf("------------------------------------------------------------------------------------------\n");
  if (dc->num_vm_types == 0) {
    printf(" (None)\n\n");
  } else {
      for (size_t i = 0; i < dc->num_vm_types; i++) {
        VMType vt = dc->vm_types[i];
        printf("  * Type ID: %-12s | Requirements: %.2f vCPU, %zu GB RAM, %zu GB Disk\n",
                vt.id, vt.required.cpu, vt.required.ram, vt.required.disk);
        printf("    ├─ Executable : %s\n", vt.exec_path);
        printf("    └─ Input Dir  : %s\n\n", vt.input_folder);
      }
      printf("\n");
  }

  printf("[ RESERVATIONS ] (%zu total)\n", dc->num_reservations);
  printf("------------------------------------------------------------------------------------------\n");
  if (dc->num_reservations == 0) {
    printf(" (None)\n\n");
  } else {
    for (size_t i = 0; i < dc->num_reservations; i++) {
      Reservation res = *dc->reservations[i];
      printf("  * Reservation ID: %-12s | State: %-8s | Total VMs: %zu\n",
              res.id, res_state_to_string(res.state), res.num_vms);

      printf("    ├─ Requested Pairs:\n");
      for (size_t k = 0; k < res.items_count; k++) {
        printf("    │    • %-12s : %zu unit(s)\n", res.items[k].vm_type_id, res.items[k].amount);
      }

      printf("    └─ Allocated VMs:\n");
      if (res.num_vms == 0) {
        printf("         (None)\n");
      } else {
          for (size_t k = 0; k < res.num_vms; k++) {
            VM *vm = res.vms[k];
            const char *prefix = (k == res.num_vms - 1) ? "└──" : "├──";
            printf("         %s ID: %-15s | Host Server: #%zu\n",
                    prefix,
                    vm->id,
                    vm->server->id);
          }
      }
      printf("\n");
    }
  }

  printf("================================================================--------------------------\n\n");
  return 0;
}

void datacenter_wait(unsigned int delay_ms){
  struct timespec delay = (struct timespec){delay_ms / 1000, (delay_ms % 1000) * 1000000};
  nanosleep(&delay, NULL);
}