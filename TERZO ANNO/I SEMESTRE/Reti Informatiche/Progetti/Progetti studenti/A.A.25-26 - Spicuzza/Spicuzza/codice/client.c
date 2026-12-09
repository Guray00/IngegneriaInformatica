
#include <stdlib.h>
#include <unistd.h>
#include <stdio.h>
#include <string.h>
#include <netinet/in.h>
#include <signal.h>
#include "include/user.h"

int server_fd;
int client_fd;
int client_port;

//ridefinizione della gestione dei segnali SIGHUP, SIGINT e SIGTERM in modo che i socket vengano chiusi
void signal_handler(int sig)
{
    if(sig == SIGHUP || sig == SIGINT || sig == SIGTERM){
        printf("\r\033[KRicevuto segnale: %s\n", (sig == SIGHUP ? "SIGHUP" : sig == SIGINT ? "SIGINT" : "SIGTERM"));
        if(server_fd != -1 && client_port != -1){
            send_quit(server_fd, client_fd, client_port);
        } else{
            if(server_fd != -1){
                close(server_fd);
            }
            if(client_fd != -1){
                close(client_fd);
            }
        }
        exit(EXIT_SUCCESS);
    }
}

int main(int argc, char *argv[]){
    if(argc < 2){
        printf("[UTENTE] ATTENZIONE: richiesto ./utente <porta>\n");
        printf("         %d < <porta> <= %d\n", SERVER_PORT, MAX_USER_PORT);
        // Poiché non si riceve un'ACK_Hello dal server, in caso di porta > MAX_USER_PORT l'utente crederà
        // inizialmente di essere stato accettato dal server
        printf("         In caso di <porta> > %d, la lavagna risulterà successivamente disconnessa\n", MAX_USER_PORT);
        exit(EXIT_FAILURE);
    }
    
    client_port = atoi(argv[1]);

    signal(SIGHUP, signal_handler);
    signal(SIGINT, signal_handler);
    signal(SIGTERM, signal_handler);

    client_fd = socket(AF_INET, SOCK_STREAM, 0);
    if(client_fd < 0){
        perror("[UTENTE] Errore nella creazione del socket per il client");
    }

    struct sockaddr_in client_addr;
    memset(&client_addr, 0, sizeof(struct sockaddr_in));
    client_addr.sin_family = AF_INET;
    client_addr.sin_addr.s_addr = INADDR_ANY;   // Ascolto su tutte le interfacce (0.0.0.0)
    client_addr.sin_port = htons(client_port);

    int opt = 1;
    // Abilito il riutilizzo immediato dell'indirizzo e della porta in caso di riavvio
    // immediato a seguito di chiusura o crash del client.
    if(setsockopt(client_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) < 0){
        perror("[UTENTE] Errore in setsockopt(SO_REUSEADDR)");
        close(client_fd);
        exit(EXIT_FAILURE);
    }

    if(bind(client_fd, (struct sockaddr*)&client_addr, sizeof(client_addr)) < 0){
        perror("[UTENTE] Errore nel bind della porta utente");
        exit(EXIT_FAILURE);
    }
    
    if(listen(client_fd, MAX_UTENTI) < 0){
        perror("[UTENTE] Errore nella listen del client.");
        exit(EXIT_FAILURE);
    } 

    if(connessione_lavagna(&server_fd) < 0)
        exit(EXIT_FAILURE);
    
    if(send_hello(server_fd, client_port) <= 0){
        printf("[Utente] Chiusura della connessione in corso\n");
        close(server_fd);
        exit(EXIT_FAILURE);
    }

    fd_set master_set, read_fds;
    int fd_max;

    FD_ZERO(&master_set);
    FD_ZERO(&read_fds);
    FD_SET(server_fd, &master_set);
    FD_SET(STDIN_FILENO, &master_set);
    fd_max = server_fd;

    printf("\nComandi possibili:\n");
    printf("    ->  QUIT\n");
    printf("    ->  CREATE_CARD <testo: massimo %d caratteri>\n", MAX_LEN);
    printf("    ->  SEND_USER_LIST\n");
    printf("    ->  SHOW_LAVAGNA (per mostrare sul terminale del server la lavagna, non ha effetti per l'utente)\n\n");
    while(1) {
        read_fds = master_set;

        struct timeval timer;
        timer.tv_sec = 2;
        timer.tv_usec = 0;

        if(select(fd_max+1, &read_fds, NULL, NULL, &timer) < 0){
            perror("[UTENTE] Errore critico nella select");
            break;
        }
        // Gestione input da terminale
        if(FD_ISSET(STDIN_FILENO, &read_fds)) {
            char buffer[256] = {0};
            if(fgets(buffer, sizeof(buffer), stdin) != NULL) { 
                buffer[strcspn(buffer, "\n")] = 0;

                if(!strncmp(buffer, "QUIT", 4)){
                    send_quit(server_fd, client_fd, client_port);
                    break;
                } else if(!strncmp(buffer, "CREATE_CARD", 11) || !strncmp(buffer, "CREATE CARD", 11)){
                    char *txt = buffer + 11;
                    while(*txt == ' ') txt++;
                    send_create_card(server_fd, client_port, txt);
                } else if(!strncmp(buffer, "SEND_USER_LIST", 14) || !strncmp(buffer, "SEND USER LIST", 14)){
                    request_user_list(server_fd, client_port);
                }  else if(!strncmp(buffer, "SHOW_LAVAGNA", 12) || !strncmp(buffer, "SHOW LAVAGNA", 12)){
                    send_show_lavagna(server_fd, client_port);
                } else {
                    fprintf(stderr, "[UTENTE: %d] Comando non riconosciuto!\n", client_port);
                }
            }
        }
        // Gestione ricezione messaggi dal server
        if(FD_ISSET(server_fd, &read_fds)){
            Packet msg_receive = {0};
            ssize_t bytes = recv(server_fd, &msg_receive, sizeof(Packet), 0);
            if(bytes <= 0){
                printf("[UTENTE: %d] La lavagna si e' disconnessa. Chiusura client.\n", client_port);
                break;
            }
            int m_tipo = ntohl(msg_receive.type);
            printf("\n");
            switch(m_tipo){
                case SEND_USER_LIST:
                    receive_user_list(client_port, &msg_receive);
                    break;
                case PING_USER:
                    send_pong(server_fd, client_port);
                    break;
                case AVAILABLE_CARD:
                    int key;
                    int card_id = receive_available_card(server_fd, client_fd, client_port, &msg_receive, &key);
                    if(card_id >= 0){
                        printf("[UTENTE: %d] Sto lavorando alla carta %d\n", client_port, card_id);
                        int tempo_lavoro = (key % WORK_TIME) + 1;
                        sleep(tempo_lavoro); // Simulo l'elaborazione della card
                        printf("[UTENTE: %d] dopo %ds ho finito di lavorare alla carta %d\n", client_port, tempo_lavoro, card_id);
                        if(send_card_done(server_fd, client_port, card_id) < 0){
                            fprintf(stderr, "[UTENTE: %d] Non è stato possibile inviare CARD_DONE per la carta %d alla lavagna\n", client_port, card_id);
                        }
                    }
                    break;
                default:
                    fprintf(stderr, "[UTENTE: %d] Tipo pacchetto sconosciuto: %d\n", client_port, m_tipo);
                    break;
            }
        }
    }
    close(server_fd);
    close(client_fd);
    printf("[UTENTE: %d] Client terminato.\n", client_port);
    exit(EXIT_SUCCESS);
}