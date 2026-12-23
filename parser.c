#include "common.h"
#include "Token.h"
#include "parser.h"
#include <math.h>
#include "ref_table.h"
#include <stdlib.h>
#include <string.h>

// current token
static Token *peek(const Parser *parser) {
    if (parser->curr_ind >= parser->token_count) {
        return &parser->token[parser->curr_ind-1];
    }
    return &parser->token[parser->curr_ind];
}

// TOK_EOF found
static bool is_at_end(const Parser *parser) {
    return peek(parser)->type == TOK_EOF;
}

// produce next token
static Token advance(Parser *parser) {
    if (!is_at_end(parser)) {
        ++parser->curr_ind;
    }
    return parser->token[parser->curr_ind-1];
}

// error handling: provides line and approximate area
static void parser_error(const Token *token, const char *message) {
    fprintf(stderr, "\033[1;31merror:\033[0m%s\n", message);
    fprintf(stderr, "-->at line %d, column %d\n",
            token->line, token->column);
    exit(EXIT_FAILURE);
}

// lexical rules
static Token expect(Parser *parser, const TokenType expected_token) {
    const Token *token = peek(parser);
    if (token->type == expected_token) {
        return advance(parser);
    }
    parser_error(token, "unexpected token: ");
    exit(1);
}

/*
 * reference the table in ref_table.h which even provides the
 * C types for the emiters.
 */
static Type_ref_entry* find_type_def(const TokenType type_name) {

    for (int i = 0; i < TYPE_TABLE_SIZE; i++) {
        if (type_table[i].type_name ==  type_name) {
            return &type_table[i];
        }
    }
    return NULL;
}

/*
 * expect the order of identifiers as specified in the reference table
 * (ref_table.c).
 * follows the wireshark dump style
 */
static Token expect_ordered_ident(Parser *parser, int *seq_index) {
    Token *token = peek(parser);

    if (token->type != TOK_IDENT) {
        expect(parser, TOK_IDENT);
        exit(EXIT_FAILURE);
    }

    if (*seq_index < EXPECTED_IDENT_COUNT) {
        const char *expected_name = EXPECTED_IDENT_ORDER[*seq_index];
        if (strcmp(token->value.string, expected_name) != 0) {
            fprintf(stderr,
                    "error: unexpected identifier '%s' at line %d, col %d; "
                    "expected '%s' next in sequence\n",
                    token->value.string, token->line, token->column, expected_name);
            exit(EXIT_FAILURE);
        }
        (*seq_index)++;
    }
    return advance(parser);
}

/* Satisfies the language rule
* field_definition  ::= type_spec IDENTIFIER ('=' value)? ';'
* type_spec         ::= base_type ('[' integer_literal ']')?
* base_type         ::= IDENTIFIER  (* e.g., u8, u16be, u32be, u16le *)
*/
static void field_def(Parser *parser) {

    static int seq_index = 0;

    if (parser->token->type == TOK_U8) {
        find_type_def(parser->token->type);
    } else if ( parser->token->type == TOK_U16BE) {
        find_type_def(parser->token->type);
    } else if (parser->token->type == TOK_U16LE) {
        find_type_def(parser->token->type);
    } else if (parser->token->type == TOK_U32LE) {
        find_type_def(parser->token->type);
    } else if (parser->token->type == TOK_U32BE) {
        find_type_def(parser->token->type);
    } else {
        parser_error(parser->token, "Unexpected identifier: ");
        exit(1);
    }

    /*type_spec ::= base_type ('[' integer_literal ']')?*/
    uint64_t array_size = 1;
    if (peek(parser)->type == TOK_LBRACKET) {     /*[*/
        advance(parser);
        const Token token_size = expect(parser, TOK_DEC_LIT); /* e.g 6*/
        array_size = token_size.value.number;
        expect(parser, TOK_RBRACKET);     /*]*/
    }

    expect_ordered_ident(parser, &seq_index); /*identifier*/

    /* expect the value assignment if it exists */
    if (peek(parser)->type == TOK_EQUALS) {
        advance(parser); /*=*/
        Token *value_token = peek(parser);
        if (value_token->type == TOK_DEC_LIT || value_token->type == TOK_HEX_LIT) {
            advance(parser);
        } else if (value_token->type == TOK_STRING_LIT) {
            advance(parser);
        } else if (value_token->type == TOK_MAC_LIT) {
            advance(parser);
        } else if (value_token->type == TOK_IP_LIT) {
            advance(parser);
        } else {
            parser_error(value_token, "Unexpected value type: ");
            exit(1);
        }
    }
}

static void parse(Parser *parser) {
    while (!is_at_end(parser)) {
        field_def(parser);
    }
}

