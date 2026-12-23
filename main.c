#include <stdlib.h>
#include "common.h"
#include "lexer.h"
#include "Token.h"
#include "parser.h"
#include "memory.h"

static char* readFile(const char* path) {
    //  Open the file in binary mode
    FILE* file = fopen(path, "rb");
    if (file == NULL) {
        fprintf(stderr, "Could not read file at \"%s\".\n", path);
        exit(64);
    }

    //  Seek to the end of the file to determine its size
    fseek(file, 0L, SEEK_END);
    long unsigned fileSize = ftell(file);
    rewind(file);

    // Allocate memory for the file content plus a null terminator
    char* buffer = (char*)malloc(fileSize+1);
    if (buffer == NULL) {
        fprintf(stderr, "Not enough memory in \"%s\".\n", path);
        exit(74);
    }
    // Read the file into the buffer
    size_t bytesRead = fread(buffer, sizeof(char), fileSize, file);

    //  Check if the entire file was read successfully
    if (bytesRead < fileSize) {
        fprintf(stderr, "Could not read file \"%s\".\n", path);
        exit(74);
    }
    buffer[bytesRead] = '\0';

    fclose(file);
    return buffer;
}

int main() {
    char* source = readFile("test.pf");
    if (source == NULL) return 1;

    int line = 1;
    int pos = 0;
    /* Initialize the token array with an initial capacity of 64 tokens. */
    size_t capacity = 64;
    size_t count = 0;
    Token *tokens = arena_init(&(Arena){0}, capacity * sizeof(*tokens));
    if (tokens == NULL) {
        fprintf(stderr, "Not enough memory.\n");
        free(source);
        exit(74);
    }
    /*
    * Tokenization loop: repeatedly call lexerNextToken to get the next token from the source code.
    * If the token is TOK_EOF or TOK_ERROR, break the loop.
    * If the token array is full, double its capacity and reallocate memory for it.
    * Print each token using token_print for debugging purposes.
    * After tokenization, create a Parser struct and call parse to process the tokens.
    * Finally, free all allocated memory for tokens and source code.
    */
    for (;;) {
        if (count == capacity) {
            /* Check for potential overflow before doubling capacity */
            if (capacity > (size_t)-1 / 2 / sizeof(*tokens)) {
                fprintf(stderr, "Too many tokens.\n");
                arena_reset(tokens);
                free(source);
                exit(74);
            }
            capacity *= 2;
            Token *expanded = arena_alloc(tokens, capacity * sizeof(*tokens));
            if (expanded == NULL) {
                fprintf(stderr, "Not enough memory.\n");
                arena_reset(tokens);
                free(source);
                exit(74);
            }
            tokens = expanded;
        }

        /* Get the next token from the lexer */
        tokens[count] = lexerNextToken(source, &line, &pos);
        token_print(&tokens[count]);
        count++;
        if (tokens[count - 1].type == TOK_EOF ||
            tokens[count - 1].type == TOK_ERROR) {
            break;
        }
    }

    /* Create a Parser struct and initialize it with the token array, current index, and token count. */
    Parser parser = {
        .token = tokens,
        .curr_ind = 0,
        .token_count = (int)count,
    };
    parse(&parser);

    for (size_t i = 0; i < count; i++) {
        token_free(&tokens[i]);
    }
    free(tokens);
    
    free(source);
    return 0;
}
