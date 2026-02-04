// KAIMOUSSI Salim//
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <signal.h>

#define BUFFER_SIZE 1024

void client_arrived(int sock) {
    char buffer[BUFFER_SIZE];
    int n;

    while ((n = read(sock, buffer, BUFFER_SIZE - 1)) > 0) {
        buffer[n] = '\0';  // Assurez-vous que le message est bien une chaîne C
        printf("Reçu : %s", buffer);

        char response[BUFFER_SIZE + 20];
        snprintf(response, sizeof(response), "tu as dit : %s", buffer);

        write(sock, response, strlen(response));
    }

    close(sock);
}

void listen_port(int port_num) {
    int server_sock, client_sock;
    struct sockaddr_in6 server_addr;

    // Création de la socket
    server_sock = socket(AF_INET6, SOCK_STREAM, 0);
    if (server_sock < 0) {
        perror("Erreur lors de la création de la socket");
        exit(EXIT_FAILURE);
    }

    // Configuration de l'adresse
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin6_family = AF_INET6;
    server_addr.sin6_port = htons(port_num);
    server_addr.sin6_addr = in6addr_any;

    // Éviter l'erreur "Address already in use"
    int optval = 1;
    setsockopt(server_sock, SOL_SOCKET, SO_REUSEADDR, &optval, sizeof(optval));

    // Liaison de la socket
    if (bind(server_sock, (struct sockaddr*)&server_addr, sizeof(server_addr)) < 0) {
        perror("Erreur lors de la liaison (bind)");
        close(server_sock);
        exit(EXIT_FAILURE);
    }

    // Écoute des connexions entrantes
    if (listen(server_sock, 5) < 0) {
        perror("Erreur lors de l'écoute (listen)");
        close(server_sock);
        exit(EXIT_FAILURE);
    }

    printf("Serveur en attente de connexion sur le port %d...\n", port_num);

    // Boucle d'acceptation des clients
    while (1) {
        client_sock = accept(server_sock, NULL, NULL);
        if (client_sock < 0) {
            perror("Erreur lors de l'acceptation du client");
            continue;
        }
        printf("Client connecté !\n");
        client_arrived(client_sock);
    }

    close(server_sock);
}

int main(int argc, char *argv[]) {
    if (argc != 2) {
        fprintf(stderr, "Utilisation : %s <port>\n", argv[0]);
        exit(EXIT_FAILURE);
    }

    int port = atoi(argv[1]);
    listen_port(port);

    return 0;
}
