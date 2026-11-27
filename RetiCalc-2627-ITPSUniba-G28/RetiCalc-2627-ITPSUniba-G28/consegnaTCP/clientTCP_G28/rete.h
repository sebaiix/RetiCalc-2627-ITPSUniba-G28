/*
 * rete.h - Codice comune per la portabilita' e per l'I/O sui socket TCP.
 * Il file e' identico nei due progetti, cosi' ciascuno e' autonomo.
 */
#ifndef RETE_H
#define RETE_H

#if defined(_WIN32)
  #include <winsock2.h>
  typedef int socklen_t;
#else
  #include <unistd.h>
  #include <sys/types.h>
  #include <sys/socket.h>
  #include <netinet/in.h>
  #include <arpa/inet.h>
  #include <signal.h>
  typedef int SOCKET;
  #define INVALID_SOCKET (-1)
  #define SOCKET_ERROR   (-1)
  #define closesocket    close
#endif

#include <stdio.h>
#include <stdint.h>
#include <string.h>

#define DIM_MSG    64                       /* dimensione massima di una stringa */
#define MSG_CONN   "connessione avvenuta"
#define MSG_QUIT   "QUIT"

/* Inizializza la libreria dei socket. Ritorna 0 se va a buon fine. */
static inline int avvia_rete(void)
{
#if defined(_WIN32)
    WSADATA wsa;
    return WSAStartup(MAKEWORD(2, 2), &wsa);
#else
    /* evita la terminazione del processo se si scrive su una connessione chiusa */
    signal(SIGPIPE, SIG_IGN);
    return 0;
#endif
}

static inline void chiudi_rete(void)
{
#if defined(_WIN32)
    WSACleanup();
#endif
}

static inline void errore(const char *msg)
{
#if defined(_WIN32)
    fprintf(stderr, "Errore: %s (codice %d)\n", msg, WSAGetLastError());
#else
    perror(msg);
#endif
}

/* send() puo' spedire meno byte di quelli richiesti: si ripete fino alla fine.
 * Ritorna 0 se tutti i byte sono stati inviati, -1 in caso di errore. */
static inline int invia_tutto(SOCKET s, const void *buf, int len)
{
    const char *p = (const char *)buf;
    while (len > 0) {
        int n = (int)send(s, p, len, 0);
        if (n <= 0)
            return -1;
        p += n;
        len -= n;
    }
    return 0;
}

/* Riceve esattamente len byte.
 * Ritorna 0 se riesce, -1 in caso di errore o connessione chiusa. */
static inline int ricevi_tutto(SOCKET s, void *buf, int len)
{
    char *p = (char *)buf;
    while (len > 0) {
        int n = (int)recv(s, p, len, 0);
        if (n <= 0)
            return -1;
        p += n;
        len -= n;
    }
    return 0;
}

/* Invia una stringa compreso il terminatore '\0', che separa i messaggi. */
static inline int invia_stringa(SOCKET s, const char *str)
{
    return invia_tutto(s, str, (int)strlen(str) + 1);
}

/* Riceve un carattere alla volta fino al terminatore '\0'. */
static inline int ricevi_stringa(SOCKET s, char *buf, int dim)
{
    int i;
    for (i = 0; i < dim; i++) {
        if (ricevi_tutto(s, &buf[i], 1) != 0)
            return -1;
        if (buf[i] == '\0')
            return 0;
    }
    return -1; /* messaggio troppo lungo */
}

#endif /* RETE_H */
