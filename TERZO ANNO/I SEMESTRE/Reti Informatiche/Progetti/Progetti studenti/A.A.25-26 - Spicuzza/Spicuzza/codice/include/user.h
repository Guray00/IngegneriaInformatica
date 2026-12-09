#ifndef UTENTE_H
#define UTENTE_H

#include <time.h>
#include "../include/packet.h"

typedef struct{
    int port;       // porta dell'utente
    int socket_fd;  // socket dell'utente

    time_t tempo_ping;
} User;

int connessione_lavagna(int *server_fd); // Stabilisce la connessione con la lavagna e aggiorna server_fd con il socket della connessione
int send_hello(int server_fd, int port); // Notifica la registrazione dell'utente alla lavagna
void send_create_card(int server_fd, int port, char *testo); // Comunica alla lavagna la creazione di una nuova card
void send_quit(int server_fd, int client_fd, int port); // Notifica alla lavagna la disconnessione dell'utente
void send_pong(int server_fd, int port); // Risponde al messaggio PING inviato dalla lavagna con un messaggio PONG
void receive_user_list(int port, Packet *msg); // Gestisce la ricezione di un messaggio SEND_USER_LIST dalla lavagna
int receive_available_card(int server_fd, int peer_listener_fd, int port, Packet *msg, int *key_tempo_lavoro); // Gestisce la ricezione di un messaggio AVAILABLE_CARD dalla lavagna. In key_tempo_lavoro viene salvato il valore n generato all'interno di CHOOSE_USER
int choose_user(int num_utenti, int port, int peer_listener_fd, Packet *msg_available_card, int *key_tempo_lavoro); // Protocollo Choose User: ogni utente genera un numero casuale e lo invia agli altri utenti connessi. L'utente con il numero più basso viene scelto come vincitore. In caso di parità, vince l'utente con la porta più bassa. Ritorna -1 in caso di errore. Key_tempo_lavoro = n costo generato
int send_ack_card(int server_fd, int port, int card_id); // l’utente conferma di aver ricevuto l’assegnazione dell’attività, così la lavagna può spostare la card nella colonna "DOING".
int send_card_done(int server_fd, int port, int card_id); // l'utente conferma di aver completato l'attività, così la lavagna può spostare la card nella colonna "DONE".
void send_show_lavagna(int server_fd, int port); // l'utente invia al server il messaggio SHOW_LAVAGNA
void request_user_list(int server_fd, int port); // Chiede alla lavagna di mandargli la lista di tutti gli utenti connessi (tranne sé stesso).

#endif
