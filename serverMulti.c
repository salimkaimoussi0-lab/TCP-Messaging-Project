// KAIMOUSSI Salim//
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <pthread.h>
#include <arpa/inet.h>
#include <signal.h>

#define BUFFER_SIZE 1024

// Structure pour stocker les informations d'un client
typedef struct client_data_s {
    int sock;
    pthread_t thread;
} client_data;

// Fonction exécutée par chaque thread client
void *client_handler(void *arg) {
    client_data *cli = (client_data *)arg;
    char buffer[BUFFER_SIZE];
    int n;

    while ((n = read(cli->sock, buffer, sizeof(buffer) - 1)) > 0) {
        buffer[n] = '\0'; // Assurez-vous que le message est bien une chaîne C
        printf("Client %d a dit : %s", cli->sock, buffer);
        
        char response[BUFFER_SIZE + 20];
        snprintf(response, sizeof(response), "tu as dit : %s", buffer);
        write(cli->sock, response, strlen(response));
    }

    printf("Client %d déconnecté.\n", cli->sock);
    close(cli->sock);
    free(cli);
    return NULL;
}

// Fonction pour écouter sur un port donné et accepter plusieurs clients
void listen_port(int port_num) {
    int server_sock, client_sock;
    struct sockaddr_in6 server_addr;

    server_sock = socket(AF_INET6, SOCK_STREAM, 0);
    if (server_sock < 0) {
        perror("Erreur lors de la création de la socket");
        exit(EXIT_FAILURE);
    }

    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin6_family = AF_INET6;
    server_addr.sin6_port = htons(port_num);
    server_addr.sin6_addr = in6addr_any;

    int optval = 1;
    setsockopt(server_sock, SOL_SOCKET, SO_REUSEADDR, &optval, sizeof(optval));

    if (bind(server_sock, (struct sockaddr*)&server_addr, sizeof(server_addr)) < 0) {
        perror("Erreur lors de la liaison (bind)");
        close(server_sock);
        exit(EXIT_FAILURE);
    }

    if (listen(server_sock, 5) < 0) {
        perror("Erreur lors de l'écoute (listen)");
        close(server_sock);
        exit(EXIT_FAILURE);
    }

    printf("Serveur multi-client en écoute sur le port %d...\n", port_num);

    while (1) {
        client_sock = accept(server_sock, NULL, NULL);
        if (client_sock < 0) {
            perror("Erreur lors de l'acceptation du client");
            continue;
        }

        printf("Nouveau client connecté : %d\n", client_sock);

        client_data *cli = malloc(sizeof(client_data));
        cli->sock = client_sock;

        if (pthread_create(&cli->thread, NULL, client_handler, (void *)cli) != 0) {
            perror("Erreur lors de la création du thread");
            close(client_sock);
            free(cli);
        }
    }

    close(server_sock);
}

// Fonction principale pour lancer le serveur
int main(int argc, char *argv[]) {
    if (argc != 2) {
        fprintf(stderr, "Utilisation : %s <port>\n", argv[0]);
        exit(EXIT_FAILURE);
    }

    int port = atoi(argv[1]);
    listen_port(port);

    return 0;
}
