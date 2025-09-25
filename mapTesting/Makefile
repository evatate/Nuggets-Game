LIBS = ../libcs50/libcs50-given.a -lm

CC = gcc
CFLAGS = -Wall -pedantic -std=c11 -ggdb -I../libcs50 
MAKE = make
VALGRIND = valgrind --leak-check=full --show-leak-kinds=all --track-origins=yes

OBJS = ../player.o testMap.o ../map.o ../support/message.o ../support/log.o

AOBJS = ../player.o TestMap.o ../map.o ../support/message.o ../support/log.o

all: TestMap

TestMap: $(AOBJS)
	$(CC) $(CFLAGS) $^ $(LIBS) -o $@

valgrind: testMap
	$(VALGRIND) ./testMap

acvalgrind: TestMap
	$(VALGRIND) ./TestMap

clean:
	rm -f *~ *.o *.dSYM
	rm -f server
	rm -f server.o
	rm -f player.o
	rm -f map.o
