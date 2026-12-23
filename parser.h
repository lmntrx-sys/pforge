#ifndef PFORGE_PARSER_H
#define PFORGE_PARSER_H
#include "Token.h"

typedef struct {
    Token* token;
    int curr_ind;
    int token_count;
} Parser;



#endif //PFORGE_PARSER_H
