CC = clang
CFLAGS = -O3 -pthread -Wall -Werror
ARCH = $(shell uname -m)

ifeq ($(ARCH),x86_64) # x84-64: enable cmpxchg16b
	CFLAGS += -mcx16
else # ARM64: use v8.1-a for casp/cas
	CFLAGS += -march=armv8.1-a
endif

main: main.c bench.c smr.c
	$(CC) $(CFLAGS) -o $@ $^

all: main

test: main
	./main

clean:
	rm -f main
