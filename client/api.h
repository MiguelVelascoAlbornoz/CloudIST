#ifndef API__H
#define API__H

#include <stddef.h>
#include "ConnectionParser.h"
#include "common.h"
#include "parser.h"

// Opcodes for client-server communication
typedef enum {
  CONNECT = 1,
  DISCONNECT = 2,
  DEFINE = 3,
  RESERVE = 4,
  EXE = 5,
  LIST = 6,
  NOOP = 7
} Opcode;


/**
 * @details
 *  Esta função sobreescreve os file descriptors de client caso estejam ainda associados a algum ficheiro.
 *  Bloqueaia o thread ate o server abrir os dois pipes.
 * @param req_pipe_path path do fifo para mandar request ao server
 * @param resp_pipe_path path do fifo para recever respostas do server
 * @return
 * -> 1 Se occorreu algum problema durante a criação dos fifos
 * -> 0  Se foram criados os novos fifos
 */
int createClientFifos(const char* req_pipe_path,const char* resp_pipe_path);

/// Connects to an CloudIst server.
/// @param req_pipe_path Path to the name pipe to be created for requests.
/// @param resp_pipe_path Path to the name pipe to be created for responses.
/// @param server_pipe_path Path to the name pipe where the server is listening.
/// @param client_id unique number to identify the client in the server.
/// @return 1 if the connection was established successfully, 0 otherwise.
int cloudIst_connect(char const* req_pipe_path, char const* resp_pipe_path, char const* server_pipe_path,Client *client);

/// Disconnects from an CloudIst server.
/// @return 0 in case of success, 1 otherwise.
int cloudIst_disconnect(Client* client);


/// @param VMType vm_type
/// @return 0 if the type was created successfully, 1 otherwise.
int cloudIst_define(VMType vm_type,Client* client);


/// Creates a new reservation for repective items
/// @param Reservation reservation
/// @return 0 if the reservation was created successfully, 1 otherwise.
int cloudIst_reserve(Reservation reservation,Client* client);

/// Starts the given reservation
/// @param reservation_id string that identifies the reservation
/// @return 0 if the reservation was started succefully, 1 otherwise.
int cloudIst_run(char* reservation_id,Client* client);

/// lists all the vms of the client that are associated to reservations 
/// @return 0 if the reservation was started succefully, 1 otherwise.
int cloudIst_list_vms(Client* client);

/// Send the command cmd to the server
/// @param cmd The command after being parsed
/// @return 1 if the command is invalid, 0 otherwise.
int send_command(ParsedCommand *cmd,Client* client);


#endif // API__H