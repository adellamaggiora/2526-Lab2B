#ifndef CLI_PARSER_H
#define CLI_PARSER_H

typedef struct cli_args {
    int threads;
    int hash_size;
    int nmutex;
    const char *graph_path;
    const char *operations_path;
} cli_args;

cli_args parse_cli_args(int argc, char *argv[]);

#endif
