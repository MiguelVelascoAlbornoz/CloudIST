#ifndef COMMON__H
#define COMMON__H
#include <stddef.h>
#include <sys/types.h>

#include "constants.h"
#define MAX_STRING_SIZE 40
#define MAX_PATH_SIZE 1024

#define MAX_VM_TYPES           128
#define MAX_VM_ID_STRING       (MAX_STRING_SIZE + 4) // 4 = "_" + 3 digits
#define MAX_HOSTED_VMS         128

#define MAX_RESERVATIONS       256
#define MAX_RESERVATIONS_ITEMS 32
#define MAX_RESERVATION_VMS    128
#define MAX_PIPE_PATH_LENGTH 40

#define CLOUDIST_ROOT "/tmp/CloudIST"



typedef struct Resources {
    size_t ram;
    size_t disk;
    double cpu;
} Resources;

typedef struct VMType {
    char id[MAX_STRING_SIZE];
    char input_folder[MAX_PATH_SIZE];
    char exec_path[MAX_PATH_SIZE];
    Resources required;
} VMType;

typedef enum {
    VM_STATE_RESERVED,
    VM_STATE_RUNNING,
    VM_STATE_TERMINATED,
    VM_STATE_INIT_FAILED
  } VMState;

typedef struct VM VM;
typedef struct Server Server;

typedef struct ReservationPair {
    char vm_type_id[MAX_STRING_SIZE];
    size_t amount;
    size_t server_id;
    VMType *vm_type;          // solo lo usa el servidor
} ReservationItem;

typedef enum {
    RES_STATE_PENDING,
    RES_STATE_RUNNING,
    RES_STATE_FINISHED
  } ReservationState;
typedef enum KillPhase
{
    KILL_PHASE_NONE,
   TERM_SENT,
    KILL_SENT
} KillPhase;

/** connected = 1 if connected to server, 0 otherwise */
typedef struct Client
{
    int req_fd;
    int resp_fd;
    int connected;
    unsigned int id;
    pid_t pid;
} Client;

typedef struct Reservation {
    char id[MAX_STRING_SIZE];
    ReservationItem items[MAX_RESERVATIONS_ITEMS];
    size_t items_count;
    size_t running_vms;
    VM *vms[MAX_RESERVATION_VMS];   // puntero a tipo incompleto: válido en C
    size_t num_vms;
    Client client;
    ReservationState state;
    unsigned int maxTime;
    unsigned int runTime;
    KillPhase killPhase;
} Reservation;





#endif // COMMON_H