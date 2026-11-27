/*
 * Client TCP.
 */
#include "rete.h"
#include <stdlib.h>
#include <errno.h>
#include <ctype.h>

#define DIM_RIGA 128

/* Legge una riga da tastiera. Ritorna -1 se l'input e' terminato. */
static int leggi_riga(char *buf, int dim)
{
    if (fgets(buf, dim, stdin) == NULL)
        return -1;
    if (strchr(buf, '\n') == NULL) {
        int c, scartati = 0;
        while ((c = getchar()) != '\n' && c != EOF)
            scartati = 1;
        if (scartati)
            buf[0] = '\0'; /* riga troppo lunga: non valida */
    }
    buf[strcspn(buf, "\r\n")] = '\0';
    return 0;
}

/* Estrae esattamente tre interi a 32 bit dalla riga. Ritorna 0 se valida. */
static int analizza_interi(const char *riga, int32_t v[3])
{
    const char *p = riga;
    int i;

    for (i = 0; i < 3; i++) {
        char *fine;
        long long x;

        errno = 0;
        x = strtoll(p, &fine, 10);
        if (fine == p || errno == ERANGE || x < INT32_MIN || x > INT32_MAX)
            return -1;
        if (*fine != '\0' && !isspace((unsigned char)*fine))
            return -1;
        v[i] = (int32_t)x;
        p = fine;
    }
    while (isspace((unsigned char)*p))
        p++;
    return (*p == '\0') ? 0 : -1;
}

/* Passi 6-10. Ritorna EXIT_SUCCESS se la sessione termina regolarmente. */
static int sessione(SOCKET s)
{
    char msg[DIM_MSG];
    char riga[DIM_RIGA];

    /* passo 6 */
    if (ricevi_stringa(s, msg, sizeof(msg)) != 0) {
        fprintf(stderr, "Connessione interrotta dal server\n");
        return EXIT_FAILURE;
    }
    printf("%s\n", msg);

    for (;;) {
        int32_t v[3];
        uint32_t rete[3];
        int i;

        /* passo 7 */
        printf("Inserisci tre interi n1 n2 n3: ");
        if (leggi_riga(riga, sizeof(riga)) != 0) {
            printf("\nInput terminato\n");
            return EXIT_SUCCESS;
        }
        if (analizza_interi(riga, v) != 0) {
            printf("Input non valido: servono tre interi separati da spazi\n");
            continue;
        }

        for (i = 0; i < 3; i++)
            rete[i] = htonl((uint32_t)v[i]);

        if (invia_tutto(s, rete, (int)sizeof(rete)) != 0) {
            errore("invio fallito");
            return EXIT_FAILURE;
        }

        /* passo 10 */
        if (ricevi_stringa(s, msg, sizeof(msg)) != 0) {
            fprintf(stderr, "Connessione interrotta dal server\n");
            return EXIT_FAILURE;
        }
        printf("Ricevuto dal server: %s\n", msg);

        if (strcmp(msg, MSG_QUIT) == 0)
            return EXIT_SUCCESS;

        printf("Risultato: %s\n", msg);
    }
}

int main(void)
{
    SOCKET s;
    struct sockaddr_in sad;
    char ip[DIM_RIGA];
    char riga[DIM_RIGA];
    char *fine;
    unsigned long indirizzo;
    long porta;
    int esito;

    setvbuf(stdout, NULL, _IONBF, 0); /* necessario nella console di Eclipse */

    /* passo 2 */
    printf("IP del server: ");
    if (leggi_riga(ip, sizeof(ip)) != 0)
        return EXIT_FAILURE;
    indirizzo = inet_addr(ip);
    if (indirizzo == INADDR_NONE) {
        fprintf(stderr, "Indirizzo IP non valido\n");
        return EXIT_FAILURE;
    }

    printf("Porta del server: ");
    if (leggi_riga(riga, sizeof(riga)) != 0)
        return EXIT_FAILURE;
    porta = strtol(riga, &fine, 10);
    if (fine == riga || *fine != '\0' || porta < 1 || porta > 65535) {
        fprintf(stderr, "Porta non valida\n");
        return EXIT_FAILURE;
    }

    if (avvia_rete() != 0) {
        fprintf(stderr, "Inizializzazione della rete fallita\n");
        return EXIT_FAILURE;
    }

    s = socket(PF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (s == INVALID_SOCKET) {
        errore("creazione del socket fallita");
        chiudi_rete();
        return EXIT_FAILURE;
    }

    memset(&sad, 0, sizeof(sad));
    sad.sin_family = AF_INET;
    sad.sin_addr.s_addr = (uint32_t)indirizzo;
    sad.sin_port = htons((uint16_t)porta);

    /* passo 3 */
    if (connect(s, (struct sockaddr *)&sad, sizeof(sad)) == SOCKET_ERROR) {
        errore("connessione fallita");
        closesocket(s);
        chiudi_rete();
        return EXIT_FAILURE;
    }

    esito = sessione(s);

    /* passo 10: chiusura della connessione e terminazione */
    closesocket(s);
    chiudi_rete();
    return esito;
}
