#include "vm.h"

#include "string_view.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <errno.h>
#include <stdlib.h>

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

/// @param line 一行汇编代码字符串 在中间位置可能存在注释
/// @return 虚拟机指令
Inst vm_translate_line(String_View line) {
    line = sv_trim_left(line);
    // 指令名
    String_View inst_name = sv_chop_by_delim(&line, ' ');
    // 根据指令名找到对应枚举
    Inst_Type type = INST_COUNT;
    for (int i = 0; i < INST_COUNT; ++i) {
        if (sv_eq_ignore_case(inst_name, cstr_as_string_view(inst_type_as_cstr(i)))) {
            type = (Inst_Type)i;
            break;
        }
    }
    if (type == INST_COUNT) {
        fprintf(stderr, "ERROR: unknown instruction `%.*s`\n", (int)inst_name.count, inst_name.data);
        exit(1);
    }

    Inst ret = {.type = type, .operand = 0};
    if (inst_type_has_operand(type)) {
        // 指令需要操作数 注释可能在代码行 #后面的不要
        String_View operand_sv = sv_trim(sv_chop_by_delim(&line, '#'));
        if (operand_sv.count == 0) {
            fprintf(stderr, "ERROR: instruction `%s` requires an operand\n", inst_type_as_cstr(type));
            exit(1);
        }
        ret.operand = sv_to_int(operand_sv);
    }
    return ret;
}

/// @brief 处理asm源码 注释
/// @param source 源码字符串
/// @param program 指令数组
/// @param program_capacity 虚拟机能接收的指令条数上限
/// @return 多少条指令
size_t vm_translate_asm(String_View source, Inst* program, size_t program_capacity) {
    size_t program_size = 0;
    while (source.count > 0) {
        assert(program_size < program_capacity);
        // 删除每一行首尾空格 整行注释可能顶格也可能在中间位置
        String_View line = sv_trim_left(sv_chop_by_delim(&source, '\n'));
        // asm源码整行注释不处理
        if (line.count > 0 && *line.data != '#') {
            program[program_size++] = vm_translate_line(line);
        }
    }
    return program_size;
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