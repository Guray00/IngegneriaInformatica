#include <string.h>
#include <stdio.h>
#include <sys/socket.h>
#include <errno.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include "../include/packet.h"

// Invia un messaggio al receiver e notifica eventuali errori di invio
int send_msg(int receiver_fd, int port, Packet msg, int sender_name){
    char sender[15];
    if(sender_name)
        snprintf(sender, sizeof(sender), "UTENTE: %d", port);
    else
        snprintf(sender, sizeof(sender), "LAVAGNA");

    ssize_t bytes = send(receiver_fd, &msg, sizeof(msg), 0);

    if(bytes < 0){
        fprintf(stderr, "[%s] Errore nell'invio del messaggio: %s\n", sender, strerror(errno));
        return -1;
    } else if(bytes < sizeof(msg)){
        printf("[%s] Attenzione: inviati solo %zd byte su %zu\n", sender, bytes, sizeof(Packet));
        return -1;
    }
    return 1;
}

/**
 * Funzione utilizzata dagli utenti per inviare messaggi tra di loro.
 * Crea un socket, si connette al peer e invia il messaggio.
 */
int send_msg_to_peer(int peer_port, Packet *msg){
    int peer_fd = socket(AF_INET, SOCK_STREAM, 0);
    if(peer_fd < 0){
        perror("[UTENTE] Errore nella creazione del socket per il peer");
        return -1;
    }

    struct sockaddr_in peer_addr;
    memset(&peer_addr, 0, sizeof(peer_addr));
    peer_addr.sin_family = AF_INET;
    peer_addr.sin_port = htons(peer_port);
    if(inet_pton(AF_INET, SERVER_ADDR, &peer_addr.sin_addr) <= 0){
        fprintf(stderr,"[UTENTE] Errore nella conversione dell'indirizzo IP");
        close(peer_fd);
        return -1;
    }

    if(connect(peer_fd, (struct sockaddr*)&peer_addr, sizeof(peer_addr)) < 0){
        perror("[UTENTE] Errore nella connessione al peer");
        close(peer_fd);
        return -1;
    }

    if(send(peer_fd, msg, sizeof(Packet), 0) < 0){
        perror("[UTENTE] Errore nell'invio del messaggio al peer");
        close(peer_fd);
        return -1;
    }

    close(peer_fd);
    return 1;
}

/**
 * Funzione utilizzata dagli utenti per ricevere messaggi dai peer.
 * Accetta una connessione in ingresso e riceve il messaggio.
 */
int receive_da_peer(int peer_listener_fd, Packet *msg_out){
    struct sockaddr_in peer_addr;
    socklen_t addrlen = sizeof(peer_addr);

    fd_set read_fds;
    FD_ZERO(&read_fds);
    FD_SET(peer_listener_fd, &read_fds);

    struct timeval timeout;
    timeout.tv_sec = 2;
    timeout.tv_usec = 0;

    int ret = select(peer_listener_fd + 1, &read_fds, NULL, NULL, &timeout);
    if(ret <= 0){
        if(ret == 0)
            fprintf(stderr, "[UTENTE] TIMEOUT: peer non connesso entro %lds\n", timeout.tv_sec);
        else
            perror("[UTENTE] Errore select su peer_listener_fd");
        return -1;
    }

    int peer_fd = accept(peer_listener_fd, (struct sockaddr*)&peer_addr, &addrlen);
    if(peer_fd < 0){
        perror("[UTENTE] Errore nella accept del peer");
        return -1;
    }
    memset(msg_out, 0, sizeof(Packet));
    ssize_t bytes = recv(peer_fd, msg_out, sizeof(Packet), 0);
    close(peer_fd);

    return (bytes > 0) ? 1 : -1;
}

