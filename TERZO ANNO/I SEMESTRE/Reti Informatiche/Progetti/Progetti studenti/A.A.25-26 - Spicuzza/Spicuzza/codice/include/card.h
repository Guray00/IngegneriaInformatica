#ifndef CARD_H
#define CARD_H

#include <time.h>
#include "parametri.h"

typedef struct{
    int ID;                 // ID della carta
    char text[MAX_LEN];     // Testo della carta
    int user_port;          // Porta dell'utente DOING/DONE
    time_t last_modified;   // Timestamp dell'ultima modifica [Viene modificato anche quando l'utente risponde a un messaggio di PING]

    struct Card *next;      // Puntatore a un'altra carta, usato per gestire liste di carte
} Card;

void crea_carta(Card* c, int id, char *txt, int user_port, time_t last_modified, struct Card* next); // Funzione che crea la carta, non esegue controlli di conformità/validità dei valori
void copia_carta(Card* new, Card* old); // Funzione che copia i valori di una carta in un'altra, non esegue controlli di conformità/validità dei valori

#endif
