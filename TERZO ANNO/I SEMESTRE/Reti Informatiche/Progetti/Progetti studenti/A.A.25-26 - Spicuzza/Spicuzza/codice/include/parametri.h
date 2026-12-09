#ifndef PARAMETRI_H 
#define PARAMETRI_H

#define INITIAL_CARDS_PATH "./data/initial_cards.txt"
#define MAX_LEN 128
#define MAX_UTENTI 10
#define MAX_CARD 25
#define INITIAL_CARD 10
#define SERVER_PORT 5678
#define MAX_USER_PORT (SERVER_PORT+MAX_UTENTI)
#define SERVER_ADDR "127.0.0.1"
#define TIMEOUT_ASTA 5
#define WORK_TIME 5
#define INACTIVITY_TIME 90
#define MAX_PONG_WAIT 30
typedef enum{ TO_DO, DOING, DONE } Role;

#endif