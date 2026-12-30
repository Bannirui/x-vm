#pragma once

#include "err.h"
#include "instruction.h"
#include "string_view.h"

#include <stddef.h>
#include <stdio.h>

#define VM_STACK_CAPACITY 1024
// vm接收的指令条数上限
#define VM_PROGRAM_CAPACITY 1024
#define VM_EXECUTION_LIMIT 64

typedef struct {
    // 操作数栈
    Word stack[VM_STACK_CAPACITY];
    Word stack_size;

    // 指令数组
    Inst program[VM_PROGRAM_CAPACITY];
    // 数组有多少个元素
    Word program_size;
    // 指令地址 也就是指令数组脚标
    Word ip;

    // 标识挂起状态
    int halt;
} VM;

Err vm_execute_inst(VM* vm);
void vm_dump_stack(FILE* stream, const VM* vm);
void vm_load_program_from_memory(VM* vm, Inst* program, size_t program_size);

/// @brief 从文件中加载程序指令
void vm_load_program_from_file(VM* vm, const char* file_path);

/// @param file_path 写到什么文件
/// @param program vm指令数组
/// @param program_size vm指令数组多少个指令
void vm_save_program_to_file(const char* file_path, Inst* program, size_t program_size);
size_t vm_translate_asm(String_View source, Inst* program, size_t program_capacity);