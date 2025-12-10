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
#define BUFFERSIZE 512
#define PROTOPORT 5193 // Porta di default del protocollo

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
		printf("error at WSASturtup\n");
		return -1;
	}
#endif
	// Creazione della socket
	int socketClient = socket(PF_INET, SOCK_STREAM, IPPROTO_TCP);
	if (socketClient < 0) {
		GestisciErrore("Creazione socket fallita");
		PulisciWinSock();
		return -1;
	}

	char hostServer[20];
	printf("Inserire il nome del server: ");
	fgets(hostServer, sizeof(hostServer), stdin);
	hostServer[strcspn(hostServer, "\n")] = '\0'; // elimina il carattere newline

	struct hostent* infoHost = gethostbyname(hostServer);

	// Connessione al server
	struct sockaddr_in indirizzoServer;
	memset(&indirizzoServer, 0, sizeof(indirizzoServer));
	indirizzoServer.sin_family = AF_INET;
	memcpy(&indirizzoServer.sin_addr, infoHost->h_addr_list[0], infoHost->h_length);
	indirizzoServer.sin_port = htons(27015);

	if ((connect(socketClient, (struct sockaddr*)&indirizzoServer, sizeof(indirizzoServer)) < 0)) {
		GestisciErrore("connect() failed\n");
		closesocket(socketClient);
		PulisciWinSock();
		return -1;
	}

	char buffer[BUFFERSIZE];
	int byteRicevuti = recv(socketClient, buffer, BUFFERSIZE, 0);
	if (byteRicevuti < 0) {
		GestisciErrore("recv() failed\n");
		closesocket(socketClient);
		PulisciWinSock();
		return -1;
	}
	else {
		buffer[(byteRicevuti)] = '\0';
		printf("%s", buffer);
	}

	char tipoOp;
	printf("\nInserire l'operazione da eseguire (A, S, M, D): ");
	scanf(" %c", &tipoOp);
	tipoOp = toupper((unsigned char)tipoOp);

	if (send(socketClient, &tipoOp, sizeof(tipoOp), 0) < 0) {
		GestisciErrore("send() failed\n");
		closesocket(socketClient);
		PulisciWinSock();
		return -1;
	}
	
	memset(buffer, 0, sizeof(buffer));
	if (recv(socketClient, buffer, BUFFERSIZE, 0) < 0) {
		GestisciErrore("recv() failed\n");
		closesocket(socketClient);
		PulisciWinSock(); 
		return -1;
	}

	if (buffer[0] == 'T'){
		printf("Termine del processo client.\n");
		closesocket(socketClient);
		PulisciWinSock();
		return 0;
	}else {
		buffer[(byteRicevuti)] = '\0';
		printf("Operazione scelta: %s\n", buffer);

		int primoNum, secondoNum;
		printf("Inserire il primo numero: ");
		scanf("%d", &primoNum);
		printf("Inserire il secondo numero: ");
		scanf("%d", &secondoNum);

		if (send(socketClient, &primoNum, sizeof(primoNum), 0) < 0) {
			GestisciErrore("send() failed\n");
			closesocket(socketClient);
			PulisciWinSock();
			return -1;
		}

		if (send(socketClient, &secondoNum, sizeof(secondoNum), 0) < 0) {
			GestisciErrore("send() failed\n");
			closesocket(socketClient);
			PulisciWinSock();
			return -1;
		}

		double esito;
		if (recv(socketClient, (char*)&esito, sizeof(esito), 0) < 0) {
			GestisciErrore("recv() failed\n");
			closesocket(socketClient);
			PulisciWinSock();
			return -1;
		}

		if (esito == -999999) {
			printf("Errore: divisione per zero!\n");
		}
		else {
			printf("Risultato: %.2f\n", esito);
		}

		printf("Termine del processo client.\n");
		closesocket(socketClient);
		PulisciWinSock();
		return 0;
	}

	return 0;
}