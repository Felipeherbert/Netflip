#include <stdio.h>
#include <stdlib.h>
#include "lexer.h"

char* read_file_content(const char* filename) {
    FILE* file = fopen(filename, "rb");
    if (!file) {
        perror("Error opening file");
        return NULL;
    }

    fseek(file, 0, SEEK_END);
    long length = ftell(file);
    fseek(file, 0, SEEK_SET);

    char* buffer = malloc(length + 1);
    if (!buffer) {
        perror("Memory allocation error");
        fclose(file);
        return NULL;
    }

    fread(buffer, 1, length, file);
    buffer[length] = '\0';

    fclose(file);
    return buffer;
}

int main(int argc, char** argv) {
    if (argc < 2) {
        fprintf(stderr, "Usage: %s <filename>\n", argv[0]);
        return 1;
    }

    char* source = read_file_content(argv[1]);
    if (!source) {
        return 1;
    }

    TokenList list = tokenize(source);
    print_tokens(list);

    free_token_list(&list);
    free(source);

    return 0;
}
