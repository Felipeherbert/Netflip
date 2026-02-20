#ifndef LEXER_H
#define LEXER_H

typedef struct {
    char *type;
    char *value;
    int line;
    int column;
} Token;

typedef struct {
    Token *data;
    int size;
    int capacity;
} TokenList;

TokenList tokenize(const char *source);
void free_token_list(TokenList *list);
void print_tokens(TokenList list);

#endif
