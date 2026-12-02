#include <stdlib.h>
#include <unistd.h>
#include <stdio.h>
#include <string.h>
#include <netinet/in.h>
#include <signal.h>
#include "include/lavagna.h"

int server_fd;

//ridefinizione della gestione dei segnali SIGHUP, SIGINT e SIGTERM in modo che il socket del server venga chiuso
void signal_handler(int sig)
{
    if(sig == SIGHUP || sig == SIGINT || sig == SIGTERM){
        printf("\r\033[KRicevuto segnale: %s\n", (sig == SIGHUP ? "SIGHUP" : sig == SIGINT ? "SIGINT" : "SIGTERM"));
        if(server_fd != -1){
            close(server_fd);
        }
        exit(EXIT_SUCCESS);
    }
}

int main(){
    int client_fd;
    struct sockaddr_in server_addr, client_addr;
    Lavagna lavagna;

    if(inizializza_lavagna(&lavagna) < 0){
        printf("[LAVAGNA] Impossibile proseguire\n");
        exit(EXIT_FAILURE);
    }
    

    signal(SIGHUP, signal_handler);
    signal(SIGINT, signal_handler);
    signal(SIGTERM, signal_handler);

    server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if(server_fd < 0){
        perror("[LAVAGNA] Errore nella creazione del socket per la lavagna");
        exit(EXIT_FAILURE);
    }
   
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(SERVER_PORT);

    int opt = 1;
    // Abilito il riutilizzo immediato dell'indirizzo e della porta in caso di riavvio
    // immediato a seguito di chiusura o crash della lavagna.
    if(setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) < 0){
        perror("[LAVANGA] Errore in setsockopt(SO_REUSEADDR)");
        close(server_fd);
        exit(EXIT_FAILURE);
    }

    if(bind(server_fd, (struct sockaddr*)&server_addr, sizeof(server_addr))  < 0){
        perror("[LAVAGNA] Errore nella bind della porta della lavagna");
        exit(EXIT_FAILURE);
    }
    if(listen(server_fd, MAX_UTENTI) < 0){
        perror("[LAVAGNA] Errore nella listen della lavagna");
        exit(EXIT_FAILURE);
    }
    
    fd_set master_set, read_fds;
    int fd_max;

    FD_ZERO(&master_set);
    FD_ZERO(&read_fds);
    FD_SET(server_fd, &master_set);
    FD_SET(STDIN_FILENO, &master_set);
    fd_max = server_fd;

    printf("[LAVAGNA] Avviata\n");
    printf("[LAVAGNA] In attesa di utenti...\n");
    show_lavagna(&lavagna);

    while(1){
        read_fds = master_set;

        struct timeval timer;
        timer.tv_sec = 2;
        timer.tv_usec = 0;

        if(select(fd_max+1, &read_fds, NULL, NULL, &timer) < 0){
            perror("[LAVAGNA] Errore critico nella select");
            break;
        }
        time_t now = time(NULL);
        // Gestione utente inattivo in DOING
        Card *doing_card = lavagna.colonna[DOING].card;
        if(doing_card != NULL){
            int u_port = doing_card->user_port;
            if(u_port != -1){
                int j = trova_indice_utente(&lavagna, u_port);
                if(j>=0 && now - doing_card->last_modified >= INACTIVITY_TIME ){
                    // Utente a cui devo mandare il PING
                    if(lavagna.utenti_connessi[j].tempo_ping == 0){
                        printf("[LAVAGNA] La card %d e' in doing da %ld secondi. Invio PING_USER all'utente %d...\n", doing_card->ID, (long)(now-doing_card->last_modified), u_port);
                        send_ping(lavagna.utenti_connessi[j].socket_fd, u_port);
                        lavagna.utenti_connessi[j].tempo_ping = now;
                    // Utente da cui non ho ricevuto il PONG in tempo
                    } else if(now - lavagna.utenti_connessi[j].tempo_ping >= MAX_PONG_WAIT){
                        int fd = no_pong_received(&lavagna, u_port);
                        if(fd >= 0){
                            close(fd);
                            FD_CLR(fd, &master_set);
                            show_lavagna(&lavagna);
                            send_available_card(&lavagna);
                        }
                    }
                }
            }
        }
        // L'asta in corso sta durando troppo -> protocollo CHOOSE_USER si è fermato per un problema
        if(lavagna.inizio_asta != 0 && now - lavagna.inizio_asta >= TIMEOUT_ASTA){
            lavagna.inizio_asta = 0;
            printf("[LAVAGNA] TIMEOUT ASTA  %ds scaduto! Non ho ricevuto nessun ACK_CARD.\n", TIMEOUT_ASTA);
            printf("          RILANCIO l'asta...\n");
            if(send_available_card(&lavagna) < 0){
                printf("          Non sono riuscito a rilanciare l'asta\n");
                printf("          Utenti connessi: %d\n", lavagna.n_user);
            }
            // non rilancio show_lavagna() perché non è cambiato lo stato delle carte.
        }

        for(int i=0; i<=fd_max; ++i){
            if(FD_ISSET(i, &read_fds)){
                // Gestione input da terminale
                if(i == STDIN_FILENO){
                    char buffer[256] = {0};
                    if(fgets(buffer, sizeof(buffer), stdin) != NULL && strncmp(buffer, "SHOW_LAVAGNA", 12) == 0){
                        show_lavagna(&lavagna);
                    }
                    continue;
                // Gestione nuove connessioni
                } else if(i == server_fd){
                    socklen_t client_len = sizeof(client_addr);
                    client_fd = accept(server_fd, (struct sockaddr*)&client_addr, &client_len);
                    if(client_fd < 0)
                        perror("[LAVAGNA] Errore nella accept");
                    else{
                        printf("[LAVAGNA] Connessione dell'utente sul socket %d accettata\n", client_fd);
                        FD_SET(client_fd, &master_set);
                        fd_max = client_fd > fd_max ? client_fd : fd_max;
                    }
                // Gestione ricezione messaggi dagli utenti
                } else {
                    Packet msg_receive = {0};
                    client_fd = i;
                    ssize_t bytes = recv(i, &msg_receive, sizeof(Packet), 0);
                    int u_port = port_from_client_socket(&lavagna, client_fd);
                    // Utente disconnesso
                    if(bytes <= 0){
                        printf("[LAVAGNA] Utente sul socket %d disconnesso\n", client_fd);
                        if(u_port != -1){
                            rimuovi_utente(&lavagna, u_port);
                            if(sposta_carta_utente_disconnesso(&lavagna, u_port)){
                                show_lavagna(&lavagna);
                                send_available_card(&lavagna);
                            }
                        }
                        close(client_fd);
                        FD_CLR(client_fd, &master_set);
                    } else {
                        int m_tipo = ntohl(msg_receive.type);
                        // Per HELLO non è necessario verificare la validità del Mittente
                        // Poiché non è ancora registrato
                        if(m_tipo == HELLO){
                            if(receive_hello(&lavagna, client_fd, &msg_receive))
                                send_available_card(&lavagna);
                            else{
                                close(client_fd);
                                FD_CLR(client_fd, &master_set);
                            }
                            continue;
                        }
                        // Controllo la validità del mittente
                        if(!isValidMittente(&lavagna, client_fd, &msg_receive)){
                            fprintf(stderr, "[LAVAGNA] Messaggio %d scartato: mittente %d non coerente con il socket %d!\n", m_tipo, ntohl(msg_receive.sender_port), client_fd);
                            continue;
                        }
                        switch(m_tipo){
                            case CREATE_CARD:
                                if(receive_create_card(&lavagna, &msg_receive)){
                                    show_lavagna(&lavagna);
                                    send_available_card(&lavagna);
                                }
                                break;
                            case QUIT:
                                char flag = 'f';
                                receive_quit(&lavagna, &msg_receive, &flag);
                                close(client_fd);
                                FD_CLR(client_fd, &master_set);
                                if(flag == 't'){
                                    show_lavagna(&lavagna);
                                    send_available_card(&lavagna);
                                }
                                break;
                            case SEND_USER_LIST:
                                send_user_list(&lavagna, client_fd, u_port);
                                break;
                            case SHOW_LAVAGNA:
                                show_lavagna(&lavagna);
                                break;
                            case PONG_LAVAGNA:
                                int j = trova_indice_utente(&lavagna, u_port);
                                lavagna.utenti_connessi[j].tempo_ping = 0;
                                lavagna.colonna[1].card->last_modified = time(NULL);
                                break;
                            case ACK_CARD:
                                if(receive_ack_card(&lavagna, &msg_receive))
                                    show_lavagna(&lavagna);
                                break;
                            case CARD_DONE:
                                if(receive_card_done(&lavagna, &msg_receive)){
                                    show_lavagna(&lavagna);
                                    send_available_card(&lavagna);
                                }
                                break;
                            default:
                                fprintf(stderr, "[LAVAGNA] Tipo pacchetto sconosciuto: %d\n", m_tipo);
                                break;
                        }
                    }
                }
            }
        }
    }
    close(server_fd);
    exit(EXIT_SUCCESS);
}