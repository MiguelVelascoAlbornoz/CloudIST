#include "../client/ConnectionParser.h"

#include <string.h>



void encodeConnectionRequest(char buffer[CONNECT_REQUEST_SIZE], const char req_pipe_path[MAX_PIPE_PATH_LENGTH], const char resp_pipe_path[MAX_PIPE_PATH_LENGTH], unsigned int client_id, pid_t client_pid)
{
    memset(buffer, 0, CONNECT_REQUEST_SIZE);
    buffer[0] = CONNECT_OP_CODE;
    buffer += 1;
    memccpy(buffer, req_pipe_path, 0, MAX_PIPE_PATH_LENGTH);
    buffer += MAX_PIPE_PATH_LENGTH;
    memccpy(buffer, resp_pipe_path, 0, MAX_PIPE_PATH_LENGTH);
    buffer += MAX_PIPE_PATH_LENGTH;
    memcpy(buffer, &client_id, sizeof(unsigned int));
    buffer += sizeof(unsigned int);
    memcpy(buffer, &client_pid, sizeof(pid_t));
}

void decodeConnectionRequest(const char buffer[CONNECT_REQUEST_SIZE - 1], char req_pipe_path[MAX_PIPE_PATH_LENGTH], char resp_pipe_path[MAX_PIPE_PATH_LENGTH], unsigned int* client_id, pid_t* client_pid)
{
    memcpy(req_pipe_path, buffer, MAX_PIPE_PATH_LENGTH);
    buffer += MAX_PIPE_PATH_LENGTH;
    memcpy(resp_pipe_path, buffer, MAX_PIPE_PATH_LENGTH);
    buffer += MAX_PIPE_PATH_LENGTH;
    memcpy(client_id, buffer, sizeof(unsigned int));
    buffer += sizeof(unsigned int);
    memcpy(client_pid, buffer, sizeof(pid_t));
}
void encodeConnectionResponse(char buffer[CONNECT_RESPONSE_SIZE], char result, size_t num_servers, size_t ram, size_t disk, double cpus)
{
    memset(buffer, 0, CONNECT_RESPONSE_SIZE);
    buffer[0] = result;
    buffer += 1;
    memcpy(buffer, &num_servers, sizeof(size_t));
    buffer += sizeof(size_t);
    memcpy(buffer, &ram, sizeof(size_t));
    buffer += sizeof(size_t);
    memcpy(buffer, &disk, sizeof(size_t));
    buffer += sizeof(size_t);
    memcpy(buffer, &cpus, sizeof(double));
}

void decodeConnectionResponse(const char buffer[CONNECT_RESPONSE_SIZE], char* result, size_t* num_servers, size_t* ram, size_t* disk, double* cpus)
{
    *result = buffer[0];
    buffer += 1;
    memcpy(num_servers, buffer, sizeof(size_t));
    buffer += sizeof(size_t);
    memcpy(ram, buffer, sizeof(size_t));
    buffer += sizeof(size_t);
    memcpy(disk, buffer, sizeof(size_t));
    buffer += sizeof(size_t);
    memcpy(cpus, buffer, sizeof(double));
}

void encodeDefineRequest(char buffer[DEFINE_REQUEST_SIZE], const char id[MAX_STRING_SIZE], const char input_folder[MAX_PATH_SIZE], const char exec_path[MAX_PATH_SIZE], size_t ram, size_t disk, double cpu)
{
    memset(buffer, 0, DEFINE_REQUEST_SIZE);
    buffer[0] = DEFINE_OP_CODE;
    buffer += 1;
    memccpy(buffer, id, 0, MAX_STRING_SIZE);
    buffer += MAX_STRING_SIZE;
    memccpy(buffer, input_folder, 0, MAX_PATH_SIZE);
    buffer += MAX_PATH_SIZE;
    memccpy(buffer, exec_path, 0, MAX_PATH_SIZE);
    buffer += MAX_PATH_SIZE;
    memcpy(buffer, &ram, sizeof(size_t));
    buffer += sizeof(size_t);
    memcpy(buffer, &disk, sizeof(size_t));
    buffer += sizeof(size_t);
    memcpy(buffer, &cpu, sizeof(double));
}

void decodeDefineRequest(const char buffer[DEFINE_REQUEST_SIZE - 1], char id[MAX_STRING_SIZE], char input_folder[MAX_PATH_SIZE], char exec_path[MAX_PATH_SIZE], size_t* ram, size_t* disk, double* cpu)
{
    memcpy(id, buffer, MAX_STRING_SIZE);
    buffer += MAX_STRING_SIZE;
    memcpy(input_folder, buffer, MAX_PATH_SIZE);
    buffer += MAX_PATH_SIZE;
    memcpy(exec_path, buffer, MAX_PATH_SIZE);
    buffer += MAX_PATH_SIZE;
    memcpy(ram, buffer, sizeof(size_t));
    buffer += sizeof(size_t);
    memcpy(disk, buffer, sizeof(size_t));
    buffer += sizeof(size_t);
    memcpy(cpu, buffer, sizeof(double));
}


void encodeReserveRequestHeader(char buffer[RESERVE_REQUEST_HEADER_SIZE], const char reservation_id[MAX_STRING_SIZE],unsigned int timeout, size_t items_count)
{
    memset(buffer, 0, RESERVE_REQUEST_HEADER_SIZE);
    buffer[0] = RESERVE_OP_CODE;
    buffer += 1;
    memccpy(buffer, reservation_id, 0, MAX_STRING_SIZE); //Mais otimo
    buffer += MAX_STRING_SIZE;
    memcpy(buffer, &timeout, sizeof(unsigned int));
    buffer += sizeof(unsigned int);
    memcpy(buffer, &items_count, sizeof(size_t));
}

void encodeReserveItem(char buffer[RESERVE_ITEM_SIZE], const ReservationItem* item)
{
    memset(buffer, 0, RESERVE_ITEM_SIZE);
    memccpy(buffer, item->vm_type_id, 0, MAX_STRING_SIZE);
    buffer += MAX_STRING_SIZE;
    memcpy(buffer, &item->amount, sizeof(size_t));
    buffer += sizeof(size_t);
    memcpy(buffer, &item->server_id, sizeof(size_t));
}

void decodeReserveRequestHeader(const char buffer[RESERVE_REQUEST_HEADER_SIZE - 1], char reservation_id[MAX_STRING_SIZE],unsigned int* timeout, size_t* items_count)
{
    memcpy(reservation_id, buffer, MAX_STRING_SIZE);
    buffer += MAX_STRING_SIZE;
    memcpy(timeout, buffer, sizeof(unsigned int));
    buffer += sizeof(unsigned int);
    memcpy(items_count, buffer, sizeof(size_t));
}

void decodeReserveItem(const char buffer[RESERVE_ITEM_SIZE], ReservationItem* item)
{
    memcpy(item->vm_type_id, buffer, MAX_STRING_SIZE);
    buffer += MAX_STRING_SIZE;
    memcpy(&item->amount, buffer, sizeof(size_t));
    buffer += sizeof(size_t);
    memcpy(&item->server_id, buffer, sizeof(size_t));
}


void encodeRunRequest(char buffer[RUN_REQUEST_SIZE], const char reservation_id[MAX_STRING_SIZE])
{
    memset(buffer, 0, RUN_REQUEST_SIZE);
    buffer[0] = RUN_OP_CODE;
    buffer += 1;
    memccpy(buffer, reservation_id, 0, MAX_STRING_SIZE);
}

void decodeRunRequest(const char buffer[RUN_REQUEST_SIZE - 1], char reservation_id[MAX_STRING_SIZE])
{
    memcpy(reservation_id, buffer, MAX_STRING_SIZE);
}

void encodeListResponseHeader(char buffer[LIST_RESPONSE_HEADER_SIZE], char result, size_t num_vms)
{
    memset(buffer, 0, LIST_RESPONSE_HEADER_SIZE);
    buffer[0] = result;
    buffer += 1;
    memcpy(buffer, &num_vms, sizeof(size_t));
}
void  decodeListResponseHeader(const char buffer[LIST_RESPONSE_HEADER_SIZE], char* result, size_t* num_vms)
{
    memcpy(result, buffer, sizeof(char));
    buffer += 1;
    memcpy(num_vms,buffer, sizeof(size_t));
}

void encodeListItem(char buffer[LIST_ITEM_SIZE],const char vmID[MAX_VM_ID_STRING],const char vmTypeID[MAX_STRING_SIZE],int clientID,size_t serverID,char vmState)
{
    memset(buffer, 0, LIST_ITEM_SIZE);
    memccpy(buffer, vmID, 0, MAX_VM_ID_STRING);
    buffer += MAX_VM_ID_STRING;
    memccpy(buffer, vmTypeID, 0, MAX_STRING_SIZE);
    buffer += MAX_STRING_SIZE;
    memcpy(buffer, &clientID, sizeof(int));
    buffer += sizeof(int);
    memcpy(buffer, &serverID, sizeof(size_t));
    buffer += sizeof(size_t);
    buffer[0] = vmState;
}

void decodeListItem(const char buffer[LIST_ITEM_SIZE],char vmID[MAX_VM_ID_STRING],char vmTypeID[MAX_STRING_SIZE],int *clientID,size_t *serverID,char *vmState)
{
    memcpy(vmID, buffer, MAX_VM_ID_STRING);
    buffer += MAX_VM_ID_STRING;
    memcpy(vmTypeID, buffer, MAX_STRING_SIZE);
    buffer += MAX_STRING_SIZE;
    memcpy(clientID, buffer, sizeof(int));
    buffer += sizeof(int);
    memcpy(serverID, buffer, sizeof(size_t));
    buffer += sizeof(size_t);
    *vmState = buffer[0];
}

