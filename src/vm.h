#pragma once

#include "err.h"
#include "instruction.h"

#include <stddef.h>
#include <stdio.h>

#define VM_STACK_CAPACITY 1024
#define VM_PROGRAM_CAPACITY 1024
#define VM_EXECUTION_LIMIT 64

typedef struct {
    // 操作数栈
    Word stack[VM_STACK_CAPACITY];
    Word stack_size;

    // 指令数组
    Inst program[VM_PROGRAM_CAPACITY];
    Word program_size;
    // 指令地址 也就是指令数组脚标
    Word ip;

    // 标识挂起状态
    int halt;
} VM;

Err vm_execute_inst(VM* vm);
void vm_dump_stack(FILE* stream, const VM* vm);
void vm_load_program_from_memory(VM* vm, Inst* program, size_t program_size);
