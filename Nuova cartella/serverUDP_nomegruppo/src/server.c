#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include "net.h"

#define PORTA 48000

int main(void) {
    setvbuf(stdout, NULL, _IONBF, 0);   /* stampa subito (serve in Eclipse) */
#ifdef _WIN32
    WSADATA wsa;
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        printf("Errore WSAStartup\n");
        return 1;
    }
#endif

    /* 1. creo il socket UDP */
    int s = socket(AF_INET, SOCK_DGRAM, 0);
    if (s < 0) {
        printf("Errore socket\n");
        return 1;
    }

    /* 2. lo collego alla porta */
    struct sockaddr_in server;
    memset(&server, 0, sizeof(server));
    server.sin_family = AF_INET;
    server.sin_addr.s_addr = htonl(INADDR_ANY);
    server.sin_port = htons(PORTA);
    if (bind(s, (struct sockaddr *) &server, sizeof(server)) < 0) {
        printf("Errore bind\n");
        closesocket(s);
        return 1;
    }
    printf("Server in ascolto sulla porta %d\n", PORTA);

    /* 3. aspetto messaggi, per sempre */
    while (1) {
        char buf[DIM];
        struct sockaddr_in client;
        socklen_t len = sizeof(client);

        int n = recvfrom(s, buf, DIM - 1, 0, (struct sockaddr *) &client, &len);
        if (n < 0) continue;
        buf[n] = '\0';

        if (buf[0] == '#') {
            /* messaggio iniziale: stampo il nome del client e rispondo OK */
            char nome[NI_MAXHOST];
            if (getnameinfo((struct sockaddr *) &client, len, nome, sizeof(nome),
                            NULL, 0, 0) != 0) {
                strcpy(nome, "sconosciuto");
            }
            printf("%s ricevuto dal client con nomehost: %s\n", buf, nome);
            sendto(s, "OK", 2, 0, (struct sockaddr *) &client, len);
        } else {
            /* stringa normale: vocali in maiuscolo e rimando indietro */
            for (int i = 0; i < n; i++) {
                if (buf[i] != '\0' && strchr("aeiou", buf[i]) != NULL) {
                    buf[i] = toupper((unsigned char) buf[i]);
                }
            }
            sendto(s, buf, n, 0, (struct sockaddr *) &client, len);
        }
    }
}
