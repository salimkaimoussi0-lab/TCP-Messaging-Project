#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <ctype.h>
#include <signal.h>
#include <errno.h>
#include <pthread.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <netdb.h>
#include <stdint.h>
#include <stddef.h>
#include <time.h>

#define BUFSIZE 1024
#define MAX_ALIAS_LEN 8

typedef struct msg_s {
  char from[MAX_ALIAS_LEN + 1];
  char content[BUFSIZE];
  struct msg_s* next;
} msg;

typedef struct {
  msg* head;
  msg* tail;
} mbox;

typedef struct client_data_s {
  int sock;
  pthread_t thread;
  char alias[MAX_ALIAS_LEN + 1];
  mbox box;
  struct client_data_s* next;
} client_data;

client_data *first = NULL, *last = NULL;
int nr_clients = 0;
pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;

void init_box(mbox *b) {
  b->head = b->tail = NULL;
}

void free_box(mbox *b) {
  msg *cur = b->head;
  while (cur) {
    msg *tmp = cur;
    cur = cur->next;
    free(tmp);
  }
  b->head = b->tail = NULL;
}

void push_msg(mbox *b, const char *from, const char *text) {
  msg *m = malloc(sizeof(msg));
  if (!m) return;
  strncpy(m->from, from, MAX_ALIAS_LEN);
  m->from[MAX_ALIAS_LEN] = '\0';
  strncpy(m->content, text, BUFSIZE - 1);
  m->content[BUFSIZE - 1] = '\0';
  m->next = NULL;
  if (!b->head) b->head = m;
  else b->tail->next = m;
  b->tail = m;
}

msg* pop_msg(mbox *b) {
  if (!b->head) return NULL;
  msg *m = b->head;
  b->head = m->next;
  if (!b->head) b->tail = NULL;
  return m;
}

void init_clients() {
  nr_clients = 0;
  first = last = NULL;
}

client_data* alloc_client(int sock) {
  client_data* cli = malloc(sizeof(client_data));
  if (!cli) return NULL;
  cli->sock = sock;
  cli->alias[0] = '\0';
  init_box(&cli->box);
  cli->next = NULL;
  
  pthread_mutex_lock(&lock);
  if (last) last->next = cli;
  else first = cli;
  last = cli;
  nr_clients++;
  pthread_mutex_unlock(&lock);
  
  return cli;
}

void free_client(client_data* cli) {
  pthread_mutex_lock(&lock);
  client_data **p = &first;
  while (*p && *p != cli) p = &(*p)->next;
  if (*p) {
    *p = cli->next;
    if (cli == last) last = NULL;
    nr_clients--;
  }
  pthread_mutex_unlock(&lock);
  
  free_box(&cli->box);
  close(cli->sock);
  free(cli);
}

int valid_alias(const char *alias) {
  int len = strlen(alias);
  if (len < 1 || len > MAX_ALIAS_LEN) return 0;
  for (int i = 0; i < len; i++) {
    if (!isalnum(alias[i])) return 0;
  }
  return 1;
}

client_data* search_client(const char *alias) {
  pthread_mutex_lock(&lock);
  client_data *cur = first;
  while (cur) {
    if (strcmp(cur->alias, alias) == 0) {
      pthread_mutex_unlock(&lock);
      return cur;
    }
    cur = cur->next;
  }
  pthread_mutex_unlock(&lock);
  return NULL;
}

int get_question(int sock, char *buf, int *len, char *question) {
  int i = 0;
  while (1) {
    if (*len == 0) {
      *len = read(sock, buf, BUFSIZE);
      if (*len <= 0) return -1;
      buf[*len] = '\0';
    }
    
    while (i < *len && buf[i] != '\n') {
      question[i] = buf[i];
      i++;
    }
    
    if (i < *len && buf[i] == '\n') {
      question[i] = '\0';
      if (i > 0 && question[i - 1] == '\r') {
        question[i - 1] = '\0';
      }
      memmove(buf, buf + i + 1, *len - i - 1);
      *len -= i + 1;
      return 0;
    }
  }
}

int write_all(int sock, const char *buf, int len) {
  while (len > 0) {
    int sent = write(sock, buf, len);
    if (sent <= 0) return -1;
    buf += sent;
    len -= sent;
  }
  return 0;
}

int do_alias(client_data *cli, char *args, char *resp) {
  if (!args || !valid_alias(args)) {
    snprintf(resp, BUFSIZE, "fail invalid alias\n");
    return 0;
  }
  if (search_client(args)) {
    snprintf(resp, BUFSIZE, "fail alias unavailable\n");
    return 0;
  }
  strncpy(cli->alias, args, MAX_ALIAS_LEN);
  cli->alias[MAX_ALIAS_LEN] = '\0';
  snprintf(resp, BUFSIZE, "ok\n");
  return 0;
}

int do_list(client_data *cli, char *resp) {
  if (!cli->alias[0]) {
    snprintf(resp, BUFSIZE, "fail set alias first\n");
    return 0;
  }
  
  pthread_mutex_lock(&lock);
  client_data *cur = first;
  snprintf(resp, BUFSIZE, "ok");
  while (cur) {
    if (cur->alias[0]) {
      strncat(resp, " ", BUFSIZE - strlen(resp) - 1);
      strncat(resp, cur->alias, BUFSIZE - strlen(resp) - 1);
    }
    cur = cur->next;
  }
  strncat(resp, "\n", BUFSIZE - strlen(resp) - 1);
  pthread_mutex_unlock(&lock);
  return 0;
}

int do_send(client_data *cli, char *args, char *resp) {
  if (!cli->alias[0]) {
    snprintf(resp, BUFSIZE, "fail set alias first\n");
    return 0;
  }
  char *target = strtok(args, " ");
  char *message = strtok(NULL, "");
  if (!target || !message || strlen(message) == 0) {
    snprintf(resp, BUFSIZE, "fail missing target or message\n");
    return 0;
  }
  client_data *dest = search_client(target);
  if (!dest || !dest->alias[0]) {
    snprintf(resp, BUFSIZE, "fail user not found\n");
    return 0;
  }
  push_msg(&dest->box, cli->alias, message);
  snprintf(resp, BUFSIZE, "ok\n");
  return 0;
}

int do_recv(client_data *cli, char *resp) {
  if (!cli->alias[0]) {
    snprintf(resp, BUFSIZE, "fail set alias first\n");
    return 0;
  }
  msg *m = pop_msg(&cli->box);
  if (!m) {
    snprintf(resp, BUFSIZE, "ok\n");
  } else {
    snprintf(resp, BUFSIZE, "ok %s %s\n", m->from, m->content);
    free(m);
  }
  return 0;
}

int eval_quest(char *q, client_data *cli, char *resp) {
  char *cmd = strtok(q, " ");
  char *args = strtok(NULL, "");
  if (!cmd) {
    snprintf(resp, BUFSIZE, "fail empty command\n");
    return 0;
  }
  if (strcmp(cmd, "alias") == 0) return do_alias(cli, args, resp);
  if (strcmp(cmd, "list") == 0) return do_list(cli, resp);
  if (strcmp(cmd, "send") == 0) return do_send(cli, args, resp);
  if (strcmp(cmd, "recv") == 0) return do_recv(cli, resp);
  if (strcmp(cmd, "quit") == 0) return -1;
  
  snprintf(resp, BUFSIZE, "fail unknown command '%s'\n", cmd);
  return 0;
}

void* worker(void *arg) {
  client_data *cli = (client_data*)arg;
  char buf[BUFSIZE], question[BUFSIZE], response[BUFSIZE];
  int len = 0;
  
  while (1) {
    if (get_question(cli->sock, buf, &len, question) < 0) break;
    if (eval_quest(question, cli, response) < 0) break;
    if (write_all(cli->sock, response, strlen(response)) < 0) break;
  }
  
  free_client(cli);
  return NULL;
}

void listen_port(int port_num) {
  int sock = socket(PF_INET6, SOCK_STREAM, 0);
  if (sock < 0) { perror("socket"); exit(1); }
  
  int optval = 1;
  setsockopt(sock, SOL_SOCKET, SO_REUSEADDR, &optval, sizeof(optval));
  
  struct sockaddr_in6 sin;
  memset(&sin, 0, sizeof(sin));
  sin.sin6_family = AF_INET6;
  sin.sin6_port = htons(port_num);
  
  if (bind(sock, (struct sockaddr*)&sin, sizeof(sin)) < 0) {
    perror("bind"); exit(1);
  }
  
  if (listen(sock, 1024) < 0) {
    perror("listen"); exit(1);
  }
  
  while (1) {
    struct sockaddr_in6 client_addr;
    socklen_t addr_len = sizeof(client_addr);
    int client_sock = accept(sock, (struct sockaddr*)&client_addr, &addr_len);
    if (client_sock < 0) { perror("accept"); continue; }
    
    // 🌍 Reverse DNS
    char host[NI_MAXHOST];
    if (getnameinfo((struct sockaddr*)&client_addr, addr_len,
                    host, sizeof(host), NULL, 0, 0) == 0) {
      printf("Connexion depuis %s\n", host);
    } else {
      printf("Connexion (adresse inconnue)\n");
    }
    
    client_data *cli = alloc_client(client_sock);
    pthread_create(&cli->thread, NULL, worker, cli);
  }
}

int main(int argc, char **argv) {
  if (argc != 2) {
    fprintf(stderr, "Usage: %s port\n", argv[0]);
    exit(1);
  }
  
  signal(SIGPIPE, SIG_IGN);
  init_clients();
  
  int port = atoi(argv[1]);
  listen_port(port);
  return 0;
}



