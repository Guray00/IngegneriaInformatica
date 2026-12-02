#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <arpa/inet.h>
#include "../include/lavagna.h"

/*
 *  Inizializza la lavanga con ID=SERVER_PORTe INITIAL_CARD card iniziali in TO_DO
 *  Se INITIAL_CARD > MAX_CARD, inizializza solo MAX_CARD card.
 *  La funzione si appoggia a un file di testo, se in tale file sono presenti meno di INITIAL_CARD carte
 *  n_cards nella lavagna sarà comunque settato a INITIAL_CARD, anche se il file contiene meno carte.
*/
int inizializza_lavagna(Lavagna* l){
    memset(l, 0, sizeof(Lavagna));
    l->ID = SERVER_PORT;
    for(int i=0; i<3; ++i)
        crea_colonna(&l->colonna[i], i);
    int ret = inizializza_colonna_TODO(&l->colonna[TO_DO]);
    l->n_card = INITIAL_CARD < MAX_CARD ? INITIAL_CARD : MAX_CARD;
    return ret;
};

// Mostra lo stato attuale della lavagna
void show_lavagna(const Lavagna *l) {
    if (l == NULL) {
        fprintf(stderr, "[LAVAGNA] Errore: Lavagna non trovata.\n");
        return;
    }

    printf("\n======================================================================\n");
    printf("                        (Lavagna: %d)\n", l->ID);
    printf("======================================================================\n");

    for (int i = TO_DO; i <= DONE; i++) {
        printf("+--------------------------------------------------------------------+\n");
        printf("| %-66s |\n", l->colonna[i].name);
        printf("+--------------------------------------------------------------------+\n");

        const Card *curr = l->colonna[i].card;

        if (curr == NULL) {
            printf("    [NON CI SONO CARTE]\n");
        } else {
            while (curr != NULL) {
                char time_str[64];
                struct tm *tm_info = localtime(&curr->last_modified);

                if (tm_info != NULL) {
                    strftime(time_str, sizeof(time_str), "%H:%M:%S", tm_info);
                } else {
                    snprintf(time_str, sizeof(time_str), "%s", "N/A");
                }

                switch (i) {
                    case TO_DO:
                        printf("    [ID Card: %d] \"%s\"\n", curr->ID, curr->text);
                        printf("           └─ Ultima modifica: %s\n", time_str);
                        break;

                    case DOING:
                        printf("    [ID Card: %d] \"%s\"\n", curr->ID, curr->text);
                        printf("           ├─ In carico all'utente (porta): %d\n", curr->user_port);
                        printf("           └─ Ultima modifica: %s\n", time_str);
                        break;

                    case DONE:
                        printf("    [ID Card: %d] \"%s\"\n", curr->ID, curr->text);
                        printf("           ├─ Completata dall'utente (porta): %d\n", curr->user_port);
                        printf("           └─ Ultima modifica: %s\n", time_str);
                    default:
                        break;
                }
                curr = (const Card*)curr->next;
            }
        }
    }
    printf("======================================================================\n");
    printf("======================================================================\n\n");
}

/** 
*   Controlla la validità della porta dell'utente al momento della registrazione
*   Server port < port <= MAX_USER_PORT 
*   Porta non usata da un altro utente
*/
int isValidID(const Lavagna *l, int port){
    if(port <= SERVER_PORT || port > MAX_USER_PORT)
        return 0;
    for(int i=0; i<l->n_user; ++i)
        if(l->utenti_connessi[i].port==port)
            return 0;
    return 1;
}

/**
*   Gestice la richiesta di registrazione di un utente. 
*   Salva la loro porta e tiene il conto degli utenti connessi.
 */
int receive_hello(Lavagna *l, int client_fd, Packet *msg){
    if(l == NULL){
        fprintf(stderr, "[LAVAGNA] Errore: Lavagna non trovata.\n");
        return 0;
    }
    if(l->n_user >= MAX_UTENTI){
        fprintf(stderr, "[LAVAGNA] Impossibile registrare l'utente: raggiunto limite massimo.\n");
        return 0;
    }
    if(!isValidID(l, ntohl(msg->sender_port))){
        fprintf(stderr, "[LAVAGNA] Porta dell'utente non valida.\n");
        return 0;
    }

    l->utenti_connessi[l->n_user].port = ntohl(msg->sender_port);
    l->utenti_connessi[l->n_user].socket_fd = client_fd;
    l->utenti_connessi[l->n_user].tempo_ping = 0;
    l->n_user++;

    printf("[LAVAGNA] Utente registrato dalla porta %d. Utenti connessi: %d\n", ntohl(msg->sender_port), l->n_user);
    return 1;
}

//Gestice la richiesta di creazione di una nuova carta
int receive_create_card(Lavagna *l, Packet *msg){
    if(l == NULL){
        fprintf(stderr, "[LAVAGNA] Errore: Lavagna non trovata.\n");
        return 0;
    }
    if(l->n_card >= MAX_CARD){
        fprintf(stderr, "[LAVAGNA] Impossibile creare la card: raggiunto limite massimo.\n");
        return 0;
    }

    Card *new_card =(Card *)malloc(sizeof(Card));
    if(new_card == NULL){
        perror("[LAVAGNA] malloc Card fallita");
        return -1;
    }

    copia_carta(new_card, &msg->card);
    new_card->ID = l->n_card++;
    
    inserisci_card(&l->colonna[TO_DO], new_card);

    printf("[LAVAGNA] Nuova card creata nella colonna TO DO. Totale card: %d\n", l->n_card);
    return 1;
}

/**
 *  Rimuove un utente dalla lista degli utenti connessi alla lavagna.
 *  Ritorna il socket dell'utente rimosso.
*/
 int rimuovi_utente(Lavagna *l, int client_port){
    int indice_utente = -1;
    int client_fd = -1;
    
    for(int i = 0; i < l->n_user; ++i){
        if(l->utenti_connessi[i].port == client_port){
            indice_utente = i;
            client_fd = l->utenti_connessi[i].socket_fd;
            break;
        }
    }

    if(indice_utente == -1){
        fprintf(stderr, "[LAVAGNA] Errore: Utente non trovato.\n");
        return -1;
    }

    for(int i = indice_utente; i < l->n_user - 1; ++i){
        l->utenti_connessi[i] = l->utenti_connessi[i + 1];
    }
    l->n_user--;
    return client_fd;
}

// Funzione che sposta la carta dalla colonna doing alla colonna to_do dell'utente disconnesso, se presente
int sposta_carta_utente_disconnesso(Lavagna *l, int client_port){
    Card *curr = l->colonna[DOING].card;
    // Essendo che solo una carta alla volta può essere in DOING, non importerebbe implementare lo scorrimento di una lista
    // Ma inizialmente avevo inteso che più carte potessero essere in lavorazione contemporaneamente
    while (curr != NULL) {
        Card *next = (Card *)curr->next;
        if (curr->user_port == client_port){
            curr->user_port = -1;
            esegui_move_card(l, DOING, TO_DO, curr->ID);
            return 1;
        }
        curr = next; 
    }
    return 0;
}

/**
 *  Gestice la richiesta di disconnessione di un utente.
 *  Ritorna il socket dell'utente rimosso.
 *  flag='t' se è avvenuta una modificata alla lavagna, 'f' altrimenti.
 */
int receive_quit(Lavagna *l, Packet *msg, char* flag){
    *flag = 'f';
    if(l == NULL){
        fprintf(stderr, "[LAVAGNA] Errore: Lavagna non trovata.\n");
        return -1;
    }

    int client_port = ntohl(msg->sender_port);
    int fd = rimuovi_utente(l, client_port);
    if(fd >= 0){
        printf("[LAVAGNA] Utente disconnesso dalla porta %d. Utenti connessi: %d\n", client_port, l->n_user);
        if(sposta_carta_utente_disconnesso(l, client_port)){
            *flag = 't';
        }
    }
    return fd;
}

/**
 *  Esegue lo spostamento di una carta da una colonna all'altra
 *  Aggiorna il timestamp della carta
 */
Card* esegui_move_card(Lavagna *l, Role from, Role to, int card_id) {
    if (l == NULL) {
        fprintf(stderr, "[LAVAGNA] Errore: Lavagna non trovata.\n");
        return NULL;
    }
    
    Card *card = estrai_card(&l->colonna[from], card_id);
    if (card != NULL) {
        card->last_modified = time(NULL);
        inserisci_card(&l->colonna[to], card);
    }
    return card;
}

/**
 * Manda all'utente connesso alla porta client_port
 * la lista degli utenti connessi alla lavagna, escludendo l'utente stesso.
 * Nel campo cost sarà presente il numero di utenti connessi,
 * mentre nel campo data saranno presenti le porte degli utenti connessi (escluso client_port).
 */
void send_user_list(Lavagna *l, int client_fd, int client_port) {
    if (l == NULL) {
        fprintf(stderr, "[LAVAGNA] Errore: Lavagna non trovata.\n");
        return;
    }

    Packet msg;
    memset(&msg, 0, sizeof(msg));
    msg.type = htonl(SEND_USER_LIST);
    msg.sender_port = htonl(SERVER_PORT);
    msg.cost = htonl(l->n_user);
    for(int i=0, j=0; i<l->n_user; ++i)
        if(l->utenti_connessi[i].port != client_port)
            msg.data[j++] = htonl(l->utenti_connessi[i].port);

    if(send_msg(client_fd, client_port, msg, 1) > 0)
        printf("[LAVAGNA] Lista utenti inviata all'utente della porta %d.\n", client_port);
}

// Invia un messaggio PING all'utente connesso alla porta client_port
void send_ping(int client_fd, int client_port){
    Packet msg;
    memset(&msg, 0, sizeof(msg));
    msg.type = htonl(PING_USER);
    msg.sender_port = htonl(SERVER_PORT);

    if(send_msg(client_fd, client_port, msg, 0) > 0)
        printf("[LAVAGNA] Messaggio PING inviato all'utente della porta %d.\n", client_port);
}

/** 
 *  Gestisce il caso in cui non viene ricevuto un PONG dall'utente della porta client_port
 *  Ritorna il socket dell'utente rimosso.
 */
int no_pong_received(Lavagna *l, int client_port){
    if(l == NULL) {
        fprintf(stderr, "[LAVAGNA] Errore: Lavagna non trovata.\n");
        return -1;
    }
    printf("[LAVAGNA] Nessun PONG ricevuto dall'utente della porta %d.\n", client_port);
    printf("[LAVAGNA] Si considera l'utente della porta %d come disconnesso. Revoca della card in corso.\n", client_port);

    int fd = rimuovi_utente(l, client_port);
    if(fd >= 0){
        sposta_carta_utente_disconnesso(l, client_port);
    }
    return fd;
}

/**
 * Invia all'utente la card.
 * Questo comando, oltre alla card, include:
 * nel campo cost il numero di utenti connessi,
 * nel campo data saranno presenti le porte degli utenti connessi (escluso client_port).
 */
void send_card(Lavagna* l, Card card, int client_fd, int client_port) {
    if (l == NULL) {
        fprintf(stderr, "[LAVAGNA] Errore: Lavagna non trovata.\n");
        return;
    }
    if(card.ID == -1){
        fprintf(stderr, "[LAVAGNA] Errore: Card non valida.\n");
        return;
    }

    Packet msg;
    memset(&msg, 0, sizeof(msg));
    msg.type = htonl(AVAILABLE_CARD);
    msg.sender_port = htonl(SERVER_PORT);
    msg.card = card;
    msg.card.ID = htonl(msg.card.ID);
    msg.cost = htonl(l->n_user);
    for(int i=0, j=0; i<l->n_user; ++i)
        if(l->utenti_connessi[i].port != client_port)
            msg.data[j++] = htonl(l->utenti_connessi[i].port);

    send_msg(client_fd, client_port, msg, 1);
}

/*
 *  Se c’è più di un utente registrato, invia a tutti gli utenti 
 *  connessi la prima card della colonna “To Do”.
 *  è permessa solo l'elaborazione di una task alla volta.
*/
int send_available_card(Lavagna* l) {
    if (l == NULL) {
        fprintf(stderr, "[LAVAGNA] Errore: Lavagna non trovata.\n");
        return -1;
    }
    if(l->n_user < 2 || l->colonna[DOING].card != NULL || l->inizio_asta != 0)
        return -1;

    l->inizio_asta = 0;

    Card *card_to_send = l->colonna[TO_DO].card;
    if(card_to_send == NULL){
        printf("\n[LAVAGNA] Nessuna card disponibile da inviare.\n");
        return -1;
    }
    printf("\n[LAVAGNA] Invio della prima carta TO DO agli utenti\n");
    printf("[ID Card: %d] \"%s\"\n", card_to_send->ID, card_to_send->text);
    for(int i=0; i<l->n_user; ++i){
        int client_port = l->utenti_connessi[i].port;
        int client_fd = l->utenti_connessi[i].socket_fd;

        send_card(l, *card_to_send, client_fd, client_port);
    }
    l->inizio_asta = time(NULL);
    return 1;
}

/**
 * Gestisce la ricezione di un messaggio ACK_CARD dalla lavagna:
 * L'utente ha confermato di aver ricevuto l'assegnazione dell'attività,
 * la lavagna può dunque spostare la card nella colonna “Doing”.
 */
int receive_ack_card(Lavagna *l, Packet *msg){
    if (l == NULL) {
        fprintf(stderr, "[LAVAGNA] Errore: Lavagna non trovata.\n");
        return -1;
    }
    int card_id = ntohl(msg->card.ID);
    Card *moved_card = esegui_move_card(l, TO_DO, DOING, card_id);
    if (moved_card != NULL) {
        moved_card->user_port = ntohl(msg->sender_port);
        printf("[LAVAGNA] Carta %d assegnata a %d\n", card_id, moved_card->user_port);
        l->inizio_asta = 0;
        return 1;
    }
    return -1;
}

/**
 * Gestisce la ricezione di un messaggio CARD_DONE dalla lavagna:
 * L'utente ha completato l'attività, la lavagna può dunque spostare
 * la card nella colonna “Done”.
 */
int receive_card_done(Lavagna *l, Packet *msg){
    if (l == NULL) {
        fprintf(stderr, "[LAVAGNA] Errore: Lavagna non trovata.\n");
        return -1;
    }
    int card_id = ntohl(msg->card.ID);
    Card *moved_card = esegui_move_card(l, DOING, DONE, card_id);
    if (moved_card != NULL) {
        moved_card->user_port = ntohl(msg->sender_port);
        printf("[LAVAGNA] Carta %d completata da %d\n", card_id, moved_card->user_port);
        return 1;
    }
    return -1;
}

// Dato un client_port, trova il suo indice nel vettore utenti_connessi
int trova_indice_utente(Lavagna *l, int client_port){
    for(int i=0; i<l->n_user; ++i){
        if(l->utenti_connessi[i].port == client_port)
            return i;
    }
    return -1;
}

// Dato un socket client_fd, trova la porta relativa al client
int port_from_client_socket(Lavagna *l, int client_fd){
    for(int i=0; i<l->n_user; ++i){
        if(l->utenti_connessi[i].socket_fd == client_fd)
            return l->utenti_connessi[i].port;
    }
    return -1;
}

/**
 * Verifica la coerenza del mittente: assicura che il file descriptor del socket (client_fd)
   appartenga all'utente associato alla porta dichiarata nel pacchetto
 * Ritorna 1 se valido, 0 altrimenti.
 */
int isValidMittente(const Lavagna *l, int client_fd, Packet *msg){
    int port = ntohl(msg->sender_port);
    for(int i=0; i<l->n_user; ++i){
        if(l->utenti_connessi[i].port == port)
            return client_fd == l->utenti_connessi[i].socket_fd;
    }
    return 0;
}