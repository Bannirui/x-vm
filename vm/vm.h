#pragma once

#include "err.h"
#include "instruction.h"

#include <stddef.h>
#include <stdio.h>

#define VM_STACK_CAPACITY 1024
// vm接收的指令条数上限
#define VM_PROGRAM_CAPACITY 1024

typedef struct VM {
    // 操作数栈
    Value stack[VM_STACK_CAPACITY];
    uint64_t stack_size;

    // 指令数组
    Inst program[VM_PROGRAM_CAPACITY];
    // 数组有多少个元素
    uint64_t program_size;
    // 指令地址 也就是指令数组脚标
    uint64_t ip;

    // 标识挂起状态
    int halt;
} VM;

/// @brief 初始化VM到干净状态
void vm_init(VM* vm);

/// @brief 重置执行状态(清空操作数栈、ip、halt) 保留已加载程序
void vm_reset(VM* vm);

/// @brief 执行单条指令
Err vm_execute_inst(VM* vm);

/// @brief 执行整个程序
/// @param limit 限制程序的规模 也就是整个程序执行指令条数的上限 <0表示没有限制
Err vm_execute_program(VM* vm, int limit);

void vm_dump_stack(FILE* stream, const VM* vm);

/// @brief 内存上机器码->vm 加载成功后重置执行状态
Err vm_load_program_from_memory(VM* vm, const Inst* program, size_t program_size);

/// @brief 二进制机器码->vm机器码 加载成功后重置执行状态
Err vm_load_program_from_file(VM* vm, const char* file_path);
/// @brief vm机器码->二进制机器码
Err vm_save_program_to_file(const VM* vm, const char* file_path);