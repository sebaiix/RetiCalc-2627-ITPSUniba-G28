#ifndef RETE_H
#define RETE_H

#include <winsock2.h>
#include <stdio.h>
#include <stdint.h>
#include <string.h>

#define DIM_BUF      512
#define MSG_INIZIALE "ciao server!"
#define MSG_OK       "OK"

static inline int avvia_rete(void)
{
    WSADATA wsa;
    return WSAStartup(MAKEWORD(2, 2), &wsa);
}

static inline void chiudi_rete(void)
{
    WSACleanup();
}

static inline void errore(const char *msg)
{
    fprintf(stderr, "Errore: %s (codice %d)\n", msg, WSAGetLastError());
}

static inline int imposta_timeout(SOCKET s, int secondi)
{
    DWORD ms = (DWORD)secondi * 1000;
    return setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, (const char *)&ms, sizeof(ms));
}

#endif
