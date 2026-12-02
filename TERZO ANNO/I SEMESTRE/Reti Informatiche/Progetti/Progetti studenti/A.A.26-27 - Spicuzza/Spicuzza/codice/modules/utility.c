#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../include/utility.h"

/**
 *  Carica INITIAL_CARD card dal file di testo e restituisce la testa della lista concatenata.
 *  Se INITIAL_CARD > MAX_CARD, carica solo MAX_CARD card.
 *  In caso di errore restituisce NULL.
 *  Non fa controlli di disallineamento del buffer o di validità dei valori.
 *  Nel file di testo, ogni riga rappresenta una descrizione della carta.
 * /!\ NON CONTROLLA SE IL FILE CONTIENE PIÙ DI INITIAL_CARD CARTE. SE IL FILE CONTIENE PIÙ DI INITIAL_CARD CARTE, VERRANNO CARICATE SOLO LE PRIME INITIAL_CARD.
 */
Card* carica_carte_da_file(const char *filename){
    FILE *fp = fopen(filename, "r");
    if (fp == NULL) {
        fprintf(stderr, "[ERRORE] Impossibile aprire il file %s\n", filename);
        return NULL;
    }

    Card *head = NULL;
    Card *tail = NULL;
    char buffer[256];

    int max_cards_to_load = INITIAL_CARD < MAX_CARD ? INITIAL_CARD : MAX_CARD;
    int id_card = 0;
    while (fgets(buffer, sizeof(buffer), fp) != NULL && id_card < max_cards_to_load) {
        del_newline(buffer);
        if (strlen(buffer) == 0) continue;

        int id = id_card++;

        char text[MAX_LEN];
        strncpy(text, buffer, MAX_LEN - 1);
        text[MAX_LEN - 1] = '\0';

        int u_port = -1;

        Card *new_card =(Card *)malloc(sizeof(Card));
        if(new_card == NULL){
            perror("[ERRORE] malloc Card fallita");
            break;
        }
        crea_carta(new_card, id, text, u_port, time(NULL), NULL);

        // Aggiorno propiamente 
        if (head == NULL) {
            head = new_card;
            tail = new_card;
        } else {
            tail->next = (struct Card*) new_card;
            tail = new_card;
        }
    }
    fclose(fp);

    return head;
}

// Rimuove \n e \r da una riga letta con fgets
void del_newline(char *str){
    size_t len = strlen(str);
    while (len > 0 && (str[len - 1] == '\n' || str[len - 1] == '\r')) {
        str[len - 1] = '\0';
        len--;
    }
}
