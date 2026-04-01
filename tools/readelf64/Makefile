CC      := gcc
CFLAGS  := -Wall -Wextra -std=c11 -O2

all: readelf64

readelf64: main.o readelf64.o
	$(CC) $(CFLAGS) -o $@ $^

main.o: main.c
	$(CC) $(CFLAGS) -c -o $@ $<

readelf64.o: readelf64.c
	$(CC) $(CFLAGS) -c -o $@ $<

hello: hello.c
	$(CC) $(CFLAGS) -no-pie -g -o $@ $<

clean:
	rm -f *.o readelf64
