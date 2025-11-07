ARCH=arm-linux-gnueabihf-
EXT=.arm
CC=$(ARCH)gcc
CFLAGS=-gdwarf-4
LDFLAGS=-static -nostartfiles

all: fact.arm

fact.arm: fact.o
	$(CC) $(CFLAGS) $< -o $@ $(LDFLAGS)
