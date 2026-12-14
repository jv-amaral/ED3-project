all:
	gcc -Wall -Wextra -g -Iinclude main.c src/funcionalidades/*.c src/auxiliares/*.c -o programaTrab

run:
	./programaTrab

clean:
	rm -f programaTrab
