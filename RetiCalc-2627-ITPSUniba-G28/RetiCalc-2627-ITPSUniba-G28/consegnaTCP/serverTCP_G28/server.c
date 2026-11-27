/*
 * Server TCP iterativo.
 * Uso: server [porta]     (porta predefinita: 27015)
 */
#include "rete.h"
#include <stdlib.h>
#include <inttypes.h>

#define PORTA_DEFAULT 27015
#define CODA          5

/* Gestisce il protocollo con un singolo client (passi 5-10). */
static void gestisci_client(SOCKET s)
{
    /* passo 5 */
    if (invia_stringa(s, MSG_CONN) != 0) {
        errore("invio del messaggio di benvenuto fallito");
        return;
    }

    for (;;) {
        uint32_t rete[3];
        int32_t n1, n2, n3;
        int64_t res;
        char risposta[DIM_MSG];

        /* passo 8: i tre interi arrivano in network byte order */
        if (ricevi_tutto(s, rete, (int)sizeof(rete)) != 0)
            break;

        n1 = (int32_t)ntohl(rete[0]);
        n2 = (int32_t)ntohl(rete[1]);
        n3 = (int32_t)ntohl(rete[2]);

        /* calcolo a 64 bit per evitare l'overflow */
        res = (int64_t)n1 + n2 - n3;

        printf("la somma di %" PRId32 "+%" PRId32 "-%" PRId32 "=%" PRId64 "\n",
               n1, n2, n3, res);

        /* passo 9 */
        if (res == 100)
            strcpy(risposta, MSG_QUIT);
        else
            snprintf(risposta, sizeof(risposta), "%" PRId64, res);

        if (invia_stringa(s, risposta) != 0)
            break;

        if (res == 100) {
            /* attende che sia il client a chiudere la connessione (passo 10) */
            char c;
            while (recv(s, &c, 1, 0) > 0)
                ;
            break;
        }
    }
}

int main(int argc, char *argv[])
{
    SOCKET ascolto;
    struct sockaddr_in sad;
    long porta = PORTA_DEFAULT;

    setvbuf(stdout, NULL, _IONBF, 0); /* necessario nella console di Eclipse */

    if (argc > 1) {
        char *fine;
        porta = strtol(argv[1], &fine, 10);
        if (*fine != '\0' || porta < 1 || porta > 65535) {
            fprintf(stderr, "Porta non valida: %s\n", argv[1]);
            return EXIT_FAILURE;
        }
    }

    if (avvia_rete() != 0) {
        fprintf(stderr, "Inizializzazione della rete fallita\n");
        return EXIT_FAILURE;
    }

    ascolto = socket(PF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (ascolto == INVALID_SOCKET) {
        errore("creazione del socket fallita");
        chiudi_rete();
        return EXIT_FAILURE;
    }

#if !defined(_WIN32)
    {
        /* permette di riavviare subito il server sulla stessa porta */
        int si = 1;
        setsockopt(ascolto, SOL_SOCKET, SO_REUSEADDR, &si, sizeof(si));
    }
#endif

    memset(&sad, 0, sizeof(sad));
    sad.sin_family = AF_INET;
    sad.sin_addr.s_addr = htonl(INADDR_ANY);
    sad.sin_port = htons((uint16_t)porta);

    if (bind(ascolto, (struct sockaddr *)&sad, sizeof(sad)) == SOCKET_ERROR) {
        errore("bind fallita");
        closesocket(ascolto);
        chiudi_rete();
        return EXIT_FAILURE;
    }

    if (listen(ascolto, CODA) == SOCKET_ERROR) {
        errore("listen fallita");
        closesocket(ascolto);
        chiudi_rete();
        return EXIT_FAILURE;
    }

    printf("Server in ascolto sulla porta %ld\n", porta);

    /* passi 1 e 11: il server resta sempre in ascolto */
    for (;;) {
        struct sockaddr_in cad;
        socklen_t lung = sizeof(cad);
        SOCKET client = accept(ascolto, (struct sockaddr *)&cad, &lung);

        if (client == INVALID_SOCKET) {
            errore("accept fallita");
            continue;
        }

        /* passo 4 */
        printf("connesso con il client il cui nome IP: %s\n",
               inet_ntoa(cad.sin_addr));

        gestisci_client(client);

        closesocket(client);
        printf("Connessione terminata. Server di nuovo in ascolto.\n");
    }
}
