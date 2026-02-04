CC = gcc
CFLAGS = -Wall -Wextra -pthread -g

TARGETS = serverEcho serverMulti serverCom serverList serverMess clientMess

all: $(TARGETS)

serverEcho: serverEcho.c
	$(CC) $(CFLAGS) -o $@ $<

serverMulti: serverMulti.c
	$(CC) $(CFLAGS) -o $@ $<

serverCom: serverCom.c
	$(CC) $(CFLAGS) -o $@ $<

serverList: serverList.c
	$(CC) $(CFLAGS) -o $@ $<

serverMess: serverMess.c
	$(CC) $(CFLAGS) -o $@ $<

clientMess: clientMess.c
	$(CC) $(CFLAGS) -o $@ $<

clean:
	rm -f $(TARGETS) *.o *.exe