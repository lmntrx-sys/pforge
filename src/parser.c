#include "common.h"
#include "Token.h"
#include "parser.h"
#include "ref_table.h"
#include <stdlib.h>
#include <string.h>

/*
 * in its current state, the parser is a recursive descent parser that
 * parses the tokens produced by the lexer into an AST.
 * The parser is designed to be simple and easy to understand, but it is not
 * very efficient yet.
 * It currently does not handle errors gracefully, and it does not return 
 * AST nodes, but rather just prints errors and exits the program.
 * 
*/

// current token
static Token *peek(const Parser *parser) {
    if (parser == NULL || parser->token == NULL || parser->token_count <= 0) {
        return NULL;
    }
    if (parser->curr_ind < 0) {
        return &parser->token[0];
    }
    if (parser->curr_ind >= parser->token_count) {
        return &parser->token[parser->token_count - 1];
    }
    return &parser->token[parser->curr_ind];
}

// TOK_EOF found
static bool is_at_end(const Parser *parser) {
    const Token *token = peek(parser);
    return token == NULL || token->type == TOK_EOF;
}

// produce next token
static Token advance(Parser *parser) {
    const Token *token = peek(parser);
    if (token != NULL && token->type != TOK_EOF &&
        parser->curr_ind < parser->token_count) {
        ++parser->curr_ind;
    }
    if (parser->curr_ind > 0) {
        return parser->token[parser->curr_ind - 1];
    }
    return (Token){0};
}

// error handling: provides appropriate line and approximate area
static void parser_error(const Token *token, const char *message, const char *token_arg) {
    if (token_arg == NULL) {
        /* fallback to token */
        token_arg = token->value.string;
    }
    fprintf(stderr, "\033[1;31merror:\033[0m%s\n", message);
    if (token != NULL) {
        fprintf(stderr, "-->at line %d\n", token->line);
    } else {
        fprintf(stderr, "-->before parsing begins\n");
    }
    exit(EXIT_FAILURE);
}

// lexical rules
static Token expect(Parser *parser, const TokenType expected_token) {
    const Token *token = peek(parser);
    if (token->type == expected_token) {
        return advance(parser);
    }
    parser_error(token, "unexpected token: expected %s", token->value.string);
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
                    "error: unexpected identifier '%s' at line %d; "
                    "expected '%s' next in sequence\n",
                    token->value.string, token->line, expected_name);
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
void field_def(Parser *parser) {

    static int seq_index = 0;

    if (peek(parser)->type == TOK_U8) {
        find_type_def(advance(parser).type);
    } else if ( peek(parser)->type == TOK_U16BE) {
        find_type_def(advance(parser).type);
    } else if (peek(parser)->type == TOK_U16LE) {
        find_type_def(advance(parser).type);
    } else if (peek(parser)->type == TOK_U32LE) {
        find_type_def(advance(parser).type);
    } else if (peek(parser)->type == TOK_U32BE) {
        find_type_def(advance(parser).type);
    } else {
        parser_error(peek(parser), "Unexpected identifier expected: %s", peek(parser)->value.string);
        exit(1);
    }

    /*type_spec ::= base_type ('[' integer_literal ']')?*/
    if (peek(parser)->type == TOK_LBRACKET) {     /*[*/
        advance(parser);
        expect(parser, TOK_DEC_LIT); /* e.g 6*/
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
            parser_error(value_token, "Unexpected value type expected: %s", value_token->value.string);
            exit(1);
        }
    }

    expect(parser, TOK_SEMICOLON); /*;*/
}

void parse(Parser *parser) {
    while (!is_at_end(parser)) {
        if (peek(parser)->type == TOK_PACKET){
            advance(parser);/*packet*/
            expect(parser, TOK_IDENT); /* packet name */
            expect(parser, TOK_LBRACE);

            while (peek(parser)->type != TOK_RBRACE && !is_at_end(parser)){
                field_def(parser);
            }

            expect(parser, TOK_RBRACE);
        } else {
            parser_error(peek(parser), "Expected 'packet' keyword: ", NULL);
            exit(EXIT_FAILURE);
        }
    }


}

