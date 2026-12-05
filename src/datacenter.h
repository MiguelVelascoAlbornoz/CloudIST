#ifndef DATACENTER__H
#define DATACENTER__H

#include <stdio.h>
#include <sys/types.h>
#include "../client/ConnectionParser.h"
#include "resources.h"
#include "constants.h"
#include "filesystem.h"
#include "parser.h"
#include "utils/LinkedList.h"
#include "utils/vector.h"




typedef struct Server Server;

typedef struct VM {
  char id[MAX_VM_ID_STRING]; // VM id. eg: "R1_V1_1"
  VMType *type;   // VM type.
  Server *server; // Server where the VM is placed.
  pid_t pid;      // PID of executable file.
  VMState state;  // State of the VM.
	char path[MAX_PATH_SIZE];
} VM;

typedef struct Server {
	size_t id;		     // Server ID (1, 2, 3, ...)
	Resources total;     // Resources that Server has.
	Resources available; // Resources still available.

	VM *hosted_vms[MAX_HOSTED_VMS];
    size_t num_hosted_vms;
} Server;


typedef struct
{
	//Os thread produtores sempre depositam o cliente por atender no fim da lista e os consumidores simplesmente devem obter o elemento no inicio da lista e fazer pop dele
	LinkedList clientsQueue;
	pthread_mutex_t lock; //Garante que um thread pode obter elementos enquanto outro pode tentar meter.
	//O thread consumidor deve ficar dormido ate o produtor meter algum elemento na lista se a lista estiver vazia.
	pthread_cond_t  canGetItem;
	int shouldClose;
} ClientsBuffer;




typedef struct DataCenter {
	Vector clientsWorkers;
	ClientsBuffer clientsBuffer;
	Server *servers;			     // List of Servers.
	size_t num_servers;              // Number of Servers.
	pthread_mutex_t lock;//Mutex do cond
	pthread_cond_t  cond;      // sinaliza: há VMs a correr / uma VM terminou
	pthread_t       waitThread;
	size_t          running_vms;
	int             shutting_down;
	VMType vm_types[MAX_VM_TYPES];
    size_t num_vm_types;
	double localCoresCount;
	size_t maxThreads;
	const char* fifoPath;
	size_t availableThreads;
	Reservation* reservations[MAX_RESERVATIONS]; //Tem de ser assim por que depois é uma treta quando existem aquelas realocações chatas
    size_t num_reservations;
	pthread_mutex_t threadCreationMutex;
	int configured;		      // Wheter the datacenter is configured or not.
	int maxClients;
	int numWorkers;
	int registerFd;
} DataCenter;

/**
 * @brief
 * Esta função processa a petição do cliente, uma vez foi detectado um opcode portanto o pipe de request do cliente deve ter a mensagem inteira em o opcode

 */
void processClientMessage(DataCenter* dc, Client* client, int opcode);

/**
 * Fecha os files descriptors do cliente e elimina as reservas desse cliente em estado pendentes.
 */
void closeSession(DataCenter* dc, Client*client);
/**
 * @brief
 * Bloqueia o thread ate recever uma mensagem do client dado.
 * Caso a mensagem esteja corrupta, o read falhe ou o cliente fica desconectado solicita o fecho de sessão do cliente
 * @param client
 * @return Devolve o opcode da mensagem
 */
int waitForClientMessage(Client* client);

/**
 * @brief
 * Este thread apenas termina apos o fecho do buffer dos clientes do datacenter
 * @param arg Deve ser o datacenter
 */
void* clientWorker(void* arg);
/**
 * @details
 * Esta função bloqueia a thread e apenas termina a chamada quando o cliente fica conectado com sucesso.
 * Abrem-se os files descriptores de resposta e request com o cliente
 * @param client Cliente que fica inicializado quando a conecção é realizada
 */
void waitForConnection(DataCenter* dc,Resources* res,Client* client);
/**
 * Initializes a Data Center.
 *
 * @param dc DataCenter being initialized.
 */
void datacenter_init(DataCenter *dc);

/**
 * Destroys a Data Center.
 *
 * @param dc DatacCenter being destroyed.
 */
void datacenter_destroy(DataCenter *dc);

/**
 * Configures a given Data Center.
 *
 * @param dc Pointer to Datacenter being configured.
 * @param resources Pointer to resources of every PC on the Datacenter.
 *
 * @return 0 on success.
 * @return 1 on error.
 */
int datacenter_configure(DataCenter *dc, size_t num_pcs, Resources *resources);

/**
 * Defines a VM for the Data Center
 *
 * @param dc Pointer to a Data Center.
 * @param type Pointer to VM type.
 * 
 * @return 0 on success.
 * @return 1 on error.
 */
int datacenter_define_VM(DataCenter *dc, struct VMType *type);

/**
 * Reserves a set of VMs for a given reservation.
 *
 * @param dc Pointer to a Data Center.
 * @param reservation Pointer to a Reservation.
 * 
 * @return 0 on success.
 * @return 1 on error.
 */
int datacenter_reserve(DataCenter *dc, Reservation *reservation);

/**
 * Lists the current state of the Data Center.
 *
 * @param dc Pointer to a Data Center.
 * 
 * @return 0 on success.
 * @return 1 on error.
 */
int datacenter_list(DataCenter *dc);

/**
 * Executes a reservation, launching the VMs.
 *
 * @param dc Pointer to a Data Center.
 * @param reservation_id ID of the reservation to execute.
 * 
 * @return 0 on success.
 * @return 1 on error.
 */
int datacenter_execute(DataCenter *dc, const char *reservation_id);

/**
 * Executes a delay command.
 * 
 * @param delay_ms Delay in ms.
 */
void datacenter_wait(unsigned int delay_ms);




#endif // DATACENTER__H