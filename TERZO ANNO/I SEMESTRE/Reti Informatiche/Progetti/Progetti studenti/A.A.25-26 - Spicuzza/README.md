# **Progetto Reti Informatiche**
**Spicuzza Marco Pio \- 654788**\
**Anno Accademico 2026/2027**

> [!warning]
> **Nota bene**: questo progetto riporta nella documentazione l'anno accademico 2026-2027, ma questo è riferito all'A.A. di consegna, mentre il progetto segue le specifiche dell'A.A. 2025-2026.
> *(questo warning è stato inserito solo qui su GitHub)*

# Domande esame orale sul progetto
## Quando l’utente prova a connettersi con un numero di porta non valido, non c’è nessun messaggio di errore e si disconnette
```console
reti_so_ubuntu@reti-so-ubuntu:/media/sf_Spicuzza_654788/codice$ ./utente 6000
[UTENTE] Tentativo di connessione alla lavagna su 127.0.0.1:5678
[UTENTE] Connessione alla lavagna stabilita con successo!
[UTENTE: 6000] Messaggio HELLO inviato con successo

Comandi possibili:
    -> QUIT
    -> CREATE_CARD <testo: massimo 128 caratteri>
    -> SEND_USER_LIST
    -> SHOW_LAVAGNA (per mostrare sul terminale del server la lavagna, non ha effetti per l'utente)

[UTENTE: 6000] La lavagna si e' disconnessa. Chiusura client.
[UTENTE: 6000] Client terminato.
reti_so_ubuntu@reti-so-ubuntu:/media/sf_Spicuzza_654788/codice$ ./utente
[UTENTE] ATTENZIONE: richiesto ./utente <porta>
    5678 < <porta> <= 5688
    In caso di <porta> > 5688, la lavagna risulterà successivamente disconnessa
reti_so_ubuntu@reti-so-ubuntu:/media/sf_Spicuzza_654788/codice$ █
```
In caso di porta non valida, il processo client riesce inizialmente a stabilire la connessione TCP e ad inviare il pacchetto HELLO. Tuttavia, il server, riscontrando l'invalidità della porta, scarta la registrazione e chiude immediatamente il socket. Poiché non è previsto l'invio di un pacchetto esplicito di rifiuto, il client rileva semplicemente la chiusura del socket tramite ed interpreta l'evento come una disconnessione generica della lavagna, stampando a video "La lavagna si è disconnessa. Chiusura client".   
Se si tenta l’avvio del processo client senza aver specificato il numero di porta da riga di comando, l'applicazione interrompe l'esecuzione e mostra a video le indicazioni sull'uso corretto e sul range di porte ammesse prima di terminare.

## La funzione connessione\_lavagna restituisce un codice intero di stato ( 1 per successo, \-1 per errore). In che modo il processo chiamante recupera il file descriptor in caso di successo? 

```c
user.h:
int connessione_lavagna(int *server_fd);
```

```c
client.c:
if(connessione_lavagna(&server_fd) < 0)
    exit(EXIT_FAILURE);
```  
Il socket della lavagna viene restituito al main tramite passaggio per riferimento (passaggio di un puntatore).