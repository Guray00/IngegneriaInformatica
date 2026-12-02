#ifndef COLONNA_H
#define COLONNA_H

#include "card.h"

typedef struct{
    char *name;     // Nome della colonna [TO DO] | [DOING] | [DONE]
    Card* card;     // Puntatore alla testa della lista di carte
} Colonna;

void crea_colonna(Colonna* colonna, Role name); // Funzione che crea una colonna
int inizializza_colonna_TODO(Colonna* colonna); //Funzione che inizializza la colonna To Do con le prime INITIAL_CARD carte
Card* estrai_card(Colonna *colonna, int card_id); // Funzione che estrae una carta dalla colonna in base all'ID
void inserisci_card(Colonna *colonna, Card *card); // Funzione che aggiunge una carta alla colonna

#endif