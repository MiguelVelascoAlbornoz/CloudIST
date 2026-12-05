#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>

#include "datacenter.h"
#include "datacenter_utils.h"

int processDefine(Client *client, VMType *vmtype)
{
    char request[DEFINE_REQUEST_SIZE-1];
    if (read_all(client->req_fd,request,sizeof(request)) != 1) return 0;
    decodeDefineRequest(request, vmtype->id, vmtype->input_folder, vmtype->exec_path, &vmtype->required.ram, &vmtype->required.disk, &vmtype->required.cpu);
    return 1;
}

int processResserve(Client*client,Reservation* reservation)
{
    char requestHeader[RESERVE_REQUEST_HEADER_SIZE-1];
    if (read_all(client->req_fd, requestHeader, sizeof(requestHeader)) != 1) return 0;
    decodeReserveRequestHeader(requestHeader, reservation->id,&reservation->maxTime, &reservation->items_count);
    if (reservation->items_count == 0 || reservation->items_count > MAX_RESERVATIONS_ITEMS) return 0;
    for (size_t i = 0; i < reservation->items_count; i++)
    {
        char requestItem[RESERVE_ITEM_SIZE];
        if (read_all(client->req_fd, requestItem, RESERVE_ITEM_SIZE) != 1) return 0;
        decodeReserveItem(requestItem, &reservation->items[i]);
    }
    return 1;
}

void ressolveDefine(DataCenter *dc, Client *client)
{
    VMType vmtype;

    if (!processDefine(client, &vmtype))
    {
        fprintf(stderr, "Falho ao processa o define.\n");
        closeSession(dc,client);
        return;
    }
    pthread_mutex_lock(&dc->lock);
    int defineResult = datacenter_define_VM(dc, &vmtype);
    pthread_mutex_unlock(&dc->lock);
    if(defineResult != 0){
        fprintf(stderr, "Failed to define VM.\n");
    } else
    {
        printf("VM successfully defined!\n");
    }
    char res = defineResult ? 1 : 0;
    if (write_all(client->resp_fd, &res, 1) != 1)
    {
        fprintf(stderr, "Falho ao mandar a resposta.\n");
        closeSession(dc,client);
    }
}

void ressolveReserve(DataCenter *dc, Client *client)
{
    Reservation reservation = {};
    if (!processResserve(client, &reservation))
    {
        fprintf(stderr, "Falho ao processar o reserve.\n");
        closeSession(dc,client);
        return;
    }
    reservation.clientID = client->id;
    pthread_mutex_lock(&dc->lock);
    int reserveResult = datacenter_reserve(dc, &reservation);
    pthread_mutex_unlock(&dc->lock);
    if(reserveResult != 0){
        fprintf(stderr, "Failed to reserve.\n");
    } else
    {
        printf("Reserve successfully completed!\n");
    }
    char res = reserveResult ? 1 : 0;
    if (write_all(client->resp_fd, &res, 1) != 1) {
        fprintf(stderr, "Falho ao mandar a resposta.\n");
        closeSession(dc,client);
    }

}

void resolveRun(DataCenter *dc, Client *client)
{
    //Capturar o nome
    char request[RUN_REQUEST_SIZE - 1];
    if (read_all(client->req_fd, request, sizeof(request)) != 1)
    {
        fprintf(stderr, "Falho ao processar o run.\n");
        closeSession(dc, client);
        return;
    }
    char reservationID[MAX_STRING_SIZE];
    decodeRunRequest(request, reservationID);
    //Tentar executar o run
    int runResult = 1;
    pthread_mutex_lock(&dc->lock);
    Reservation *res = find_pending_reservation(dc, reservationID);
    // Só o cliente dono da reserva a pode arrancar
    if (res && res->clientID == client->id)
        runResult = datacenter_execute(dc, reservationID);
    pthread_mutex_unlock(&dc->lock);

    if (runResult != 0)
        fprintf(stderr, "Failed to run reservation %s.\n", reservationID);

    //Mandar a resposta
    char res_byte = runResult ? 1 : 0;
    if (write_all(client->resp_fd, &res_byte, 1) != 1)
    {
        fprintf(stderr, "Falho ao mandar a resposta.\n");
        closeSession(dc, client);
    }

}

void resolveList(DataCenter* dc, Client* client)
{
    // Não há nada que ler o opcode é a unica coisa mandada
    pthread_mutex_lock(&dc->lock);

    size_t total = 0;//Obter o numero total de vms
    for (size_t i = 0; i < dc->num_reservations; i++){
        total += dc->reservations[i]->num_vms;
    }

    //Mandar endoce do header
    size_t total_size = LIST_RESPONSE_SIZE(total);
    char* response = malloc(total_size); //Usar malloc pois se o mensagem for grande o suficiente a stack pode nao ter memoria suficiente
    if (!response)
    {
        fprintf(stderr, "Falho tentando reservar memoria para mandar uma resposta.\n");
        pthread_mutex_unlock(&dc->lock);
        closeSession(dc, client);
        free(response);
        return;
    }
    encodeListResponseHeader(response, 0, total);
    size_t pos = LIST_RESPONSE_HEADER_SIZE;

    //Encode dos items
    for (size_t i = 0; i < dc->num_reservations; i++)
    {
        Reservation *res = dc->reservations[i];
        for (size_t j = 0; j < res->num_vms; j++)
        {
            VM *vm = res->vms[j];
            encodeListItem(response + pos, vm->id, vm->type->id,res->clientID,vm->server->id, vm->state);
            pos += LIST_ITEM_SIZE;
        }
    }
    pthread_mutex_unlock(&dc->lock);

    //Mandar
    if (write_all(client->resp_fd, response, total_size) != 1)
    {
        fprintf(stderr, "Falho ao mandar a resposta.\n");
        closeSession(dc, client);
    }
    free(response);
}