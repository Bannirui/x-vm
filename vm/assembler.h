/// 文本asm->vm指令

#pragma once

#include "err.h"

#include <stddef.h>

typedef struct String_View String_View;
typedef struct Inst Inst;

#define ASM_ERROR_MESSAGE_CAPACITY 256

typedef struct Asm_Error {
    // 0 表示非特定源码行错误（例如文件读取失败）
    size_t line;
    char message[ASM_ERROR_MESSAGE_CAPACITY];
} Asm_Error;

/// @brief 处理asm源码 支持注释和label标签
/// @param source asm源码文本
/// @param program 输出 指令数组
/// @param program_capacity 输出指令数组容量
/// @param program_size 输出 翻译出的指令条数
/// @param err 输出 错误信息 可为NULL
/// @return ERR_OK-成功 否则返回错误码
Err asm_translate(String_View source, Inst* program, size_t program_capacity, size_t* program_size, Asm_Error* err);

/// @brief 读取asm源码文件并翻译成vm指令
/// @param file_path asm源码文件路径
/// @param program 输出 指令数组
/// @param program_capacity 输出指令数组容量
/// @param program_size 输出 翻译出的指令条数
/// @param err 输出 错误信息 可为NULL
/// @return ERR_OK-成功 否则返回错误码
Err asm_translate_file(const char* file_path, Inst* program, size_t program_capacity, size_t* program_size,
                       Asm_Error* err);
