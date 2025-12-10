#define _CRT_SECURE_NO_WARNINGS
#if defined _WIN32
#include <winsock.h>
#pragma comment(lib, "ws2_32.lib")
#else
#define closesocket close
#include <sys/socket.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <netdb.h>
#endif
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <ctype.h>

#define BUFFERSIZE 512
#define PROTOPORT 27015

void GestisciErrore(char* messaggioErrore) {
    printf("%s", messaggioErrore);
}

void PulisciWinSock() {
#if defined _WIN32
    WSACleanup();
#endif
}

int main(void) {
#if defined _WIN32
    WSADATA datiWsa;
    int risultato = WSAStartup(MAKEWORD(2, 2), &datiWsa);
    if (risultato != 0) {
        printf("error at WSAStartup\n");
        return -1;
    }
#endif

    // Creazione socket UDP
    int socketClient = socket(PF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (socketClient < 0) {
        GestisciErrore("Creazione socket fallita\n");
        PulisciWinSock();
        return -1;
    }

    char hostServer[20];
    printf("Inserire il nome del server: ");
    fgets(hostServer, sizeof(hostServer), stdin);
    hostServer[strcspn(hostServer, "\n")] = '\0';

    struct hostent* infoHost = gethostbyname(hostServer);
    if (infoHost == NULL) {
        GestisciErrore("gethostbyname() failed\n");
        closesocket(socketClient);
        PulisciWinSock();
        return -1;
    }

    // Configurazione indirizzo del server
    struct sockaddr_in indirizzoServer;
    memset(&indirizzoServer, 0, sizeof(indirizzoServer));
    indirizzoServer.sin_family = AF_INET;
    memcpy(&indirizzoServer.sin_addr, infoHost->h_addr_list[0], infoHost->h_length);
    indirizzoServer.sin_port = htons(PROTOPORT);

    char tipoOp;
    printf("Inserire l'operazione da eseguire (A, S, M, D): ");
    scanf(" %c", &tipoOp);
    tipoOp = toupper((unsigned char)tipoOp);

    // Invio dell'operazione scelta
    if (sendto(socketClient, &tipoOp, sizeof(tipoOp), 0,
        (struct sockaddr*)&indirizzoServer, sizeof(indirizzoServer)) < 0) {
        GestisciErrore("sendto() failed per operazione\n");
        closesocket(socketClient);
        PulisciWinSock();
        return -1;
    }

    // Ricezione conferma operazione
    char buffer[BUFFERSIZE];
    struct sockaddr_in indirizzoMittente;
    unsigned int dimensioneMittente = sizeof(indirizzoMittente);

    int byteRicevuti = recvfrom(socketClient, buffer, BUFFERSIZE, 0,
        (struct sockaddr*)&indirizzoMittente, &dimensioneMittente);

    if (byteRicevuti < 0) {
        GestisciErrore("recvfrom() failed\n");
        closesocket(socketClient);
        PulisciWinSock();
        return -1;
    }

    buffer[byteRicevuti] = '\0';

    if (strcmp(buffer, "TERMINE") == 0) {
        printf("Termine del processo client.\n");
        closesocket(socketClient);
        PulisciWinSock();
        return 0;
    }

    printf("Operazione scelta: %s\n", buffer);

    int primoNum, secondoNum;
    printf("Inserire il primo numero: ");
    scanf("%d", &primoNum);
    printf("Inserire il secondo numero: ");
    scanf("%d", &secondoNum);

    // Invio dei due numeri in un singolo datagramma
    char bufferNumeri[sizeof(int) * 2];
    memcpy(bufferNumeri, &primoNum, sizeof(int));
    memcpy(bufferNumeri + sizeof(int), &secondoNum, sizeof(int));

    if (sendto(socketClient, bufferNumeri, sizeof(bufferNumeri), 0,
        (struct sockaddr*)&indirizzoServer, sizeof(indirizzoServer)) < 0) {
        GestisciErrore("sendto() failed per i numeri\n");
        closesocket(socketClient);
        PulisciWinSock();
        return -1;
    }

    // Ricezione risultato con flag di errore
    char bufferRisposta[sizeof(int) + sizeof(double)];
    dimensioneMittente = sizeof(indirizzoMittente);

    byteRicevuti = recvfrom(socketClient, bufferRisposta, sizeof(bufferRisposta), 0,
        (struct sockaddr*)&indirizzoMittente, &dimensioneMittente);

    if (byteRicevuti < 0) {
        GestisciErrore("recvfrom() failed per il risultato\n");
        closesocket(socketClient);
        PulisciWinSock();
        return -1;
    }

    int codiceErrore;
    double esito;
    memcpy(&codiceErrore, bufferRisposta, sizeof(int));
    memcpy(&esito, bufferRisposta + sizeof(int), sizeof(double));

    if (codiceErrore) {
        printf("Errore: Divisione per zero!\n");
    }
    else {
        printf("Risultato: %.2f\n", esito);
    }

    printf("Termine del processo client.\n");
    closesocket(socketClient);
    PulisciWinSock();
    return 0;
}