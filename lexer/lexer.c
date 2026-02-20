#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "lexer.h"

typedef struct {
    const char *source;
    int pos;
    int line;
    int col;
} LexerState;

static void skip_ignorables(LexerState *state);
static Token read_word(LexerState *state);
static Token read_number(LexerState *state);
static Token read_string(LexerState *state);
static Token read_operator_or_delimiter(LexerState *state);
static Token create_token(const char *type, char *value, int line, int col);
static void add_token(TokenList *list, Token token);

static const char *KEYWORDS[] = {
    "if", "else", "while", "for", "return", "int", "float", "void", "true", "false"
};
static const int KEYWORDS_COUNT = 10;

static int is_keyword(const char *word) {
    for (int i = 0; i < KEYWORDS_COUNT; i++) {
        if (strcmp(word, KEYWORDS[i]) == 0) {
            return 1;
        }
    }
    return 0;
}

TokenList tokenize(const char *source) {
    TokenList list = {NULL, 0, 10};
    list.data = malloc(sizeof(Token) * list.capacity);
    if (!list.data) {
        perror("Failed to allocate memory for TokenList");
        exit(1);
    }

    LexerState state = {source, 0, 1, 1};

    while (source[state.pos] != '\0') {
        skip_ignorables(&state);
        if (source[state.pos] == '\0') break;

        char c = source[state.pos];
        Token token;

        if (isalpha(c) || c == '_') {
            token = read_word(&state);
        } else if (isdigit(c)) {
            token = read_number(&state);
        } else if (c == '"') {
            token = read_string(&state);
        } else {
            token = read_operator_or_delimiter(&state);
        }

        add_token(&list, token);
    }

    char *eof_value = strdup("");
    if (!eof_value) {
        perror("Failed to allocate memory for EOF token");
        exit(1);
    }
    add_token(&list, create_token("EOF", eof_value, state.line, state.col));

    return list;
}

static void skip_ignorables(LexerState *state) {
    while (state->source[state->pos] != '\0') {
        char c = state->source[state->pos];
        if (isspace(c)) {
            if (c == '\n') {
                state->line++;
                state->col = 1;
            } else {
                state->col++;
            }
            state->pos++;
        } else if (c == '/' && state->source[state->pos + 1] == '/') {
            // Line comment
            while (state->source[state->pos] != '\0' && state->source[state->pos] != '\n') {
                state->pos++;
                state->col++;
            }
        } else if (c == '/' && state->source[state->pos + 1] == '*') {
            // Block comment
            int start_line = state->line;
            int start_col = state->col;
            state->pos += 2;
            state->col += 2;
            while (state->source[state->pos] != '\0' &&
                   !(state->source[state->pos] == '*' && state->source[state->pos + 1] == '/')) {
                if (state->source[state->pos] == '\n') {
                    state->line++;
                    state->col = 1;
                } else {
                    state->col++;
                }
                state->pos++;
            }
            if (state->source[state->pos] == '\0') {
                fprintf(stderr, "Lexical Error: Unterminated block comment at line %d, column %d\n", start_line, start_col);
                exit(1);
            }
            state->pos += 2;
            state->col += 2;
        } else {
            break;
        }
    }
}

static Token read_word(LexerState *state) {
    int start_pos = state->pos;
    int start_col = state->col;

    while (isalnum(state->source[state->pos]) || state->source[state->pos] == '_') {
        state->pos++;
        state->col++;
    }

    int len = state->pos - start_pos;
    char *value = malloc(len + 1);
    if (!value) {
        perror("Failed to allocate memory for word");
        exit(1);
    }
    strncpy(value, state->source + start_pos, len);
    value[len] = '\0';

    const char *type = is_keyword(value) ? "KEYWORD" : "IDENTIFIER";
    return create_token(type, value, state->line, start_col);
}

static Token read_number(LexerState *state) {
    int start_pos = state->pos;
    int start_col = state->col;
    int is_float = 0;

    while (isdigit(state->source[state->pos])) {
        state->pos++;
        state->col++;
    }

    if (state->source[state->pos] == '.') {
        is_float = 1;
        state->pos++;
        state->col++;
        if (!isdigit(state->source[state->pos])) {
            fprintf(stderr, "Lexical Error: Expected digit after '.' at line %d, column %d\n", state->line, state->col);
            exit(1);
        }
        while (isdigit(state->source[state->pos])) {
            state->pos++;
            state->col++;
        }
    }

    if (state->source[state->pos] == 'e' || state->source[state->pos] == 'E') {
        is_float = 1;
        state->pos++;
        state->col++;
        if (state->source[state->pos] == '+' || state->source[state->pos] == '-') {
            state->pos++;
            state->col++;
        }
        if (!isdigit(state->source[state->pos])) {
            fprintf(stderr, "Lexical Error: Expected digit in scientific notation at line %d, column %d\n", state->line, state->col);
            exit(1);
        }
        while (isdigit(state->source[state->pos])) {
            state->pos++;
            state->col++;
        }
    }

    int len = state->pos - start_pos;
    char *value = malloc(len + 1);
    if (!value) {
        perror("Failed to allocate memory for number");
        exit(1);
    }
    strncpy(value, state->source + start_pos, len);
    value[len] = '\0';

    return create_token(is_float ? "FLOAT" : "INTEGER", value, state->line, start_col);
}

static Token read_string(LexerState *state) {
    int start_line = state->line;
    int start_col = state->col;
    state->pos++; // skip "
    state->col++;

    int buffer_size = 100;
    char *value = malloc(buffer_size);
    if (!value) {
        perror("Failed to allocate memory for string");
        exit(1);
    }
    int len = 0;

    while (state->source[state->pos] != '\0' && state->source[state->pos] != '"') {
        if (state->source[state->pos] == '\n') {
            fprintf(stderr, "Lexical Error: Unterminated string at line %d, column %d\n", start_line, start_col);
            exit(1);
        }

        if (state->source[state->pos] == '\\') {
            state->pos++;
            state->col++;
            if (state->source[state->pos] == '"') value[len++] = '"';
            else if (state->source[state->pos] == '\\') value[len++] = '\\';
            else if (state->source[state->pos] == 'n') value[len++] = '\n';
            else if (state->source[state->pos] == 't') value[len++] = '\t';
            else value[len++] = state->source[state->pos];
        } else {
            value[len++] = state->source[state->pos];
        }

        state->pos++;
        state->col++;

        if (len >= buffer_size - 1) {
            buffer_size *= 2;
            char *new_value = realloc(value, buffer_size);
            if (!new_value) {
                free(value);
                perror("Failed to reallocate memory for string");
                exit(1);
            }
            value = new_value;
        }
    }

    if (state->source[state->pos] == '\0') {
        fprintf(stderr, "Lexical Error: Unterminated string at line %d, column %d\n", start_line, start_col);
        exit(1);
    }

    state->pos++; // skip "
    state->col++;
    value[len] = '\0';

    return create_token("STRING", value, start_line, start_col);
}

static Token read_operator_or_delimiter(LexerState *state) {
    char c = state->source[state->pos];
    int start_col = state->col;
    char *value = NULL;
    const char *type = "OPERATOR";

    // Check for double character operators
    char next = state->source[state->pos + 1];
    if ((c == '=' && next == '=') || (c == '!' && next == '=') ||
        (c == '<' && next == '=') || (c == '>' && next == '=') ||
        (c == '&' && next == '&') || (c == '|' && next == '|')) {
        value = malloc(3);
        if (!value) {
            perror("Failed to allocate memory for operator");
            exit(1);
        }
        value[0] = c;
        value[1] = next;
        value[2] = '\0';
        state->pos += 2;
        state->col += 2;
    } else if (strchr("=+-*/<>!&|", c)) {
        value = malloc(2);
        if (!value) {
            perror("Failed to allocate memory for operator");
            exit(1);
        }
        value[0] = c;
        value[1] = '\0';
        state->pos++;
        state->col++;
    } else if (strchr(";,(){}[]", c)) {
        value = malloc(2);
        if (!value) {
            perror("Failed to allocate memory for delimiter");
            exit(1);
        }
        value[0] = c;
        value[1] = '\0';
        type = "DELIMITER";
        state->pos++;
        state->col++;
    } else {
        fprintf(stderr, "Lexical Error: Unexpected character '%c' at line %d, column %d\n", c, state->line, state->col);
        exit(1);
    }

    return create_token(type, value, state->line, start_col);
}

static Token create_token(const char *type, char *value, int line, int col) {
    Token t;
    t.type = strdup(type);
    if (!t.type) {
        perror("Failed to allocate memory for token type");
        exit(1);
    }
    t.value = value;
    t.line = line;
    t.column = col;
    return t;
}

static void add_token(TokenList *list, Token token) {
    if (list->size >= list->capacity) {
        list->capacity *= 2;
        Token *new_data = realloc(list->data, sizeof(Token) * list->capacity);
        if (!new_data) {
            perror("Failed to reallocate memory for TokenList");
            exit(1);
        }
        list->data = new_data;
    }
    list->data[list->size++] = token;
}

void free_token_list(TokenList *list) {
    for (int i = 0; i < list->size; i++) {
        free(list->data[i].type);
        free(list->data[i].value);
    }
    free(list->data);
    list->data = NULL;
    list->size = 0;
    list->capacity = 0;
}

void print_tokens(TokenList list) {
    for (int i = 0; i < list.size; i++) {
        printf("(\"%s\", \"%s\", %d, %d)\n", list.data[i].type, list.data[i].value, list.data[i].line, list.data[i].column);
    }
}
