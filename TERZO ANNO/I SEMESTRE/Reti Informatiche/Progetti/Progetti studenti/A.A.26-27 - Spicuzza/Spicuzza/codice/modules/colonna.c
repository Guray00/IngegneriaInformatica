#include <string.h>
#include "../include/colonna.h"
#include "../include/utility.h"

// Funzione che crea una colonna
void crea_colonna(Colonna* colonna, Role name){
    switch(name){
        case TO_DO:
            colonna->name = "TO DO";
            break;
        case DOING:
            colonna->name = "DOING";
            break;
        case DONE:
            colonna->name = "DONE";
            break;
        default:
            colonna->name = "UNKNOWN";
    }
    colonna->card = NULL;
} 

//Funzione che inizializza la colonna To Do con le prime INITIAL_CARD carte
int inizializza_colonna_TODO(Colonna* colonna){
    if(strcmp(colonna->name,"TO DO"))
        return -1;
    colonna->card = carica_carte_da_file(INITIAL_CARDS_PATH);
    return colonna->card != NULL ? 1 : -1;
}

// Funzione che estrae una carta dalla colonna in base all'ID
Card* estrai_card(Colonna *colonna, int card_id) {
    if (colonna == NULL || colonna->card == NULL) {
        return NULL;
    }

    Card **curr = &colonna->card;
    while (*curr != NULL) {
        if ((*curr)->ID == card_id) {
            Card *trovata = *curr;
            *curr = (Card*)trovata->next;
            trovata->next = NULL;
            return trovata;
        }
        curr = (Card **)&((*curr)->next);
    }
    return NULL;
}

// Funzione che aggiunge una carta alla colonna
void inserisci_card(Colonna *colonna, Card *card) {
    if (colonna == NULL || card == NULL) {
        return;
    }
    card->next = (struct Card*)colonna->card;
    colonna->card = card;
}