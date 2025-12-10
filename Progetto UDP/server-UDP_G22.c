#define _CRT_SECURE_NO_WARNINGS
#if defined _WIN32
#include <winsock.h>
#pragma comment(lib, "ws2_32.lib")
#else
#define closesocket close
#include <sys/socket.h>
#include <arpa/inet.h>
#include <unistd.h>
#endif
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#define PROTOPORT 27015
#define BUFFERSIZE 512

void GestisciErrore(char* messaggioErrore) {
    printf("%s", messaggioErrore);
}

void PulisciWinSock() {
#if defined _WIN32
    WSACleanup();
#endif
}

int main(int argc, char* argv[]) {
    int porta;
    if (argc > 1) {
        porta = atoi(argv[1]);
    }
    else {
        porta = PROTOPORT;
    }

    if (porta < 0) {
        printf("numero di porta non valido %s\n", argv[1]);
        return 0;
    }

#if defined _WIN32
    WSADATA datiWsa;
    int risultato = WSAStartup(MAKEWORD(2, 2), &datiWsa);
    if (risultato != 0) {
        GestisciErrore("Error at WSAStartup()\n");
        return 0;
    }
#endif

    // Creazione socket UDP
    int socketServer = socket(PF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (socketServer < 0) {
        GestisciErrore("Creazione socket fallita\n");
        PulisciWinSock();
        return -1;
    }

    // Assegnamento dell'indirizzo alla socket
    struct sockaddr_in indirizzoServer;
    memset(&indirizzoServer, 0, sizeof(indirizzoServer));
    indirizzoServer.sin_family = AF_INET;
    indirizzoServer.sin_addr.s_addr = inet_addr("127.0.0.1");
    indirizzoServer.sin_port = htons(porta);

    if (bind(socketServer, (struct sockaddr*)&indirizzoServer, sizeof(indirizzoServer)) < 0) {
        GestisciErrore("bind() failed.\n");
        closesocket(socketServer);
        PulisciWinSock();
        return -1;
    }

    printf("Server UDP in ascolto sulla porta %d...\n", porta);

    struct sockaddr_in indirizzoClient;
    unsigned int lunghezzaClient;
    char bufferDati[BUFFERSIZE];

    // Ciclo per gestire continuamente le richieste
    while (1) {
        lunghezzaClient = sizeof(indirizzoClient);

        // Ricezione operazione dal client
        int byteRicevuti = recvfrom(socketServer, bufferDati, BUFFERSIZE, 0,
            (struct sockaddr*)&indirizzoClient, &lunghezzaClient);

        if (byteRicevuti < 0) {
            GestisciErrore("recvfrom() failed\n");
            continue;
        }

        printf("Handling client %s\n", inet_ntoa(indirizzoClient.sin_addr));

        char tipoOp = bufferDati[0];
        char descrizioneOp[50];

        switch (tipoOp) {
        case 'A':
            strcpy(descrizioneOp, "Addizione");
            break;
        case 'S':
            strcpy(descrizioneOp, "Sottrazione");
            break;
        case 'M':
            strcpy(descrizioneOp, "Moltiplicazione");
            break;
        case 'D':
            strcpy(descrizioneOp, "Divisione");
            break;
        default:
            strcpy(descrizioneOp, "TERMINE");
            break;
        }

        // Invio conferma operazione al client
        if (sendto(socketServer, descrizioneOp, strlen(descrizioneOp), 0,
            (struct sockaddr*)&indirizzoClient, lunghezzaClient) < 0) {
            GestisciErrore("sendto() failed\n");
            continue;
        }

        if (tipoOp == 'T') {
            printf("Client terminato\n");
            continue;
        }

        // Ricezione dei due numeri
        byteRicevuti = recvfrom(socketServer, bufferDati, BUFFERSIZE, 0,
            (struct sockaddr*)&indirizzoClient, &lunghezzaClient);

        if (byteRicevuti < 0) {
            GestisciErrore("recvfrom() failed per i numeri\n");
            continue;
        }

        int primoNum, secondoNum;
        memcpy(&primoNum, bufferDati, sizeof(int));
        memcpy(&secondoNum, bufferDati + sizeof(int), sizeof(int));

        double esito;
        int codiceErrore = 0;

        switch (tipoOp) {
        case 'A':
            esito = primoNum + secondoNum;
            break;
        case 'S':
            esito = primoNum - secondoNum;
            break;
        case 'M':
            esito = primoNum * secondoNum;
            break;
        case 'D':
            if (secondoNum != 0) {
                esito = (double)primoNum / secondoNum;
            }
            else {
                codiceErrore = 1;
                esito = 0.0;
            }
            break;
        }

        // Preparazione risposta con flag errore e risultato
        char bufferRisposta[sizeof(int) + sizeof(double)];
        memcpy(bufferRisposta, &codiceErrore, sizeof(int));
        memcpy(bufferRisposta + sizeof(int), &esito, sizeof(double));

        // Invio risultato al client
        if (sendto(socketServer, bufferRisposta, sizeof(bufferRisposta), 0,
            (struct sockaddr*)&indirizzoClient, lunghezzaClient) < 0) {
            GestisciErrore("sendto() failed per il risultato\n");
            continue;
        }
    }

    closesocket(socketServer);
    PulisciWinSock();
    return 0;
}