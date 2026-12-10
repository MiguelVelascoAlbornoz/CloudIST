#include "parser.h"
#include "api.h"
#include "constants.h"

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <fcntl.h>
#include <string.h>
#include <signal.h>
#include <errno.h>

#include "ConnectionParser.h"

void run_commands(int,Client*);


volatile sig_atomic_t g_req_fd = -1;   // Para saber a quem mandar a mensagem de deconectar em caso de signal
void SIGUSR1_signal(int s)
{
    (void)s;
    static const char msg[] = "Execução terminada por ordem do servidor (TIMEOUT)\n";
    write(2, msg, sizeof(msg) - 1);
    if (g_req_fd >= 0)
    {
        char req = DISCONNECT_OP_CODE;
        write(g_req_fd, &req, sizeof (char));
    }
    _exit(1);
    //NA verdade nao vale a pena fazer muito mais pois exit vai fechar os files descriptors o qual fara o server desconectar o cliente automaticamente
}




#ifdef _DEBUG

#define CLIENT_ID 0
#define REQ_PIPE_PATH "/tmp/CloudIST/req0" // (Manda mensagem ao server (WONLY))
#define RESP_PIPE_PATH "/tmp/CloudIST/resp0" //Recebe as respostas (RONLY)
#define REGISTER_PIPE_PATH "/tmp/CloudIST/server"
#endif
#ifndef _DEBUG


int main(int argc, char **argv){


    if (argc != 5 && argc != 6) {
        fprintf(stderr, "Usage: %s <client_id> <request_pipe_path> <response_pipe_path> <register_pipe_path> [.conf_file]\n", argv[0]);
        return 1;
    }
#else
int main()
    {
#endif

        //sigaction() em vez de signal() porque:
        //  - o comportamento de signal() não é portável (signal pode "esquecer" o handle dado e repor o default);
        //  - sigaction() permite controlar as flags (SA_RESTART) e a máscara de signals.
        struct sigaction sa = {0};         // inicializa
        sa.sa_handler = SIGUSR1_signal;    // Função a executar
        sigemptyset(&sa.sa_mask);          // não bloquiar outros signals durante o handler
        sa.sa_flags = 0;                   // read devolve -1 com eintr
        sigaction(SIGUSR1, &sa, NULL);
        //Ignorar sigpipe
        sa.sa_handler = SIG_IGN;
        sigemptyset(&sa.sa_mask);
        sigaction(SIGPIPE, &sa, NULL);
        //stdin by default
        int input_fd = STDIN_FILENO;
        unsigned int client_id;
        char *req_pipe_path ;
        char *resp_pipe_path;
        char *register_pipe_path ;

#ifndef _DEBUG
        req_pipe_path = argv[2];
        resp_pipe_path = argv[3];
        register_pipe_path = argv[4];
        if (argc == 6) {

            const char* dot = strrchr(argv[5], '.');
            if (dot == NULL || dot == argv[5] || strlen(dot) != 5 || strcmp(dot, ".conf") ||
                strlen(argv[5]) > MAX_PATH_SIZE) {
                fprintf(stderr, "The provided .conf file path is not valid. Path: %s\n", argv[5]);
                return 1;
                }

            input_fd = open(argv[5], O_RDONLY);
            if (input_fd == -1) {
                fprintf(stderr, "Failed to open input file. Path: %s\n", argv[5]);
                return 1;
            }
        }

        size_t parsed_long;
        if(parse_size_t_arg(argv[1], &parsed_long)) {
            fprintf(stderr, "client_id must be a number. Got: %s instead.\n", argv[1]);
            return 1;
        }
        client_id = (unsigned int) parsed_long;
#else
        client_id = CLIENT_ID;
        req_pipe_path = REQ_PIPE_PATH;
        resp_pipe_path = RESP_PIPE_PATH;
        register_pipe_path = REGISTER_PIPE_PATH;
#endif

        Client client = {-1,-1,0,client_id,getpid()};


        if (cloudIst_connect(req_pipe_path, resp_pipe_path, register_pipe_path,&client)) {
            return 1;
        }
        g_req_fd = client.req_fd;
        run_commands(input_fd,&client);

        int ret = 0;

        if (cloudIst_disconnect(&client) != 0)
            ret = 1;

        unlink(req_pipe_path);
        unlink(resp_pipe_path);
        if (close(client.req_fd) == -1)
        {
            ret = 1;
        }
        if (close(client.resp_fd) == -1)
        {
            ret = 1;
        }
        if (close(input_fd) == -1) {
            perror("Error closing input file");
            ret = 1;
        }
        return ret;
    }

void run_commands(int fd,Client* client) {
    
    if (fd == STDIN_FILENO) {
            printf("Enter \"H\" to check available commands!\n\n");
            fflush(stdout);
        }

    while (1) {
        if (fd == STDIN_FILENO) {
            printf("> ");
            fflush(stdout);
        }

        ParsedCommand cmd = {0};
        parse_cmd(fd, &cmd);

        if (cmd.type == EOC)
            break;
        
        if (cmd.type == CMD_INVALID)
            continue;

        if (send_command(&cmd,client)) {
           //EOC and CMD_INVALID should not be passed to send_command
           break;
        }
    }
}
