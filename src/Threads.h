#ifndef THREADS_H
#define THREADS_H
#include "datacenter.h"


typedef struct ConfigLoaderArgs
{
    const char *inputDir;
    DataCenter *dc;
    const char* name;
} ConfigLoaderArgs;
typedef struct {
    DataCenter *dc;
    void*(*func) (void*);
    void *arg;
} ThreadCreationArgs;

void* waitingThread(void* args);

void* configLoaderThread(void* args);

/**
 * @brief
 * Este thread apenas termina apos o fecho do buffer dos clientes do datacenter
 * @param arg Deve ser o datacenter
 */
void* clientWorker(void* arg);
/**
 *@brief
 * Este thread é encarregado de esperar e calcular a quais reservas deve obrigar suas vms morrer.
 * @param args um pointer a um DataCenter
 */
void* alarmThread(void* arg);
#endif