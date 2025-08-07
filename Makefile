CC = gcc
CFLAGS = -I. -Wall

client: client.c requests.c helpers.c buffer.c parson.c
	$(CC) $(CFLAGS) -o client client.c requests.c helpers.c buffer.c parson.c

run: client
	./client

clean:
	rm -f client
