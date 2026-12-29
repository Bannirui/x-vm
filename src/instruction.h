#pragma once

#include <stdint.h>

typedef int64_t Word;

// 列表宏
// X表示宏 对每条指令做什么
// 指令 指令名 是否需要操作数
#define INST_TYPES(X)         \
    X(INST_PUSH, "PUSH", 1)   \
    X(INST_PLUS, "PLUS", 0)   \
    X(INST_MINUS, "MINUS", 0) \
    X(INST_MULT, "MULT", 0)   \
    X(INST_DIV, "DIV", 0)     \
    X(INST_JMP, "JMP", 1)     \
    X(INST_HALT, "HALT", 0)

// 指令枚举
typedef enum {
#define X(id, name, has_op) id,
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