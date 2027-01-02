#pragma once

#include "value.h"

// 指令操作数的语义类型
typedef enum {
    // 不带操作数
    OPERAND_NONE = 0,
    // NaN-boxing值 PUSH
    OPERAND_VALUE,
    // 代码地址 JMP/JMP_IF
    OPERAND_JUMP_TARGET,
    // 距离栈顶的栈元素个数 DUP
    OPERAND_STACK_OFFSET,
    // 守卫 表示实际有多少种操作数类型
    OPERAND_COUNT
} Operand_Kind;

// 列表宏
// X表示宏 对每条指令做什么
// 指令代码(从0开始) 指令序列化(实际不分大小写) 指令操作数语义类型 指令描述
// 凡是涉及两个元素的操作 栈底|a b 都是a操作b的顺序 a-b a+b a*b a/b a>=b...
#define INST_TYPES(X)                                                     \
    X(INST_NOP, "nop", OPERAND_NONE, "空操作")                            \
    X(INST_PUSH, "push", OPERAND_VALUE, "元素入栈")                       \
    X(INST_PLUS, "plus", OPERAND_NONE, "操作数栈顶元素求和")              \
    X(INST_MINUS, "minus", OPERAND_NONE, "操作数栈顶元素求差")            \
    X(INST_MULT, "mult", OPERAND_NONE, "操作数栈顶元素乘积")              \
    X(INST_DIV, "div", OPERAND_NONE, "操作数栈顶元素求商")                \
    X(INST_JMP, "jmp", OPERAND_JUMP_TARGET, "指令跳转")                   \
    X(INST_JMP_IF, "jmp_if", OPERAND_JUMP_TARGET, "根据栈顶元素值 跳转")  \
    X(INST_EQ, "eq", OPERAND_NONE, "比较栈顶两个元素== 结果入栈")         \
    X(INST_GE, "ge", OPERAND_NONE, "比较栈顶两个元素>= 结果入栈")         \
    X(INST_LE, "le", OPERAND_NONE, "比较栈顶两个元素<= 结果入栈")         \
    X(INST_HALT, "halt", OPERAND_NONE, "停机")                            \
    X(INST_PRINT_DEBUG, "print_debug", OPERAND_NONE, "栈顶元素出栈 打印") \
    X(INST_DUP, "dup", OPERAND_STACK_OFFSET, "栈元素复制 指定栈顶偏移")   \
    X(INST_SWAP, "swap", OPERAND_NONE, "交换栈顶两个元素位置")            \
    X(INST_NOT, "not", OPERAND_NONE, "栈顶元素求非")

// 指令枚举
typedef enum {

#define X(id, name, operand_kind, desc) id,
    INST_TYPES(X)
#undef X
    // 最后插入一个守卫 它的编码代表了实际有多少条指令
    INST_COUNT
} Inst_Type;

typedef struct Inst {
    // 指令类型
    Inst_Type type;
    // 指令的操作数 不同的指令类型 编码方式不一样 裸数或者NaN Boxing 操作数类型见Operand_Kind枚举
    Value operand;
} Inst;

/// @return 指令的名称 push plus
const char* inst_type_as_cstr(Inst_Type type);

/// @brief 指令操作数的语义类型
/// @return 对应操作数类型 非法指令返回OPERAND_COUNT
Operand_Kind inst_type_operand_kind(Inst_Type type);

/// @brief 指令的作用描述
/// @return 对应指令描述 非法指令返回空字符串
const char* inst_type_desc(Inst_Type type);

typedef struct String_View String_View;
/// @brief 按名称查找指令类型 忽略大小写
/// @return 找到返回对应类型 未找到返回INST_COUNT
Inst_Type inst_type_from_sv_ignore_case(String_View name);