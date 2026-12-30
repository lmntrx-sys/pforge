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

/*
 * arena intitializer allocates a memory chunk of size (first alloc):
 * 16 x sizeof(Token) = 16 x 32 = 512 bytes
 * Here is a memory layout of the arena:
 * +-------------------+-------------------+-------------------+
 * | Token 0           | Token 1           | Token 2           | 
 * | type: TOK_IDENT    | type: TOK_DEC_LIT  | type: TOK_STRING_LIT | 
 * | value.string: "foo"| value.number: 42 | value.string: "hello" |
 * | line: 1           | line: 2           | line: 3           |
 * |                   |                   |                   |                   
 * +-------------------+-------------------+-------------------+
*/

int main() {
    char* source = readFile("test.pf");
    if (source == NULL) return 1;

    
    return 0;
}
