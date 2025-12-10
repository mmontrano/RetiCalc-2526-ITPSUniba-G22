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
#include <stdlib.h> // per atoi()
#define PROTOPORT 27015 // porta di default del protocollo
#define QLEN 6 // dimensione coda richieste

// Funzione per la gestione degli errori
void GestisciErrore(char* messaggioErrore) {
	printf("%s", messaggioErrore);
}	

void PulisciWinSock() {
#if defined _WIN32
	WSACleanup();
#endif
}

void gestisciClientTCP(int socketClient, int socketServer) {
	char msg[40] = "Connessione avvenuta con successo!";

	if (send(socketClient, msg, strlen(msg), 0) < 0) {
		GestisciErrore("send() failed\n");
		closesocket(socketServer);
		PulisciWinSock();
		return -1;
	}

	char tipoOp;
	char descrizioneOp[50];

	if (recv(socketClient, &tipoOp, sizeof(tipoOp), 0) < 0) {
		GestisciErrore("recv() failed\n");
		closesocket(socketServer);
		PulisciWinSock();
		return -1;
	}

	switch (tipoOp)
	{
	case 'A':
		strcpy_s(descrizioneOp, sizeof(descrizioneOp), "Addizione");
		break;
	case 'S':
		strcpy_s(descrizioneOp, sizeof(descrizioneOp), "Sottrazione");
		break;
	case 'M':
		strcpy_s(descrizioneOp, sizeof(descrizioneOp), "Moltiplicazione");
		break;
	case 'D':
		strcpy_s(descrizioneOp, sizeof(descrizioneOp), "Divisione");
		break;
	default:
		strcpy_s(descrizioneOp, sizeof(descrizioneOp), "TERMINE PROCESSO CLIENT");
		break;
	}

	if (send(socketClient, descrizioneOp, strlen(descrizioneOp), 0) < 0) {
		GestisciErrore("send() failed\n");
		closesocket(socketServer);
		PulisciWinSock();
		return -1;
	}

	int primoNum, secondoNum;
	double esito;

	if (recv(socketClient, &primoNum, sizeof(primoNum), 0) < 0) {
		GestisciErrore("recv() failed\n");
		closesocket(socketServer);
		PulisciWinSock();
		return -1;
	}

	if (recv(socketClient, &secondoNum, sizeof(secondoNum), 0) < 0) {
		GestisciErrore("recv() failed\n");
		closesocket(socketServer);
		PulisciWinSock();
		return -1;
	}

	switch (tipoOp)
	{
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
			double errore = -999999;  // valore di errore
			send(socketClient, (char*)&errore, sizeof(errore), 0);
			
			closesocket(socketClient);

			return;
		}
		break;
	}
	if (send(socketClient, (char*)&esito, sizeof(esito), 0) < 0) {
		GestisciErrore("send() failed\n");
		closesocket(socketServer);
		PulisciWinSock();
		return -1;
	}
}



int main(int argc, char* argv[]) {
	int porta;
	if (argc > 1) {
		porta = atoi(argv[1]); // converte l'argomento in binario se specificato
	}
	else {
		porta = PROTOPORT; // usa la porta di default
	}

	if (porta < 0) {
		printf("numero di porta non valido %s \n", argv[1]);
		return 0;
	}

#if defined WIN32 // inizializza Winsock
	WSADATA datiWsa;
	int risultato = WSAStartup(MAKEWORD(2, 2), &datiWsa);
	if (risultato != 0) {
		GestisciErrore("Error at WSAStartup()\n");
		return 0;
	}
#endif

	// Creazione della socket
	int socketServer = socket(PF_INET, SOCK_STREAM, IPPROTO_TCP);

	if (socketServer < 0) {
		GestisciErrore("Crezione socket fallita");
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
	// Metti la socket in ascolto
	if (listen(socketServer, QLEN) < 0) {
		GestisciErrore("listen() failed.\n");
		closesocket(socketServer);
		return -1;
	}

	// Accetta nuove connessioni
	struct sockaddr_in indirizzoClient;
	int socketClient;
	int lunghezzaClient;
	printf("Waiting for a client to connect...\n");

	while (1) {
		lunghezzaClient = sizeof(indirizzoClient);

		if ((socketClient = accept(socketServer, (struct sockaddr*)&indirizzoClient, &lunghezzaClient)) < 0) {

			GestisciErrore("accept() failed\n");
			closesocket(socketServer);
			PulisciWinSock();
			return -1;
		}

		printf("Handling client %s\n", inet_ntoa(indirizzoClient.sin_addr));
		gestisciClientTCP(socketClient, socketServer);
	}


	return 0;
}