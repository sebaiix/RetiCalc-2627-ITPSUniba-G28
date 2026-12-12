#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "net.h"

/* legge una riga da tastiera, senza l'invio finale */
static void leggi(char *buf, int dim) {
    if (fgets(buf, dim, stdin) == NULL) {
        buf[0] = '\0';
        return;
    }
    if (strchr(buf, '\n') == NULL) {        /* riga troppo lunga: butto il resto */
        int c;
        while ((c = getchar()) != '\n' && c != EOF);
    }
    buf[strcspn(buf, "\r\n")] = '\0';
}

static int alfanumerica(const char *t) {
    for (; *t; t++) {
        if (!isalnum((unsigned char) *t)) return 0;
    }
    return 1;
}

int main(void) {
    setvbuf(stdout, NULL, _IONBF, 0);
#ifdef _WIN32
    WSADATA wsa;
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        printf("Errore WSAStartup\n");
        return 1;
    }
#endif

    char host[256], porta[16], buf[DIM];

    printf("Nome host del server: ");
    leggi(host, sizeof(host));
    printf("Porta: ");
    leggi(porta, sizeof(porta));

    /* traduco il nome (DNS) in indirizzo */
    struct addrinfo hints, *server;
    memset(&hints, 0, sizeof(hints));
    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_DGRAM;
    if (getaddrinfo(host, porta, &hints, &server) != 0) {
        printf("Host o porta non validi\n");
        return 1;
    }

    int s = socket(AF_INET, SOCK_DGRAM, 0);
    if (s < 0) {
        printf("Errore socket\n");
        return 1;
    }

    /* saluto il server e aspetto OK */
    sendto(s, "#CIAO", 5, 0, server->ai_addr, server->ai_addrlen);
    int n = recvfrom(s, buf, DIM - 1, 0, NULL, NULL);
    if (n < 0) {
        printf("Il server non risponde\n");
        return 1;
    }
    buf[n] = '\0';
    printf("%s\n", buf);

    while (1) {
        printf("Stringa (invio a vuoto per uscire): ");
        leggi(buf, DIM);
        if (buf[0] == '\0') break;
        if (!alfanumerica(buf)) {
            printf("Solo lettere e numeri!\n");
            continue;
        }

        sendto(s, buf, strlen(buf), 0, server->ai_addr, server->ai_addrlen);
        n = recvfrom(s, buf, DIM - 1, 0, NULL, NULL);
        if (n < 0) {
            printf("Il server non risponde\n");
            break;
        }
        buf[n] = '\0';

        printf("Vocali maiuscole ricevute: ");
        for (int i = 0; i < n; i++) {
            if (buf[i] != '\0' && strchr("AEIOU", buf[i]) != NULL) {
                printf("%c ", buf[i]);
            }
        }
        printf("\n");
    }

    freeaddrinfo(server);
    closesocket(s);
#ifdef _WIN32
    WSACleanup();
#endif
    return 0;
}
