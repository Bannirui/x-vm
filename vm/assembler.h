/// 文本asm->vm指令

#pragma once

#include <stddef.h>

typedef struct String_View String_View;
typedef struct Inst Inst;

/// @brief 处理asm源码 支持注释和label标签
/// @param source asm源码文本
/// @param program 输出 指令数组
/// @param program_capacity 输出指令数组容量
/// @return 翻译出的指令条数
size_t asm_translate(String_View source, Inst* program, size_t program_capacity);

/// @brief 读取asm源码文件并翻译成vm指令
/// @param file_path asm源码文件路径
/// @param program 输出 指令数组
/// @param program_capacity 输出指令数组容量
/// @return 翻译出的指令条数
size_t asm_translate_file(const char* file_path, Inst* program, size_t program_capacity);
