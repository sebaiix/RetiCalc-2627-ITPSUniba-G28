# Consegna TCP - Reti di Calcolatori a.a. 2026-27

- **Gruppo:** G28

- **Componenti: Stornelli Sebastiano, Seebun Nicky Viman, Tritta Salavatore**

- **Sistema operativo in uso:** Windows 11

## Struttura e Funzionamento del progetto

Il progetto è diviso in due cartelle principali, autonome tra loro:

- clientTCP\_G28/src: client.c, rete.h

- serverTCP\_G28/src: server.c, rete.h

l file header \`rete.h\` è identico in entrambi i progetti e contiene le funzioni comuni per inizializzare i socket e per gestire invio e ricezione sicura dei dati.

Il server si mette in ascolto su una porta TCP (di default la `27015`) e accetta un client alla volta. Appena ci si connette, il server manda “`connessione avvenuta”`.

A questo punto parte un ciclo: il client legge tre numeri interi (n1, n2, n3) da tastiera, li converte in network byte order (htonl) e li invia in un blocco da 12 byte. Il server li riceve, li riporta nel formato dell'host (ntohl) e calcola n1 + n2 – n3 usando variabili a 64 bit per evitare overflow.

Se il risultato è diverso da `100`, il server rimanda al client il numero calcolato come stringa terminata da `\0` e si resta in attesa di altri tre interi. Se invece il risultato è `100`, il server manda `"QUIT"`, aspetta che il client chiuda la connessione, chiude il suo socket lato client e torna in ascolto per accettare un eventuale nuovo client. Per gestire il fatto che TCP è uno stream di byte, `rete.h` ripete `send` e `recv` finché non passano tutti i byte necessari e usa `\0` per separare i messaggi testuali.

