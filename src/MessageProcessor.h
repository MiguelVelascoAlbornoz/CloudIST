#ifndef MESSAGEPROCESSOR_H
#define MESSAGEPROCESSOR_H
#include "datacenter.h"
#include "../client/ConnectionParser.h"

/**
* @brief
 * Esta função le do file descriptor do cliente para inicializar o reserve e os seus items.
* Caso a função tenha falhado o reserve fica mal inicializado ou a meias e deve ser descartado.
 * @return  1 caso tenha sido criado corretamente 0 caso contrario. Tambem 0 se não ha nenhum item associado a VM
 */
int processResserve(Client*client,Reservation* res);
/**
 * @brief
 * Esta função lé do file descriptor do cliente para criar o vmtype.
 * @return 1 caso o vmtype tenha sido formado corretamente, 0 caso tenham havido erros com a leitura do pipe
 */
int processDefine(Client *client, VMType *vmtype);

/**
 * @brief
 * Esta função gere quando o cliente tem um define por executar.
 * Faz todas as mudanças devidas com o datacenter e em caso de erro pode fechar a sessão do cliente.
 */
void ressolveDefine(DataCenter *dc, Client *client);
/**
 * @brief
 * Esta função gere quando o cliente tem um reserve por executar.
 * Faz todas as mudanças devidas com o datacenter e em caso de erro pode fechar a sessão do cliente.
 */
void ressolveReserve(DataCenter *dc, Client *client);
/**
 * @brief
 * Esta função gere quando o cliente tem um run por executar.
 * Faz todas as mudanças devidas com o datacenter e em caso de erro pode fechar a sessão do cliente.
 */
void resolveRun(DataCenter *dc, Client *client);
/**
 * @brief
 * Esta função gere quando o cliente tem um list por executar.
 * Faz todas as mudanças devidas com o datacenter e em caso de erro pode fechar a sessão do cliente.
 */
void resolveList(DataCenter* dc, Client* client);

#endif