#include "rete.h"
#include <stdlib.h>
#include <ctype.h>

#define DIM_RIGA     256
#define TIMEOUT_SEC  5

static int leggi_riga(char *buf, int dim)
{
    size_t l;

    if (fgets(buf, dim, stdin) == NULL)
        return -1;
    l = strcspn(buf, "\r\n");
    if (buf[l] == '\0') {
        int c, troppo = 0;
        while ((c = getchar()) != '\n' && c != EOF)
            troppo = 1;
        return troppo ? 1 : 0;
    }
    buf[l] = '\0';
    return 0;
}

static int alfanumerica(const char *s)
{
    for (; *s != '\0'; s++) {
        if (!isalnum((unsigned char)*s))
            return 0;
    }
    return 1;
}

static int ricevi_dal_server(SOCKET s, const struct sockaddr_in *srv, char *buf, int dim)
{
    for (;;) {
        struct sockaddr_in da;
        int lung = sizeof(da);
        int n = (int)recvfrom(s, buf, dim - 1, 0, (struct sockaddr *)&da, &lung);

        if (n < 0)
            return -1;
        if (da.sin_addr.s_addr == srv->sin_addr.s_addr && da.sin_port == srv->sin_port) {
            buf[n] = '\0';
            return n;
        }
    }
}

static void stampa_vocali_maiuscole(const char *s)
{
    printf("Vocali maiuscole: ");
    for (; *s != '\0'; s++) {
        if (strchr("AEIOU", *s) != NULL)
            putchar(*s);
    }
    printf("\n");
}

int main(void)
{
    SOCKET s;
    struct sockaddr_in sad;
    struct hostent *h;
    char nome[DIM_RIGA];
    char riga[DIM_RIGA];
    char buf[DIM_BUF];
    char *fine;
    long porta;
    int esito = EXIT_SUCCESS;

    setvbuf(stdout, NULL, _IONBF, 0);

    printf("Nome dell'host del server: ");
    if (leggi_riga(nome, sizeof(nome)) != 0 || nome[0] == '\0') {
        fprintf(stderr, "Nome host non valido\n");
        return EXIT_FAILURE;
    }

    printf("Porta del server: ");
    if (leggi_riga(riga, sizeof(riga)) != 0) {
        fprintf(stderr, "Porta non valida\n");
        return EXIT_FAILURE;
    }
    porta = strtol(riga, &fine, 10);
    if (fine == riga || *fine != '\0' || porta < 1 || porta > 65535) {
        fprintf(stderr, "Porta non valida\n");
        return EXIT_FAILURE;
    }

    if (avvia_rete() != 0) {
        fprintf(stderr, "Inizializzazione della rete fallita\n");
        return EXIT_FAILURE;
    }

    h = gethostbyname(nome);
    if (h == NULL || h->h_addrtype != AF_INET || h->h_addr_list[0] == NULL) {
        fprintf(stderr, "Impossibile risolvere il nome host: %s\n", nome);
        chiudi_rete();
        return EXIT_FAILURE;
    }

    memset(&sad, 0, sizeof(sad));
    sad.sin_family = AF_INET;
    memcpy(&sad.sin_addr, h->h_addr_list[0], sizeof(sad.sin_addr));
    sad.sin_port = htons((uint16_t)porta);
    printf("Server %s risolto in %s\n", nome, inet_ntoa(sad.sin_addr));

    s = socket(PF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (s == INVALID_SOCKET) {
        errore("creazione del socket fallita");
        chiudi_rete();
        return EXIT_FAILURE;
    }
    imposta_timeout(s, TIMEOUT_SEC);

    if (sendto(s, MSG_INIZIALE, (int)strlen(MSG_INIZIALE), 0,
               (struct sockaddr *)&sad, sizeof(sad)) == SOCKET_ERROR) {
        errore("invio del messaggio iniziale fallito");
        closesocket(s);
        chiudi_rete();
        return EXIT_FAILURE;
    }

    if (ricevi_dal_server(s, &sad, buf, sizeof(buf)) < 0) {
        fprintf(stderr, "Nessuna risposta dal server (timeout)\n");
        closesocket(s);
        chiudi_rete();
        return EXIT_FAILURE;
    }
    printf("Ricevuto dal server: %s\n", buf);

    for (;;) {
        int r, n;

        printf("Inserisci una stringa alfanumerica (invio per terminare): ");
        r = leggi_riga(riga, sizeof(riga));
        if (r < 0 || (r == 0 && riga[0] == '\0'))
            break;
        if (r > 0 || !alfanumerica(riga)) {
            printf("Input non valido: servono solo lettere e cifre (massimo %d caratteri)\n",
                   DIM_RIGA - 1);
            continue;
        }

        if (sendto(s, riga, (int)strlen(riga), 0,
                   (struct sockaddr *)&sad, sizeof(sad)) == SOCKET_ERROR) {
            errore("invio fallito");
            esito = EXIT_FAILURE;
            break;
        }

        n = ricevi_dal_server(s, &sad, buf, sizeof(buf));
        if (n < 0) {
            printf("Nessuna risposta dal server (timeout)\n");
            continue;
        }
        printf("Stringa ricevuta: %s\n", buf);
        stampa_vocali_maiuscole(buf);
    }

    closesocket(s);
    chiudi_rete();
    return esito;
}
