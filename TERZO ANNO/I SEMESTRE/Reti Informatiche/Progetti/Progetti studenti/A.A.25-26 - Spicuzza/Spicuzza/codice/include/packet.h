#ifndef PACKET_H
#define PACKET_H

#ifndef CARD_H
#include "../include/card.h"
#endif

typedef enum {
    HELLO, QUIT, CREATE_CARD, MOVE_CARD, SHOW_LAVAGNA, 
    SEND_USER_LIST, PING_USER, PONG_LAVAGNA, CARD_DONE,
    // Comandi Matricole Pari
    AVAILABLE_CARD, CHOOSE_USER, ACK_CARD
} MessageType;

typedef struct {
    MessageType type;       // Identificativo del tipo di messaggio
    int sender_port;        // Porta del mittente del messaggio
    Card card;              // Eventuale Carta passata con il messaggio
    int cost;               // Usato tra gli utenti per comunicare il proprio costo per il protocollo Choose_User o dalla lavagna per inviare specifiche informazioni
    int data[MAX_UTENTI];   // Usato dalla lavagna per mandare la lista degli utenti connessi
} Packet;

int send_msg(int receiver_fd, int port, Packet msg, int sender_name); // Invia un messaggio al receiver e notifica eventuali errori di invio
int send_msg_to_peer(int peer_port, Packet *msg); // Funzione utilizzata dagli utenti per inviare messaggi tra di loro. Crea un socket, si connette al peer e invia il messaggio.
int receive_da_peer(int peer_listener_fd, Packet *msg); // Funzione utilizzata dagli utenti per ricevere messaggi dai peer. Riceve un messaggio da un peer e notifica eventuali errori di ricezione.

#endif