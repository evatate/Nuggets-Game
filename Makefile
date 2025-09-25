LIBS = libcs50/libcs50-given.a -lm -lncurses

CC = gcc
CFLAGS = -Wall -pedantic -std=c11 -ggdb -I../common -I../libcs50 
MAKE = make
VALGRIND = valgrind --leak-check=full --show-leak-kinds=all --track-origins=yes

OBJS = server.o map.o support/message.o support/log.o player.o

all: server client

server: $(OBJS)
	$(CC) $(CFLAGS) $^ $(LIBS) -o $@

client: client.o support/message.o support/log.o
	$(CC) $(CFLAGS) $^ $(LIBS) -o $@

##server.o: server.c player.o map.o libcs50/hashtable.o libcs50/file.h support/message.h support/log.h

##libcs50/hashtable.o: libcs50/set.h libs/hash.h libs/hashtable.h

##player.o: libcs50/mem.h player.h map.o support/message.h

##map.o: libcs50/file.h libcs50/mem.h player.h map.h support/message.h

clean:
	rm -f *~ *.o *.dSYM
	rm -f server
	rm -f server.o
	rm -f client
	rm -f player.o
	rm -f map.o
