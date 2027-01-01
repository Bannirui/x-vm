#include "vm.h"

#include "string_view.h"

#include <assert.h>
#include <ctype.h>
#include <stdio.h>
#include <string.h>
#include <errno.h>
#include <stdlib.h>

#define LABEL_CAPACITY 1024

// asm汇编码中的标签
typedef struct {
    // 标签的token
    String_View name;
    // 在删除所有注释 纯代码中的offset
    size_t addr;
} Label;

void vm_dump_stack(FILE* stream, const VM* vm) {
    fprintf(stream, "Stack:\n");
    if (vm->stack_size == 0) {
        fprintf(stream, "  [empty]\n");
        return;
    }
    for (Word i = 0; i < vm->stack_size; ++i) {
        fprintf(stream, "  %ld\n", vm->stack[i]);
    }
}

void vm_load_program_from_memory(VM* vm, Inst* program, size_t program_size) {
    assert(program_size <= VM_PROGRAM_CAPACITY);
    memcpy(vm->program, program, sizeof(program[0]) * program_size);
    vm->program_size = program_size;
}

void vm_load_program_from_file(VM* vm, const char* file_path) {
    FILE* f = fopen(file_path, "rb");
    if (f == NULL) {
        fprintf(stderr, "ERROR: Could not open file: '%s': %s\n", file_path, strerror(errno));
        exit(1);
    }
    if (fseek(f, 0, SEEK_END) < 0) {
        goto read_fatal;
    }
    long m = ftell(f);
    if (m < 0) {
        goto read_fatal;
    }
    assert(m % sizeof(vm->program[0]) == 0);
    assert((size_t)m <= VM_PROGRAM_CAPACITY * sizeof(vm->program[0]));
    if (fseek(f, 0, SEEK_SET) < 0) {
        goto read_fatal;
    }
    vm->program_size = fread(vm->program, sizeof(vm->program[0]), m / sizeof(vm->program[0]), f);
    if (ferror(f)) {
        goto read_fatal;
    }
    fclose(f);
    return;

read_fatal: {
    int err = errno;
    fclose(f);
    fprintf(stderr, "ERROR: Could not read file: '%s': %s\n", file_path, strerror(err));
    exit(1);
}
}

void vm_save_program_to_file(const VM* vm, const char* file_path) {
    FILE* f = fopen(file_path, "wb");
    if (f == NULL) {
        fprintf(stderr, "ERROR: Could not open file: '%s': %s\n", file_path, strerror(errno));
        exit(1);
    }
    fwrite(vm->program, sizeof(vm->program[0]), vm->program_size, f);
    if (ferror(f)) {
        fprintf(stderr, "ERROR: Could not write to file: '%s': %s\n", file_path, strerror(errno));
        exit(1);
    }
    fclose(f);
}

// asm代码中注释部分剥掉
static String_View line_strip_comment(String_View line) {
    return sv_trim(sv_chop_by_delim(&line, '#'));
}

/// @brief 校验asm汇编码中标签格式必须是字母 数字 下划线
static int label_name_is_valid(String_View name) {
    if (name.count == 0) {
        return 0;
    }
    for (size_t i = 0; i < name.count; ++i) {
        if (!isalnum((unsigned char)name.data[i]) && name.data[i] != '_') {
            return 0;
        }
    }
    return 1;
}

/// @param line asm原始代码行
/// @param label 返回 标签部分
/// @param inst 返回 指令部分
/// @return 1-标识代码行有标签
static int split_label(String_View line, String_View* label, String_View* inst) {
    // 扫行看看有没有标签
    size_t i = 0;
    while (i < line.count && line.data[i] != ':') {
        i++;
    }
    if (i >= line.count) {
        *label = (String_View){0};
        *inst = line;
        return 0;
    }
    *label = sv_trim((String_View){.data = line.data, .count = i});
    *inst = sv_trim((String_View){.data = line.data + i + 1, .count = line.count - i - 1});
    return 1;
}

/// @param labels 标签数组
/// @param label_count 标签数组缓存了多少个标签 
/// @param name 标签
/// @return 标签在数组中的脚标 也可以用来判定标签出现同名情况
static size_t find_label(const Label* labels, size_t label_count, String_View name) {
    for (size_t i = 0; i < label_count; ++i) {
        if (sv_eq(labels[i].name, name)) {
            return i;
        }
    }
    return label_count;
}


/// @param inst_line 一行汇编代码字符串 没有了标签token 没有注释 纯代码
/// @param labels 整个asm源码中的标签表
/// @param label_count 标签表大小
/// @param line_no 处理到的源码行
/// @return 虚拟机指令
static Inst vm_translate_line(String_View inst_line, const Label* labels, size_t label_count, size_t line_no) {
    inst_line = sv_trim_left(inst_line);
    // 指令名
    String_View inst_name = sv_chop_by_delim(&inst_line, ' ');
    // 根据指令名找到对应枚举
    Inst_Type type = INST_COUNT;
    for (int i = 0; i < INST_COUNT; ++i) {
        if (sv_eq_ignore_case(inst_name, cstr_as_string_view(inst_type_as_cstr(i)))) {
            type = (Inst_Type)i;
            break;
        }
    }
    if (type == INST_COUNT) {
        fprintf(stderr, "ERROR: line %zu: unknown instruction `%.*s`\n", line_no, (int)inst_name.count, inst_name.data);
        exit(1);
    }

    Inst ret = {.type = type, .operand = 0};
    if (inst_type_has_operand(type)) {
        // 指令类型需要操作数 继续解析asm源码的操作数 操作数可能是标签
        String_View operand_sv = sv_trim(inst_line);
        if (operand_sv.count == 0) {
            fprintf(stderr, "ERROR: line %zu: instruction `%s` requires an operand\n", line_no, inst_type_as_cstr(type));
            exit(1);
        }
        int is_jump = type == INST_JMP || type == INST_JMP_IF;
        size_t label_idx = find_label(labels, label_count, operand_sv);
        if (label_idx < label_count && (is_jump || !sv_is_decimal(operand_sv))) {
            // 跳转指令优先按标签解析 避免纯数字标签被当成地址
            ret.operand = (Word)labels[label_idx].addr;
        } else if (sv_is_decimal(operand_sv)) {
            ret.operand = sv_to_int(operand_sv);
        } else {
            fprintf(stderr, "ERROR: line %zu: undefined label `%.*s`\n", line_no, (int)operand_sv.count, operand_sv.data);
            exit(1);
        }
    }
    return ret;
}

/// @brief 处理asm源码 支持注释和label标签
void vm_translate_asm(VM* vm, String_View source) {
    Label labels[LABEL_CAPACITY];
    size_t label_count = 0;

    // 第一遍扫描asm源码 收集label标签及对应的指令地址
    {
        String_View lines = source;
        size_t line_no = 0;
        // 指令偏移 没有注释 没有label 纯代码中每个指令的offset
        size_t inst_count = 0;
        while (lines.count > 0) {
            line_no++;
            // 纯代码 删除了注释
            String_View line = line_strip_comment(sv_chop_by_delim(&lines, '\n'));
            if (line.count == 0) {
                // asm源码整行都是注释
                continue;
            }
            // 标签token 指令部分
            // case1 标签单独成行label:
            // case2 标签+指令 label: push 2
            String_View label, inst;
            if (split_label(line, &label, &inst)) {
                // 代码行有标签
                if (!label_name_is_valid(label)) {
                    fprintf(stderr, "ERROR: line %zu: invalid label name `%.*s`\n", line_no, (int)label.count, label.data);
                    exit(1);
                }
                if (find_label(labels, label_count, label) < label_count) {
                    // asm源码出现了标签重名情况
                    fprintf(stderr, "ERROR: line %zu: duplicate label `%.*s`\n", line_no, (int)label.count, label.data);
                    exit(1);
                }
                assert(label_count < LABEL_CAPACITY);
                labels[label_count].name = label;
                labels[label_count].addr = inst_count;
                label_count++;
            }
            if (inst.count > 0) {
                // 指令位置更新
                inst_count++;
            }
        }
    }

    // 第二遍扫描asm源码 翻译指令并解析label操作数
    {
        String_View lines = source;
        // 源码行号 包括注释部分的行号
        size_t line_no = 0;
        while (lines.count > 0) {
            line_no++;
            // 纯代码 删除了注释
            String_View line = line_strip_comment(sv_chop_by_delim(&lines, '\n'));
            if (line.count == 0) {
                continue;
            }
            String_View label, rest;
            split_label(line, &label, &rest);
            if (rest.count == 0) {
                continue;
            }
            assert(vm->program_size < VM_PROGRAM_CAPACITY);
            vm->program[vm->program_size++] = vm_translate_line(rest, labels, label_count, line_no);
        }
    }
}

// 指令handler
typedef Err (*Inst_Handler)(VM*, Inst);

// 前置声明每条指令的handler
#define X(id, name, has_operand) static Err exec_##id(VM* vm, Inst inst);
INST_TYPES(X)
#undef X

// 指令分发数组
static const Inst_Handler handlers[INST_COUNT] = {
#define X(id, name, has_operand) [id] = exec_##id,
    INST_TYPES(X)
#undef X
};

Err vm_execute_inst(VM* vm) {
    if (vm->ip < 0 || vm->ip >= vm->program_size) {
        return ERR_ILLEGAL_INST;
    }
    Inst inst = vm->program[vm->ip];
    if ((unsigned)inst.type >= INST_COUNT) {
        return ERR_ILLEGAL_INST;
    }
    return handlers[inst.type](vm, inst);
}

Err vm_execute_program(VM* vm, int limit) {
    while (limit != 0 && !vm->halt) {
        Err err = vm_execute_inst(vm);
        if (err != ERR_OK) {
            return err;
        }
        if (limit > 0) {
            --limit;
        }
    }
    return ERR_OK;
}

static Err exec_INST_NOP(VM* vm, Inst inst) {
    (void)inst;
    vm->ip++;
    return ERR_OK;
}

/// @brief 操作数入栈
static Err exec_INST_PUSH(VM* vm, Inst inst) {
    if (vm->stack_size >= VM_STACK_CAPACITY) {
        return ERR_STACK_OVERFLOW;
    }
    vm->stack[vm->stack_size++] = inst.operand;
    vm->ip++;
    return ERR_OK;
}

/// @brief 两个操作数求和
static Err exec_INST_PLUS(VM* vm, Inst inst) {
    (void)inst;
    if (vm->stack_size < 2) {
        return ERR_STACK_UNDERFLOW;
    }
    vm->stack[vm->stack_size - 2] += vm->stack[vm->stack_size - 1];
    vm->stack_size -= 1;
    vm->ip++;
    return ERR_OK;
}

/// @brief 两个操作数求差
static Err exec_INST_MINUS(VM* vm, Inst inst) {
    (void)inst;
    if (vm->stack_size < 2) {
        return ERR_STACK_UNDERFLOW;
    }
    vm->stack[vm->stack_size - 2] -= vm->stack[vm->stack_size - 1];
    vm->stack_size -= 1;
    vm->ip++;
    return ERR_OK;
}

/// @brief 两个操作数相乘
static Err exec_INST_MULT(VM* vm, Inst inst) {
    (void)inst;
    if (vm->stack_size < 2) {
        return ERR_STACK_UNDERFLOW;
    }
    vm->stack[vm->stack_size - 2] *= vm->stack[vm->stack_size - 1];
    vm->stack_size -= 1;
    vm->ip++;
    return ERR_OK;
}

/// @brief 两个操作数相除
static Err exec_INST_DIV(VM* vm, Inst inst) {
    (void)inst;
    if (vm->stack_size < 2) {
        return ERR_STACK_UNDERFLOW;
    }
    if (vm->stack[vm->stack_size - 1] == 0) {
        return ERR_DIV_BY_ZERO;
    }
    vm->stack[vm->stack_size - 2] /= vm->stack[vm->stack_size - 1];
    vm->stack_size -= 1;
    vm->ip++;
    return ERR_OK;
}

static Err exec_INST_JMP(VM* vm, Inst inst) {
    // 跳到指令数组中哪个指令
    vm->ip = inst.operand;
    return ERR_OK;
}

/// @brief cmp的结果缓存在了操作数栈 看栈顶的真假值决定下一条指定地址
static Err exec_INST_JMP_IF(VM* vm, Inst inst) {
    if (vm->stack_size < 1) {
        return ERR_STACK_UNDERFLOW;
    }
    if (vm->stack[vm->stack_size - 1]) {
        // 操作数栈顶真 进行跳转
        vm->stack_size -= 1;
        vm->ip = inst.operand;
    } else {
        // 不跳转 顺序执行
        vm->ip += 1;
    }
    return ERR_OK;
}

/// @brief 比较操作数栈顶两个元素 比较结果放到栈上
static Err exec_INST_EQ(VM* vm, Inst inst) {
    (void)inst;
    if (vm->stack_size < 2) {
        return ERR_STACK_UNDERFLOW;
    }
    vm->stack[vm->stack_size - 2] = vm->stack[vm->stack_size - 1] == vm->stack[vm->stack_size - 2];
    vm->stack_size -= 1;
    vm->ip++;
    return ERR_OK;
}

/// @brief 停机
static Err exec_INST_HALT(VM* vm, Inst inst) {
    (void)inst;
    vm->halt = 1;
    return ERR_OK;
}

static Err exec_INST_PRINT_DEBUG(VM* vm, Inst inst) {
    (void)inst;
    if (vm->stack_size < 1) {
        return ERR_STACK_UNDERFLOW;
    }
    printf("%ld\n", vm->stack[vm->stack_size - 1]);
    vm->stack_size -= 1;
    vm->ip += 1;
    return ERR_OK;
}

/// @brief 复制操作数栈里面指定位置的元素到栈顶
/// @param inst 距离栈顶多远的元素复制到栈顶
/// 栈底 [a b c d e f]
/// 现在栈顶是在f 指定复制距离=1 就是把e复制
/// [a b c d e f e]
static Err exec_INST_DUP(VM* vm, Inst inst) {
    if (vm->stack_size >= VM_STACK_CAPACITY) {
        return ERR_STACK_OVERFLOW;
    }
    if (vm->stack_size - inst.operand <= 0) {
        return ERR_STACK_UNDERFLOW;
    }
    if (inst.operand < 0) {
        return ERR_ILLEGAL_OPERAND;
    }
    // 元素复制到栈顶
    vm->stack[vm->stack_size] = vm->stack[vm->stack_size - 1 - inst.operand];
    vm->stack_size++;
    vm->ip++;
    return ERR_OK;
}