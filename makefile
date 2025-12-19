CC = gcc
CFLAGS = -Wall -Wextra -pthread -O2

all: parallel serial

parallel: parallel.c
	$(CC) $(CFLAGS) -o parallel parallel.c
serial: serial.c
	$(CC) -Wall -Wextra -O2 -o serial serial.c

clean:
	rm -f parallel serial
