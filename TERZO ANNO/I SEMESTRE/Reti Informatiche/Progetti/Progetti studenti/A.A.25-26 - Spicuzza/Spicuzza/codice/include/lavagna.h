#ifndef LAVAGNA_H
#define LAVAGNA_H

#include "colonna.h"
#include "user.h"
#include "packet.h"

typedef struct{
    int ID;                             // ID della lavagna
    Colonna colonna[3];                 // Colonne della Lavagna

    User utenti_connessi[MAX_UTENTI];   // Vettore formato dagli utenti connessi
    int n_card;                         // numero di carte attualmente presenti nella lavagna
    int n_user;                         // numero di utenti attualmente connessi alla lavagna
    time_t inizio_asta;                 // Timestamp dell'inizio del protocollo choose_user (avviato dopo che si è mandato la carta a tutti gli utenti)
} Lavagna;

int inizializza_lavagna(Lavagna* l); //inizializza la lavanga con ID=SERVER_PORTe INITIAL_CARD card iniziali in TO_DO. Se INITIAL_CARD > MAX_CARD, inizializza solo MAX_CARD card. La funzione si appoggia a un file di testo, se in tale file sono presenti meno di INITIAL_CARD carte n_cards nella lavagna sarà comunque settato a INITIAL_CARD, anche se il file contiene meno carte.
void show_lavagna(const Lavagna *l); // Mostra lo stato attuale della lavagna
int isValidID(const Lavagna *l, int port); // Controlla la validità della porta dell'utente al momento della registrazione
int isValidMittente(const Lavagna *l, int client_fd, Packet *msg); // Verifica la coerenza del mittente: assicura che il file descriptor del socket (client_fd) appartenga all'utente associato alla porta dichiarata nel pacchetto. Ritorna 1 se valido, 0 altrimenti.
int receive_hello(Lavagna *l, int client_fd, Packet *msg); // Gestice la richiesta di registrazione di un utente. Salva la loro porta e tiene il conto degli utenti connessi.
int receive_create_card(Lavagna *l, Packet *msg); //Gestice la richiesta di creazione di una nuova carta
int receive_quit(Lavagna *l, Packet *msg, char *f); //Gestice la richiesta di disconnessione di un utente. Ritorna il socket dell'utente rimosso. flag='t' se è avvenuta una modificata alla lavagna, 'f' altrimenti.
Card* esegui_move_card(Lavagna *l, Role from, Role to, int card_id); // Funzione che sposta una carta da una colonna all'altra. Aggiorna il timestamp della carta.
void send_user_list(Lavagna *l, int client_fd, int client_port); // Manda all'utente connesso alla porta client_port la lista degli utenti connessi alla lavagna, escludendo l'utente stesso.
void send_ping(int client_fd, int client_port); // Invia un messaggio PING all'utente connesso alla porta client_port
int no_pong_received(Lavagna *l, int client_port); // Gestisce il caso in cui non viene ricevuto un PONG dall'utente della porta client_port. Ritorna il socket dell'utente rimosso.
int send_available_card(Lavagna* l); // Se c’è più di un utente registrato, invia a tutti gli utenti connessi la prima card della colonna “To Do”. è permessa solo l'elaborazione di una task alla volta.
void send_card(Lavagna* l, Card card, int client_fd, int client_port); // Invia all'utente la card. Questo comando, oltre alla card, include: nel campo cost il numero di utenti connessi, nel campo data saranno presenti le porte degli utenti connessi (escluso client_port).
int rimuovi_utente(Lavagna *l, int client_port); // Rimuove un utente dalla lista degli utenti connessi alla lavagna. Ritorna il socket dell'utente rimosso
int sposta_carta_utente_disconnesso(Lavagna *l, int client_port); // Funzione che sposta la carta dalla colonna doing alla colonna to_do dell'utente disconnesso, se presente
int receive_ack_card(Lavagna *l, Packet *msg); // Gestisce la ricezione di un messaggio ACK_CARD dalla lavagna: L'utente ha confermato di aver ricevuto l'assegnazione dell'attività, la lavagna può dunque spostare la card nella colonna “Doing”.
int receive_card_done(Lavagna *l, Packet *msg); // Gestisce la ricezione di un messaggio CARD_DONE dalla lavagna: L'utente ha completato l'attività, la lavagna può dunque spostare la card nella colonna “Done”.
int trova_indice_utente(Lavagna *l, int client_port); // Dato un client_port, trova il suo indice nel vettore utenti_connessi
int port_from_client_socket(Lavagna *l, int client_fd); // Dato un socket client_fd, trova la porta relativa al client

#endif