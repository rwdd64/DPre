CFLAGS=-Wall -ggdb

.PHONY: all lib

all: lib static shared

static: main.c
	$(CC) -o $@ $(CFLAGS) $? $(PWD)/libdpre.a -luuid

shared: main.c
	$(CC) -o $@ $(CFLAGS) $? $(PWD)/libdpre.so -luuid

lib:
	make -C ..
	cp ../bin/* .
