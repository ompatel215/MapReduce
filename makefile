CC=gcc
CFLAGS=-O2 -Wall -Wextra
LDFLAGS_PTHREAD=-lpthread

all: thread_sort process_sort thread_max process_max

thread_sort: thread_sort.c
	$(CC) $(CFLAGS) thread_sort.c -o thread_sort $(LDFLAGS_PTHREAD)

process_sort: process_sort.c
	$(CC) $(CFLAGS) process_sort.c -o process_sort

thread_max: thread_max.c
	$(CC) $(CFLAGS) thread_max.c -o thread_max $(LDFLAGS_PTHREAD)

process_max: process_max.c
	$(CC) $(CFLAGS) process_max.c -o process_max

clean:
	rm -f thread_sort process_sort thread_max process_max
