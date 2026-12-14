# Consegna UDP - Reti di Calcolatori a.a. 2026-27

- **Gruppo:** G28

- **Componenti:** Stornelli Sebastiano, Seebun Nicky Viman, Tritta Salvatore

- **Sistema operativo in uso:** Windows 11

## Struttura

- `clientUDP_G28/src`: `client.c`, `rete.h`

- `serverUDP_G28/src`: `server.c`, `rete.h`

## Protocollo applicativo (UDP, IPv4)

| Direzione | Contenuto | Formato |
| - | - | - |
| client → server | messaggio iniziale `ciao server!` | testo ASCII, 12 byte, senza terminatore |
| server → client | `OK` | testo ASCII, 2 byte |
| client → server | stringa alfanumerica (1-255 caratteri) | testo ASCII, senza terminatore |
| server → client | la stessa stringa con le vocali minuscole rese maiuscole | testo ASCII, stessa lunghezza |


UDP non ha connessione: ogni messaggio è un datagramma indipendente e i confini tra i messaggi sono conservati, quindi non servono terminatori. Il server non mantiene uno stato per ciascun client: riconosce il messaggio iniziale perché è esattamente `ciao server!`, che contiene uno spazio e un punto esclamativo e quindi non può coincidere con una stringa alfanumerica valida.

## DNS

- Il client legge il **nome dell'host** del server (anche `localhost` o un IP in notazione puntata) e lo risolve con `gethostbyname`.

- Il server ricava il **nome dell'host del client** con `gethostbyaddr` (risoluzione inversa). Se il nome non è disponibile, mostra l'indirizzo IP.

- Sono supportati solo indirizzi IPv4.

## Comportamento

- Il client termina quando l'utente inserisce la stringa vuota (o termina l'input).

- Il client mostra la stringa ricevuta e, su una riga separata, le sole vocali maiuscole che contiene.

- Se il server non risponde entro 5 secondi, il client lo segnala. Dopo il messaggio iniziale termina, dopo una stringa passa alla successiva.

- Il server resta sempre in attesa di nuovi datagrammi, da qualunque client.

## Compilazione da terminale (Windows)

Il codice usa Winsock e funziona solo su Windows. Con MinGW-w64 (MSYS2):

```
gcc -std=gnu99 -Wall serverUDP_nomegruppo/src/server.c -o server.exe -lws2_32
gcc -std=gnu99 -Wall clientUDP_nomegruppo/src/client.c -o client.exe -lws2_32
```

## Visual Studio Code

Aprire la cartella `consegnaUDP` e premere `Ctrl+Shift+B` (task *Compila tutto*). Serve MinGW-w64 (MSYS2) nel PATH.

## Eclipse CDT

1. *File \> New \> C Project*, *Empty Project*, con lo stesso nome della cartella.

2. Copiare i file nella cartella `src` del progetto.

3. *Properties \> C/C++ Build \> Settings \> MinGW C Linker \> Libraries*, aggiungere `ws2_32`.

4. *Build Project*, avviare prima il server e poi il client.

Porta predefinita del server: 27015. Per cambiarla passarla come argomento (*Run Configurations \> Arguments*).

