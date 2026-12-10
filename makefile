CC=gcc
CFLAGS=-O3 -Wall

bruteforce: bruteforce.o md5.o

clean:
	rm -rf *.o bruteforce

