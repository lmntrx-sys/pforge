#include "common.h"
#include "Token.h"
#include "parser.h"

#include <stdlib.h>

// current token
static Token *peek(const Parser *parser) {
    if (parser->curr_ind >= parser->token_count) {
        return &parser->token[parser->curr_ind-1];
    }
    return &parser->token[parser->curr_ind];
}

// TOK_EOF found
static bool is_at_end(const Parser *parser) {
    return parser->token->type == TOK_EOF;
}

// produce next token
static Token advance(Parser *parser) {
    if (!is_at_end(parser)) {
        ++parser->curr_ind;
    }
    return parser->token[parser->curr_ind-1];
}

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
    int line = token->line;
    fprintf(stderr, "Wrong token %d", line);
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
static Token *expect_ordered_ident(Parser *parser) {

}

/* Satisfies the language rule
* field_definition  ::= type_spec IDENTIFIER ('=' value)? ';'
*type_spec         ::= base_type ('[' integer_literal ']')?
*base_type         ::= IDENTIFIER  (* e.g., u8, u16be, u32be, u16le *)
*/
static void field_def(Parser *parser) {

    // optional array bounds e.g [8]
    int array_size = 1;
    if (peek(parser).type == TOK_LBRACKET){
        advance(parser);
        Token size_tok = expect(parser, TOK_DEC_LIT);
        array_size = string_to_int(size_tok.value);
        expect(parser, TOK_RBRACKET);
    }

    // e.g proto_addr_len
    Token field_name = expect(parser, TOK_IDENT);

    if (peek(parser).type == TOK_EQUALS){
        advance(parser);
        Token token_value = advance(parser);
        store_field_value(field_name, token_value);
    }

    expect(parser, TOK_SEMICOLON);
}


static Token parse_packet_definition(const struct Parser parser) {
    expect(parser, TOK_PACKET);

    // Expect packet name identifier
    Token name_token = expect(parser, TOK_IDENT);
    initialize_new_packet_ast(name_token.value);

    expect(parser, TOK_LBRACE); // {

    // Parse field until closing bracket
    while (peek(parser).type != TOK_RBRACE && (!is_at_end(parser))) {
        parse_field_definition(parser);

    }
    expect(parser, TOK_RBRACE); // }
}


void parse(struct Parser parser) {
    while (!is_at_end(parser)) {
        parse_packet_definition(parser);
    }
}

