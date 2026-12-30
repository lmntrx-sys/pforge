CC = gcc
CFLAGS = -Wall -Wextra -g -fsanitize=address,undefined -Werror=format-security

pforge: ./src/main.c ./src/lexer.c ./src/ref_table.c ./src/Token.c ./src/parser.c ./src/memory.c
	$(CC) $(CFLAGS) -o pforge ./src/main.c ./src/lexer.c ./src/ref_table.c ./src/Token.c ./src/parser.c ./src/memory.c

clean:
	rm -f pforge
