#include <string.h>
#include "../include/card.h"

// Funzione che crea la carta, non esegue controlli di conformità/validità dei valori
void crea_carta(Card* c, int id, char *txt, int user_port, time_t last_modified, struct Card* next){
    c->ID = id;
    if(txt != NULL || strlen(txt) > 0){
        strncpy(c->text, txt, sizeof(c->text) - 1);
        c->text[sizeof(c->text) - 1] = '\0';
    } else
        *c->text = '\0';
    c->user_port = user_port;
    c->last_modified = last_modified;
    c->next = next;
}

/**
 * Funzione che copia i valori di una carta in un'altra, non esegue controlli di conformità/validità dei valori
 */
void copia_carta(Card* new, Card* old){
    new->ID = old->ID;
    strncpy(new->text, old->text, sizeof(new->text) - 1);
    new->user_port = old->user_port;
    new->last_modified = old->last_modified;
    new->next = old->next;
}