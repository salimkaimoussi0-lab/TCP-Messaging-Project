#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <netdb.h>
#include <errno.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>


#define BUFSIZE 1024

int write_all(int sock, const char *buffer, int len) {
  while (len > 0) {
    int sent = write(sock, buffer, len);
    if (sent <= 0) return -1;
    buffer += sent;
    len -= sent;
  }
  return 0;
}

int read_line(int sock, char *buffer, int maxlen) {
  int i = 0;
  char c;
  while (i < maxlen - 1) {
    int n = read(sock, &c, 1);
    if (n <= 0) return -1;
    if (c == '\n') break;
    buffer[i++] = c;
  }
  buffer[i] = '\0';
  return 0;
}

int connect_server(const char *host, const char *port) {
  struct addrinfo hints, *res, *p;
  int sock;
  
  memset(&hints, 0, sizeof hints);
  hints.ai_family = AF_INET6; // IPv6
  hints.ai_socktype = SOCK_STREAM;
  
  int status = getaddrinfo(host, port, &hints, &res);
  if (status != 0) {
    fprintf(stderr, "getaddrinfo: %s\n", gai_strerror(status));
    return -1;
  }
  
  for (p = res; p != NULL; p = p->ai_next) {
    sock = socket(p->ai_family, p->ai_socktype, p->ai_protocol);
    if (sock == -1) continue;
    
    if (connect(sock, p->ai_addr, p->ai_addrlen) == -1) {
      close(sock);
      continue;
    }
    
    break;
  }
  
  freeaddrinfo(res);
  
  if (!p) {
    fprintf(stderr, "could not connect\n");
    return -1;
  }
  
  return sock;
}

void speak_to_server(int sock) {
  char sendbuf[BUFSIZE];
  char recvbuf[BUFSIZE];
  
  while (1) {
    printf(">>> ");
    fflush(stdout);
    
    if (!fgets(sendbuf, BUFSIZE, stdin)) break;
    
    // Nettoyage du retour à la ligne
    size_t len = strlen(sendbuf);
    if (sendbuf[len - 1] == '\n') sendbuf[len - 1] = '\0';
    
    if (strcmp(sendbuf, "quit") == 0 || strcmp(sendbuf, "q") == 0) {
      printf("Déconnexion...\n");
      break;
    }
    
    // Ajouter \n à la fin avant d'envoyer
        strncat(sendbuf, "\n", BUFSIZE - strlen(sendbuf) - 1);
        if (write_all(sock, sendbuf, strlen(sendbuf)) < 0) {
            perror("Erreur d'envoi");
            break;
        }

        if (read_line(sock, recvbuf, BUFSIZE) < 0) {
            perror("Erreur de lecture");
            break;
        }

        printf("%s\n", recvbuf);
    }

    close(sock);
}

int main(int argc, char *argv[]) {
    if (argc != 3) {
        fprintf(stderr, "Usage: %s <adresse> <port>\n", argv[0]);
        return 1;
    }

    int sock = connect_server(argv[1], argv[2]);
    if (sock < 0) return 1;

    speak_to_server(sock);
    return 0;
}
