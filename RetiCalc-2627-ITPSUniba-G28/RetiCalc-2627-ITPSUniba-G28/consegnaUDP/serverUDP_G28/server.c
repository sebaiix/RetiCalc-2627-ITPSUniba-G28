#include "rete.h"
#include <stdlib.h>

#define PORTA_DEFAULT 27015

static void vocali_maiuscole(char *s, int n)
{
    int i;
    for (i = 0; i < n; i++) {
        switch (s[i]) {
        case 'a': case 'e': case 'i': case 'o': case 'u':
            s[i] = (char)(s[i] - 'a' + 'A');
            break;
        default:
            break;
        }
    }
}

static void nome_host(const struct in_addr *ia, char *out, int dim)
{
    struct hostent *h = gethostbyaddr((const char *)ia, (int)sizeof(*ia), AF_INET);
    const char *nome = (h != NULL && h->h_name != NULL) ? h->h_name : inet_ntoa(*ia);
    snprintf(out, (size_t)dim, "%s", nome);
}

int main(int argc, char *argv[])
{
    SOCKET s;
    struct sockaddr_in sad;
    long porta = PORTA_DEFAULT;

    setvbuf(stdout, NULL, _IONBF, 0);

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

    s = socket(PF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (s == INVALID_SOCKET) {
        errore("creazione del socket fallita");
        chiudi_rete();
        return EXIT_FAILURE;
    }

    memset(&sad, 0, sizeof(sad));
    sad.sin_family = AF_INET;
    sad.sin_addr.s_addr = htonl(INADDR_ANY);
    sad.sin_port = htons((uint16_t)porta);

    if (bind(s, (struct sockaddr *)&sad, sizeof(sad)) == SOCKET_ERROR) {
        errore("bind fallita");
        closesocket(s);
        chiudi_rete();
        return EXIT_FAILURE;
    }

    printf("Server in ascolto sulla porta %ld\n", porta);

    for (;;) {
        struct sockaddr_in cad;
        int lung = sizeof(cad);
        char buf[DIM_BUF];
        int n = (int)recvfrom(s, buf, DIM_BUF - 1, 0, (struct sockaddr *)&cad, &lung);

        if (n <= 0)
            continue;
        buf[n] = '\0';

        if (strcmp(buf, MSG_INIZIALE) == 0) {
            char nome[256];
            nome_host(&cad.sin_addr, nome, (int)sizeof(nome));
            printf("MSG ricevuto dal client con nomehost: %s (IP %s) - messaggio: %s\n",
                   nome, inet_ntoa(cad.sin_addr), buf);
            if (sendto(s, MSG_OK, (int)strlen(MSG_OK), 0,
                       (struct sockaddr *)&cad, lung) == SOCKET_ERROR)
                errore("invio di OK fallito");
        } else {
            char originale[DIM_BUF];
            strcpy(originale, buf);
            vocali_maiuscole(buf, n);
            printf("stringa ricevuta: %s -> inviata: %s\n", originale, buf);
            if (sendto(s, buf, n, 0, (struct sockaddr *)&cad, lung) == SOCKET_ERROR)
                errore("invio della stringa fallito");
        }
    }
}
