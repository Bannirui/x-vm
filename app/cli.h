#pragma once

#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <stdlib.h>

typedef struct Cli_Args {
    int argc;
    char** argv;
} Cli_Args;

static inline void cli_args_init(Cli_Args* args, int argc, char** argv) {
    args->argc = argc;
    args->argv = argv;
}

static inline const char* cli_args_next(Cli_Args* args) {
    if (args->argc <= 0) {
        return NULL;
    }
    args->argc--;
    return *args->argv++;
}

/// @brief 解析十进制整数 要求完整消费且不溢出
/// @return 1-成功 0-失败
static inline int cli_parse_int(const char* s, int* out) {
    if (s == NULL || s[0] == '\0' || isspace((unsigned char)s[0])) {
        return 0;
    }
    errno = 0;
    char* end = NULL;
    long value = strtol(s, &end, 10);
    if (errno == ERANGE || end == s || *end != '\0') {
        return 0;
    }
    if (value < INT_MIN || value > INT_MAX) {
        return 0;
    }
    *out = (int)value;
    return 1;
}
