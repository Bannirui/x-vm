#pragma once

// 列表宏
#define ERR_TYPES(X)                                  \
    X(ERR_OK, "ok")                                   \
    X(ERR_STACK_OVERFLOW, "stack overflow")           \
    X(ERR_STACK_UNDERFLOW, "stack underflow")         \
    X(ERR_ILLEGAL_INST, "illegal inst")               \
    X(ERR_ILLEGAL_INST_ACCESS, "illegal inst access") \
    X(ERR_ILLEGAL_OPERAND, "illegal operand")         \
    X(ERR_DIV_BY_ZERO, "div by zero")                 \
    X(ERR_TYPE_ERROR, "type error")                   \
    X(ERR_IO, "io error")                             \
    X(ERR_PROGRAM_TOO_LARGE, "program too large")     \
    X(ERR_INVALID_PROGRAM, "invalid program")         \
    X(ERR_OUT_OF_MEMORY, "out of memory")

typedef enum {
#define X(id, name) id,
    ERR_TYPES(X)
#undef X
    ERR_COUNT
} Err;

const char* err_as_cstr(Err trap);