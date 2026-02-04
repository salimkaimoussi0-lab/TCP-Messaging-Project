// KAIMOUSSI Salim//
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <time.h>
#include <arpa/inet.h>

#define BUFSIZE 1024
#define PORT 12345

void handle_client(int client_sock) {
    char buffer[BUFSIZE];
    int n;

    while ((n = read(client_sock, buffer, BUFSIZE - 1)) > 0) {
        buffer[n] = '\0';
        char response[BUFSIZE];
        
        // Extraction de la commande
        char *command = strtok(buffer, " \r\n");
        if (!command) {
            write(client_sock, "fail empty command\n", 20);
            continue;
        }

        if (strcmp(command, "echo") == 0) {
            char *args = strchr(buffer, ' ');
            if (args) args++; // Passer l'espace après 'echo'
            snprintf(response, BUFSIZE, "ok %s\n", args ? args : "");
        } else if (strcmp(command, "random") == 0) {
            char *arg = strtok(NULL, " \r\n");
            int max = arg ? atoi(arg) : RAND_MAX;
            snprintf(response, BUFSIZE, "ok %d\n", rand() % max);
        } else if (strcmp(command, "time") == 0) {
            time_t t = time(NULL);
            char time_str[BUFSIZE];
            strftime(time_str, BUFSIZE, "%Y-%m-%d %H:%M:%S", localtime(&t));
            snprintf(response, BUFSIZE, "ok %s\n", time_str);
        } else if (strcmp(command, "quit") == 0) {
            close(client_sock);
            return;
        } else {
            snprintf(response, BUFSIZE, "fail unknown command '%s'\n", command);
        }

        write(client_sock, response, strlen(response));
    }

    close(client_sock);
}

int main() {
    srand(time(NULL));
    int server_sock, client_sock;
    struct sockaddr_in server_addr, client_addr;
    socklen_t client_len = sizeof(client_addr);

    server_sock = socket(AF_INET, SOCK_STREAM, 0);
    if (server_sock < 0) {
        perror("socket failed");
        exit(1);
    }

    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = INADDR_ANY;
    server_addr.sin_port = htons(PORT);

    if (bind(server_sock, (struct sockaddr*)&server_addr, sizeof(server_addr)) < 0) {
        perror("bind failed");
        exit(1);
    }

    listen(server_sock, 5);
    printf("Server listening on port %d\n", PORT);

    while ((client_sock = accept(server_sock, (struct sockaddr*)&client_addr, &client_len)) >= 0) {
        if (fork() == 0) { // Création d'un processus fils pour gérer le client
            close(server_sock);
            handle_client(client_sock);
            exit(0);
        }
        close(client_sock);
    }

    close(server_sock);
    return 0;
}

