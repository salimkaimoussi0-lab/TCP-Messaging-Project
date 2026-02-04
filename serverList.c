// KAIMOUSSI Salim//
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <pthread.h>
#include <arpa/inet.h>
#include <time.h>

#define BUFSIZE 1024
#define PORT 12345

typedef struct client_data {
    int socket;
    struct client_data *next;
} client_data;

client_data *first = NULL;
client_data *last = NULL;
pthread_mutex_t client_list_mutex = PTHREAD_MUTEX_INITIALIZER;

void add_client(int client_socket) {
    pthread_mutex_lock(&client_list_mutex);
    client_data *new_client = malloc(sizeof(client_data));
    new_client->socket = client_socket;
    new_client->next = NULL;

    if (last == NULL) {
        first = last = new_client;
    } else {
        last->next = new_client;
        last = new_client;
    }
    pthread_mutex_unlock(&client_list_mutex);
}

void remove_client(int client_socket) {
    pthread_mutex_lock(&client_list_mutex);
    client_data *prev = NULL, *curr = first;
    while (curr != NULL) {
        if (curr->socket == client_socket) {
            if (prev == NULL) {
                first = curr->next;
            } else {
                prev->next = curr->next;
            }
            if (curr == last) {
                last = prev;
            }
            free(curr);
            break;
        }
        prev = curr;
        curr = curr->next;
    }
    pthread_mutex_unlock(&client_list_mutex);
}

int do_list(char *resp) {
    pthread_mutex_lock(&client_list_mutex);
    char buffer[BUFSIZE] = "Clients connectés : ";
    client_data *curr = first;
    while (curr != NULL) {
        char temp[20];
        snprintf(temp, sizeof(temp), "%d ", curr->socket);
        strncat(buffer, temp, sizeof(buffer) - strlen(buffer) - 1);
        curr = curr->next;
    }
    pthread_mutex_unlock(&client_list_mutex);
    snprintf(resp, BUFSIZE, "%s\n", buffer);
    return 0;
}

void handle_client(int client_sock) {
    add_client(client_sock);
    char buffer[BUFSIZE];
    int n;
    while ((n = read(client_sock, buffer, BUFSIZE - 1)) > 0) {
        buffer[n] = '\0';
        char response[BUFSIZE];
        char *command = strtok(buffer, " \r\n");
        if (!command) continue;
        if (strcmp(command, "list") == 0) {
            do_list(response);
        } else if (strcmp(command, "quit") == 0) {
            remove_client(client_sock);
            close(client_sock);
            return;
        } else {
            snprintf(response, BUFSIZE, "fail unknown command '%s'\n", command);
        }
        write(client_sock, response, strlen(response));
    }
    remove_client(client_sock);
    close(client_sock);
}

int main() {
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
        pthread_t client_thread;
        int *client_sock_ptr = malloc(sizeof(int));
        *client_sock_ptr = client_sock;
        pthread_create(&client_thread, NULL, (void *(*)(void *))handle_client, client_sock_ptr);
        pthread_detach(client_thread);
    }
    close(server_sock);
    return 0;
}
