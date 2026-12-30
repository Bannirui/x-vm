#pragma once

#include <stdint.h>

typedef int64_t Word;

// 列表宏
// X表示宏 对每条指令做什么
#define INST_TYPES(X)                  \
    X(INST_NOP, "NOP")                 \
    X(INST_PUSH, "PUSH")               \
    X(INST_PLUS, "PLUS")               \
    X(INST_MINUS, "MINUS")             \
    X(INST_MULT, "MULT")               \
    X(INST_DIV, "DIV")                 \
    X(INST_JMP, "JMP")                 \
    X(INST_JMP_IF, "JMP_IF")           \
    X(INST_EQ, "EQ")                   \
    X(INST_HALT, "HALT")               \
    X(INST_PRINT_DEBUG, "PRINT_DEBUG") \
    X(INST_DUP, "DUP")

// 指令枚举
typedef enum {
#define X(id, name) id,
    INST_TYPES(X)
#undef X
    // 最后插入一个守卫 它的编码代表了实际有多少条指令
    INST_COUNT
} Inst_Type;

typedef struct {
    Inst_Type type;
    Word operand;
} Inst;

const char* inst_type_as_cstr(Inst_Type type);