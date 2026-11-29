
#include "../client/ConnectionParser.h"

#include <string.h>




void encodeDefineRequest(char buffer[DEFINE_REQUEST_SIZE], const char id[VM_TYPE_ID_MAX_SIZE], const char input_folder[PATH_MAX_SIZE], const char exec_path[PATH_MAX_SIZE], size_t ram, size_t disk, double cpu)
{
    memset(buffer, 0, DEFINE_REQUEST_SIZE);
    buffer[0] = DEFINE_OP_CODE;
    buffer += 1;
    memccpy(buffer, id, 0, VM_TYPE_ID_MAX_SIZE);
    buffer += VM_TYPE_ID_MAX_SIZE;
    memccpy(buffer, input_folder, 0, PATH_MAX_SIZE);
    buffer += PATH_MAX_SIZE;
    memccpy(buffer, exec_path, 0, PATH_MAX_SIZE);
    buffer += PATH_MAX_SIZE;
    memcpy(buffer, &ram, sizeof(size_t));
    buffer += sizeof(size_t);
    memcpy(buffer, &disk, sizeof(size_t));
    buffer += sizeof(size_t);
    memcpy(buffer, &cpu, sizeof(double));
}

void decodeDefineRequest(const char buffer[DEFINE_REQUEST_SIZE - 1], char id[VM_TYPE_ID_MAX_SIZE], char input_folder[PATH_MAX_SIZE], char exec_path[PATH_MAX_SIZE], size_t* ram, size_t* disk, double* cpu)
{
    memcpy(id, buffer, VM_TYPE_ID_MAX_SIZE);
    buffer += VM_TYPE_ID_MAX_SIZE;
    memcpy(input_folder, buffer, PATH_MAX_SIZE);
    buffer += PATH_MAX_SIZE;
    memcpy(exec_path, buffer, PATH_MAX_SIZE);
    buffer += PATH_MAX_SIZE;
    memcpy(ram, buffer, sizeof(size_t));
    buffer += sizeof(size_t);
    memcpy(disk, buffer, sizeof(size_t));
    buffer += sizeof(size_t);
    memcpy(cpu, buffer, sizeof(double));
}


void encodeReserveRequestHeader(char buffer[RESERVE_REQUEST_HEADER_SIZE], const char reservation_id[RESERVATION_ID_MAX_SIZE], size_t items_count)
{
    memset(buffer, 0, RESERVE_REQUEST_HEADER_SIZE);
    buffer[0] = RESERVE_OP_CODE;
    buffer += 1;
    memccpy(buffer, reservation_id, 0, RESERVATION_ID_MAX_SIZE);
    buffer += RESERVATION_ID_MAX_SIZE;
    memcpy(buffer, &items_count, sizeof(size_t));
}

void encodeReserveItem(char buffer[RESERVE_ITEM_SIZE], const ReservationItem* item)
{
    memset(buffer, 0, RESERVE_ITEM_SIZE);
    memccpy(buffer, item->vm_type_id, 0, VM_TYPE_ID_MAX_SIZE);
    buffer += VM_TYPE_ID_MAX_SIZE;
    memcpy(buffer, &item->amount, sizeof(size_t));
    buffer += sizeof(size_t);
    memcpy(buffer, &item->server_id, sizeof(size_t));
}

void decodeReserveRequestHeader(const char buffer[RESERVE_REQUEST_HEADER_SIZE - 1], char reservation_id[RESERVATION_ID_MAX_SIZE], size_t* items_count)
{
    memcpy(reservation_id, buffer, RESERVATION_ID_MAX_SIZE);
    buffer += RESERVATION_ID_MAX_SIZE;
    memcpy(items_count, buffer, sizeof(size_t));
}

void decodeReserveItem(const char buffer[RESERVE_ITEM_SIZE], ReservationItem* item)
{
    memcpy(item->vm_type_id, buffer, VM_TYPE_ID_MAX_SIZE);
    buffer += VM_TYPE_ID_MAX_SIZE;
    memcpy(&item->amount, buffer, sizeof(size_t));
    buffer += sizeof(size_t);
    memcpy(&item->server_id, buffer, sizeof(size_t));
}


void encodeRunRequest(char buffer[RUN_REQUEST_SIZE], const char reservation_id[RESERVATION_ID_MAX_SIZE])
{
    memset(buffer, 0, RUN_REQUEST_SIZE);
    buffer[0] = RUN_OP_CODE;
    buffer += 1;
    memccpy(buffer, reservation_id, 0, RESERVATION_ID_MAX_SIZE);
}

void decodeRunRequest(const char buffer[RUN_REQUEST_SIZE - 1], char reservation_id[RESERVATION_ID_MAX_SIZE])
{
    memcpy(reservation_id, buffer, RESERVATION_ID_MAX_SIZE);
}


void encodeListResponseHeader(char buffer[LIST_RESPONSE_HEADER_SIZE], char result, size_t num_vms)
{
    memset(buffer, 0, LIST_RESPONSE_HEADER_SIZE);
    buffer[0] = result;
    buffer += 1;
    memcpy(buffer, &num_vms, sizeof(size_t));
}

void encodeListItem(char buffer[LIST_ITEM_SIZE], const VMInfo* vm)
{
    memset(buffer, 0, LIST_ITEM_SIZE);
    memccpy(buffer, vm->vm_id, 0, VM_ID_MAX_SIZE);
    buffer += VM_ID_MAX_SIZE;
    memccpy(buffer, vm->vm_type_id, 0, VM_TYPE_ID_MAX_SIZE);
    buffer += VM_TYPE_ID_MAX_SIZE;
    memcpy(buffer, &vm->client_id, sizeof(int));
    buffer += sizeof(int);
    memcpy(buffer, &vm->server_id, sizeof(size_t));
    buffer += sizeof(size_t);
    buffer[0] = vm->vm_state;
}

void decodeListResponseHeader(const char buffer[LIST_RESPONSE_HEADER_SIZE], char* result, size_t* num_vms)
{
    *result = buffer[0];
    buffer += 1;
    memcpy(num_vms, buffer, sizeof(size_t));
}

void decodeListItem(const char buffer[LIST_ITEM_SIZE], VMInfo* vm)
{
    memcpy(vm->vm_id, buffer, VM_ID_MAX_SIZE);
    buffer += VM_ID_MAX_SIZE;
    memcpy(vm->vm_type_id, buffer, VM_TYPE_ID_MAX_SIZE);
    buffer += VM_TYPE_ID_MAX_SIZE;
    memcpy(&vm->client_id, buffer, sizeof(int));
    buffer += sizeof(int);
    memcpy(&vm->server_id, buffer, sizeof(size_t));
    buffer += sizeof(size_t);
    vm->vm_state = buffer[0];
}