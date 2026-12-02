#include <arpa/inet.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "../include/user.h"
#include "../include/parametri.h"

// Stabilisce la connessione con la lavagna e aggiorna server_fd con il socket della connessione
int connessione_lavagna(int *server_fd){
    struct sockaddr_in server_addr;

    *server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if(*server_fd < 0){
        perror("[UTENTE] Errore nella creazione del socket");
        return -1;
    }
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(SERVER_PORT);

    if(inet_pton(AF_INET, SERVER_ADDR, &server_addr.sin_addr) <= 0){
        fprintf(stderr,"[UTENTE] Errore nella conversione dell'indirizzo IP\n");
        close(*server_fd);
        return -1;
    }

    printf("[UTENTE] Tentativo di connessione alla lavagna su %s:%d\n", SERVER_ADDR, SERVER_PORT);
    if(connect(*server_fd, (struct sockaddr*)&server_addr, sizeof(server_addr)) < 0){
        perror("[UTENTE] Errore nella connessione alla lavagna");
        close(*server_fd);
        return -1;
    }

    printf("[UTENTE] Connessione alla lavagna stabilita con successo!\n");
    return 1;
}

// Notifica la registrazione dell'utente alla lavagna
int send_hello(int server_fd, int port){
    Packet msg;
    memset(&msg, 0, sizeof(msg));

    msg.type = htonl(HELLO);
    msg.sender_port = htonl(port);

    if(send_msg(server_fd, port, msg, 0) > 0){
        printf("[UTENTE: %d] Messaggio HELLO inviato con successo\n", port);
        // Genero qua il seme per i valori casuali, in modo da minimizzare la possibilità che più utenti abbiano lo stesso seme
        srand(time(NULL));
        return 1;
    }
    return -1;
}

/**
 *  Comunica alla lavagna la creazione di una nuova card.
 */
void send_create_card(int server_fd, int port, char *testo){
    Packet msg;
    memset(&msg, 0, sizeof(msg));
    msg.type = htonl(CREATE_CARD);
    msg.sender_port = htonl(port);
    crea_carta(&msg.card, -1, testo, -1, time(NULL), NULL);

    if(send_msg(server_fd, port, msg, 0) > 0)
        printf("[UTENTE: %d] Messaggio CREATE_CARD inviato con successo\n", port);
}

// Notifica alla lavagna la disconnessione dell'utente
void send_quit(int server_fd, int client_fd, int port){
    Packet msg;
    memset(&msg, 0, sizeof(msg));

    msg.type = htonl(QUIT);
    msg.sender_port = htonl(port);

    if(send_msg(server_fd, port, msg, 0) > 0)
        printf("[UTENTE: %d] Messaggio QUIT inviato con successo\n", port);
    // chiudo i socket indistintamente da come sia andata la send
    close(server_fd);
    close(client_fd);
}

// Risponde al messaggio PING inviato dalla lavagna con un messaggio PONG
void send_pong(int server_fd, int port){
    Packet msg;
    memset(&msg, 0, sizeof(msg));

    msg.type = htonl(PONG_LAVAGNA);
    msg.sender_port = htonl(port);

    if(send_msg(server_fd, port, msg, 0) > 0)
        printf("[UTENTE: %d] Messaggio PONG inviato con successo\n", port);
}

/**
 * Gestisce la ricezione di un messaggio SEND_USER_LIST dalla lavagna.
 */
void receive_user_list(int port, Packet *msg){
    printf("[UTENTE: %d] Ricevuta SEND_USER_LIST dalla lavagna.\n", port);
    int num_utenti = ntohl(msg->cost);
    printf("[UTENTE: %d] Numero di utenti connessi (incluso me): %d\n", port, num_utenti);
    for(int i=0; i<num_utenti-1; ++i){
        printf("  -> Utente con porta: %d\n", ntohl(msg->data[i]));
    }
}

/**
 * Gestisce la ricezione di un messaggio AVAILABLE_CARD dalla lavagna.
 * In key_tempo_lavoro viene salvato il valore n generato all'interno di CHOOSE_USER
 */
int receive_available_card(int server_fd, int peer_listener_fd, int port, Packet *msg, int *key_tempo_lavoro){
    printf("[UTENTE: %d] Ricevuta AVAILABLE_CARD dalla lavagna.\n", port);
    int card_id = ntohl(msg->card.ID);
    printf("[ID Card: %d] \"%s\"\n", card_id, msg->card.text);
    
    int num_utenti = ntohl(msg->cost)-1;
    printf("[UTENTE: %d] Numero di utenti connessi (incluso me): %d\n", port, num_utenti+1);
    printf("[UTENTE: %d] Avvio protocollo per la scelta dell'utente a cui assegnare la card.\n", port);
    int vincitore = choose_user(num_utenti, port, peer_listener_fd, msg, key_tempo_lavoro);

    if(vincitore == port){
        printf("[UTENTE: %d] Ho vinto la scelta della card. Invio ACK_CARD alla lavagna.\n", port);
        if(send_ack_card(server_fd, port, card_id) < 0){
            printf("[UTENTE: %d] Non e' stato possibile inviare l'ACK_CARD alla lavagna.\n", port);
            return -1;
        }
        return card_id;
    } else if(vincitore == -1){
        return -1;
    } else {
        printf("[UTENTE: %d] Non ho vinto la scelta della card. Utente vincitore: %d\n", port, vincitore);
        return -1;
    }
}

/**
 * Protocollo Choose User: ogni utente genera un numero casuale e lo invia agli altri utenti connessi. 
 * L'utente con il numero più basso viene scelto come vincitore. 
 * In caso di parità, vince l'utente con la porta più bassa.
 * Ritorna -1 in caso di errore.
 * Key_tempo_lavoro = n costo generato
 */
int choose_user(int num_utenti, int port, int peer_listener_fd, Packet *msg_available_card, int *key_tempo_lavoro){
    int n = rand();
    *key_tempo_lavoro = n;
    int vincitore = port;
    Packet msg;
    memset(&msg, 0, sizeof(msg));
    msg.type = htonl(CHOOSE_USER);
    msg.sender_port = htonl(port);
    msg.cost = htonl(n);

    for(int i=0; i<num_utenti; ++i){
        int utente_port = ntohl(msg_available_card->data[i]);
        if(send_msg_to_peer(utente_port, &msg) < 0)
            // in caso di errore nella send interrompo il protocollo
            return -1;
    }

    int min_costo = n;
    for(int i=0; i<num_utenti; ++i){ 
        Packet msg_receive;
        if(receive_da_peer(peer_listener_fd, &msg_receive) < 0){
            fprintf(stderr,"[UTENTE: %d] Errore nella ricezione del messaggio da un peer\n", port);
            return -1;
        }
        int costo_peer = ntohl(msg_receive.cost);
        int porta_peer = ntohl(msg_receive.sender_port);
        if(costo_peer < min_costo || (costo_peer == min_costo && porta_peer < vincitore)){
            min_costo = costo_peer;
            vincitore = porta_peer;
        }
    }
    return vincitore;
}

/**
 *  l’utente conferma di aver ricevuto l’assegnazione dell’attività,
 *  così la lavagna può spostare la card nella colonna "DOING".
 */
int send_ack_card(int server_fd, int port, int card_id){
    Packet msg;
    memset(&msg, 0, sizeof(msg));
    msg.type = htonl(ACK_CARD);
    msg.sender_port = htonl(port);
    msg.card.ID = htonl(card_id);

    if(send_msg(server_fd, port, msg, 0) > 0){
        printf("[UTENTE: %d] Messaggio ACK_CARD inviato con successo\n", port);
        return 1;
    }
    return -1;
}

/**
 *  l’utente conferma di aver completato l'attività,
 *  così la lavagna può spostare la card nella colonna "DONE".
 */
int send_card_done(int server_fd, int port, int card_id){    
    Packet msg;
    memset(&msg, 0, sizeof(msg));
    msg.type = htonl(CARD_DONE);
    msg.sender_port = htonl(port);
    msg.card.ID = htonl(card_id);

    if(send_msg(server_fd, port, msg, 0) > 0){
        printf("[UTENTE: %d] Messaggio CARD_DONE inviato con successo\n", port);
        return 1;
    }
    return -1;
}

// l'utente invia al server il messaggio SHOW_LAVAGNA
void send_show_lavagna(int server_fd, int port){
    Packet msg;
    memset(&msg, 0, sizeof(msg));
    msg.type = htonl(SHOW_LAVAGNA);
    msg.sender_port = htonl(port);

    if(send_msg(server_fd, port, msg, 0) > 0)
        printf("[UTENTE: %d] Messaggio SHOW_LAVAGNA inviato con successo\n", port);
}

// Chiede alla lavagna di mandargli la lista di tutti gli utenti connessi (tranne sé stesso).
void request_user_list(int server_fd, int port){
    Packet msg;
    memset(&msg, 0, sizeof(msg));
    msg.type = htonl(SEND_USER_LIST);
    msg.sender_port = htonl(port);

    if(send_msg(server_fd, port, msg, 0) > 0)
        printf("[UTENTE: %d] Messaggio SEND_USER_LIST inviato con successo\n", port);
}