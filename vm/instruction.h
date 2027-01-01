#pragma once

#include "ds/string_view.h"
#include "value.h"

// 列表宏
// X表示宏 对每条指令做什么
// 指令代码(从0开始) 指令序列化(实际不分大小写) 指令需不需要操作数
#define INST_TYPES(X)                       \
    X(INST_NOP, "nop", 0)                   \
    X(INST_PUSH, "push", 1)                 \
    X(INST_PLUS, "plus", 0)                 \
    X(INST_MINUS, "minus", 0)               \
    X(INST_MULT, "mult", 0)                 \
    X(INST_DIV, "div", 0)                   \
    X(INST_JMP, "jmp", 1)                   \
    X(INST_JMP_IF, "jmp_if", 1)             \
    X(INST_EQ, "eq", 0)                     \
    X(INST_HALT, "halt", 0)                 \
    X(INST_PRINT_DEBUG, "print_debug", 0)   \
    X(INST_DUP, "dup", 1)

// 指令枚举
typedef enum {
#define X(id, name, has_operand) id,
    INST_TYPES(X)
#undef X
    // 最后插入一个守卫 它的编码代表了实际有多少条指令
    INST_COUNT
} Inst_Type;

typedef struct Inst {
    Inst_Type type;
    // PUSH指令 Value的位模式
    // JMP/JMP_IF指令 标签或目标地址 不装箱 
    // DUP指令 标签或者偏移距离 不装箱
    Value operand;
} Inst;

const char* inst_type_as_cstr(Inst_Type type);
int inst_type_has_operand(Inst_Type type);

/// @brief 按名称忽略大小写查找指令类型
/// @return 找到返回对应类型 未找到返回 INST_COUNT
Inst_Type inst_type_from_sv_ignore_case(String_View name);