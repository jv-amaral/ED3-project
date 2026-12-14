CC = gcc
CFLAGS = -Wall -Wextra -g
FONTES = main.c $(wildcard src/funcionalidades/*.c src/auxiliares/*.c)

.PHONY: all run clean

all: programaTrab

programaTrab: $(FONTES) $(wildcard include/*.h) Makefile
	$(CC) $(CPPFLAGS) -Iinclude $(CFLAGS) $(FONTES) $(LDFLAGS) $(LDLIBS) -o $@

run: programaTrab
	./programaTrab

clean:
	rm -f programaTrab
