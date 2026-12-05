#ifndef CONNECTION_PARSER__H
#define CONNECTION_PARSER__H
#include <stddef.h>

#include "common.h"

//Opcodes
#define CONNECT_OP_CODE 1
#define DISCONNECT_OP_CODE 2
#define DEFINE_OP_CODE 3
#define RESERVE_OP_CODE 4
#define RUN_OP_CODE 5
#define LIST_OP_CODE 6

//Constantes
#define OPERATIONS_COUNT 6

//Tamanho dos resquest e das respostas
#define CONNECT_REQUEST_SIZE (sizeof(char) + MAX_PIPE_PATH_LENGTH * 2 + sizeof(unsigned int))
#define CONNECT_RESPONSE_SIZE (sizeof(char) + sizeof(size_t) * 3 + sizeof(double))
//(char) OP_CODE=3 | (char*) id | (char*) input_folder | (char*) exec_path | (size_t) ram | (size_t) disk | (double) cp
#define DEFINE_REQUEST_SIZE (sizeof(char) + MAX_STRING_SIZE + MAX_PATH_SIZE * 2 + sizeof(size_t) * 2 + sizeof(double))
#define RUN_REQUEST_SIZE (sizeof(char) + MAX_STRING_SIZE)

//Variam dependendo do numero de elementos
#define LIST_RESPONSE_HEADER_SIZE (sizeof(char) + sizeof(size_t))
#define LIST_ITEM_SIZE (MAX_VM_ID_STRING + MAX_STRING_SIZE + sizeof(int) + sizeof(size_t) + sizeof(char))
#define LIST_RESPONSE_SIZE(n) (LIST_RESPONSE_HEADER_SIZE + (n) * LIST_ITEM_SIZE)
#define RESERVE_REQUEST_HEADER_SIZE (sizeof(char) + MAX_STRING_SIZE + sizeof(unsigned int)+ sizeof(size_t))
#define RESERVE_ITEM_SIZE (MAX_STRING_SIZE + sizeof(size_t) * 2)
#define RESERVE_REQUEST_SIZE(n) (RESERVE_REQUEST_HEADER_SIZE + (n) * RESERVE_ITEM_SIZE)

#define RESULT_RESPONSE_SIZE (sizeof(char))
#define OPCODE_REQUEST_SIZE (sizeof(char))

/** connected = 1 if connected to server, 0 otherwise */
typedef struct Client
{
 int req_fd;
 int resp_fd;
 int connected;
 unsigned int id;
} Client;


/** Uma VM na resposta do list */
typedef struct VMInfo
{
 char vm_id[MAX_VM_ID_STRING];
 char vm_type_id[MAX_STRING_SIZE];
 int client_id;
 size_t server_id;
 char vm_state;
} VMInfo;

/**
 * @brief
 * Mandar do cliente ao server
 */
void encodeConnectionRequest(char buffer[CONNECT_REQUEST_SIZE], const char req_pipe_path[MAX_PIPE_PATH_LENGTH], const char resp_pipe_path[MAX_PIPE_PATH_LENGTH], unsigned int client_id);
/**
 * @brief
 * Receber no server
 * O opcode nao deve estar no buffer
 */
void decodeConnectionRequest(const char buffer[CONNECT_REQUEST_SIZE - 1], char req_pipe_path[MAX_PIPE_PATH_LENGTH], char resp_pipe_path[MAX_PIPE_PATH_LENGTH], unsigned int* client_id);
/**
 * @brief
 * Mandar do server ao cliente
 */
void encodeConnectionResponse(char buffer[CONNECT_RESPONSE_SIZE], char result, size_t num_servers, size_t ram, size_t disk, double cpus);
/**
 * @brief
 * Recerber no cliente
 */
void decodeConnectionResponse(const char buffer[CONNECT_RESPONSE_SIZE], char* result, size_t* num_servers, size_t* ram, size_t* disk, double* cpus);


/**
 * @brief
 * Mete o pedido no buffer com o formato (char) OP_CODE=3 | (char[]) id | (char[]) input_folder | (char[]) exec_path | (size_t) ram | (size_t) disk | (double) cpu
 * Mandar do cliente ao server
 */
void encodeDefineRequest(char buffer[DEFINE_REQUEST_SIZE], const char id[MAX_STRING_SIZE], const char input_folder[MAX_PATH_SIZE], const char exec_path[MAX_PATH_SIZE], size_t ram, size_t disk, double cpu);

/**
 * @brief
 * Mandar receber no server
 * O Opcode nao deve estar no buffer
 * Decodifica o pedido dado pelo cliente no formato (char[]) id | (char[]) input_folder | (char[]) exec_path | (size_t) ram | (size_t) disk | (double) cpu
 */
void decodeDefineRequest(const char buffer[DEFINE_REQUEST_SIZE - 1], char id[MAX_STRING_SIZE], char input_folder[MAX_PATH_SIZE], char exec_path[MAX_PATH_SIZE], size_t* ram, size_t* disk, double* cpu);


/**
 * @brief
 * Mete o cabecalho do pedido com o formato (char) OP_CODE=4 | (char[]) reservation_id | (size_t) items_count
 * Os items sao escritos a seguir, um a um, com encodeReserveItem.
 * Mandar do cliente ao server
 */
void encodeReserveRequestHeader(char buffer[RESERVE_REQUEST_HEADER_SIZE], const char reservation_id[MAX_STRING_SIZE],unsigned int timeout, size_t items_count);

/**
 * @brief
 * Mete um item no buffer com o formato (char[]) vm_type_id | (size_t) amount | (size_t) server_id
 * Mandar do cliente ao server
 */
void encodeReserveItem(char buffer[RESERVE_ITEM_SIZE], const ReservationItem* item);

/**
 * @brief
 * Decodifica o cabecalho do pedido com o formato (char[]) reservation_id | (size_t) items_count
 * O servidor le primeiro este cabecalho e depois items_count * RESERVE_ITEM_SIZE bytes.
 * O Opcode nao deve estar no buffer
 * Receber no server
 */
void decodeReserveRequestHeader(const char buffer[RESERVE_REQUEST_HEADER_SIZE - 1], char reservation_id[MAX_STRING_SIZE],unsigned int* timeout, size_t* items_count);

/**
 * @brief
 * Obtem apenas um item.
 * Receber no server
 */
void decodeReserveItem(const char buffer[RESERVE_ITEM_SIZE], ReservationItem* item);


/**
 * @brief
 * Mete o pedido no buffer com o formato (char) OP_CODE=5 | (char[]) reservation_id
 * Mandar do cliente ao server
 */
void encodeRunRequest(char buffer[RUN_REQUEST_SIZE], const char reservation_id[MAX_STRING_SIZE]);

/**
 * @brief
 * Decodifica a mensagem mandada pelo cliente no server
 * O OP_CODE nao deve estar no buffer
 */
void decodeRunRequest(const char buffer[RUN_REQUEST_SIZE - 1], char reservation_id[MAX_STRING_SIZE]);


/**
 * @brief
 * Mete o cabecalho da resposta no buffer com o (char) result | (size_t) num_vms
 * As VMs sao escritas a seguir, uma a uma, com encodeListItem.
 * Mandar do server ao cliente
 */
void encodeListResponseHeader(char buffer[LIST_RESPONSE_HEADER_SIZE], char result, size_t num_vms);

/**
 * @brief Mete uma VM no buffer com o formato (char[]) vm_id | (char[]) vm_type_id | (int) client_id | (size_t) server_id | (char) vm_state
 * Mandar do server ao cliente
 */
void encodeListItem(char buffer[LIST_ITEM_SIZE],const char vmID[MAX_VM_ID_STRING],const char vmTypeID[MAX_STRING_SIZE],int clientID,size_t serverID,char vmState);

/**
 * @brief
 * Decodifica a resposta mandada pelo server no cliente (apenas o cabeçalho)
 * O cliente le primeiro este cabecalho e depois num_vms * LIST_ITEM_SIZE bytes.
 */
void decodeListResponseHeader(const char buffer[LIST_RESPONSE_HEADER_SIZE], char* result, size_t* num_vms);

/** @brief
 * Decodificar do algo mandado pelo server no cliente
 * */
void decodeListItem(const char buffer[LIST_ITEM_SIZE],char vmID[MAX_VM_ID_STRING],char vmTypeID[MAX_STRING_SIZE],int *clientID,size_t *serverID,char *vmState);

#endif