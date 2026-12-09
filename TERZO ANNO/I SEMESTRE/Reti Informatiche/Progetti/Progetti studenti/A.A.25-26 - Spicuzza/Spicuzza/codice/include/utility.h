#ifndef UTILITY_H
#define UTILITY_H

#ifndef CARD_H
#include "card.h"
#endif

Card* carica_carte_da_file(const char *filename); // Carica INITIAL_CARD card dal file di testo e restituisce la testa della lista concatenata. Se INITIAL_CARD > MAX_CARD, carica solo MAX_CARD card. In caso di errore restituisce NULL. Non fa controlli di disallineamento del buffer o di validità dei valori. Nel file di testo, ogni riga rappresenta una descrizione della carta. /!\ NON CONTROLLA SE IL FILE CONTIENE PIÙ DI INITIAL_CARD CARTE. SE IL FILE CONTIENE PIÙ DI INITIAL_CARD CARTE, VERRANNO CARICATE SOLO LE PRIME INITIAL_CARD.
void del_newline(char *str); // Rimuove \n e \r da una riga letta con fgets

#endif