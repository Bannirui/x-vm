#pragma once

// 列表宏
#define ERR_TYPES(X)                                  \
    X(ERR_OK, "OK")                                   \
    X(ERR_STACK_OVERFLOW, "STACK OVERFLOW")           \
    X(ERR_STACK_UNDERFLOW, "STACK UNDERFLOW")         \
    X(ERR_ILLEGAL_INST, "ILLEGAL INST")               \
    X(ERR_ILLEGAL_INST_ACCESS, "ILLEGAL INST ACCESS") \
    X(ERR_ILLEGAL_OPERAND, "ILLEGAL OPERAND")         \
    X(ERR_DIV_BY_ZERO, "DIV BY ZERO")                 \
    X(ERR_TYPE_ERROR, "TYPE ERROR")

typedef enum {
#define X(id, name) id,
    ERR_TYPES(X)
#undef X
    ERR_COUNT
} Err;

const char* err_as_cstr(Err trap);