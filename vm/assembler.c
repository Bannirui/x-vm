#include "assembler.h"

#include "instruction.h"
#include "string_view.h"

#include <ctype.h>
#include <errno.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#define LABEL_CAPACITY 1024

// asm汇编码中的标签
typedef struct {
    // 标签的token
    String_View name;
    // 在删除所有注释 纯代码中的offset
    size_t addr;
} Label;

static void asm_set_error(Asm_Error* err, size_t line, const char* fmt, ...) {
    if (err == NULL) {
        return;
    }
    err->line = line;
    va_list args;
    va_start(args, fmt);
    vsnprintf(err->message, sizeof(err->message), fmt, args);
    va_end(args);
}

static void asm_clear_error(Asm_Error* err) {
    if (err != NULL) {
        err->line = 0;
        err->message[0] = '\0';
    }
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
/// @param rest 返回 指令部分
/// @return 1-标识代码行有标签
static int split_label(String_View line, String_View* label, String_View* rest) {
    // 扫行看看有没有标签
    size_t i = 0;
    while (i < line.count && line.data[i] != ':') {
        i++;
    }
    if (i >= line.count) {
        *label = (String_View){0};
        *rest = line;
        return 0;
    }
    *label = sv_trim((String_View){.data = line.data, .count = i});
    *rest = sv_trim((String_View){.data = line.data + i + 1, .count = line.count - i - 1});
    return 1;
}

/// @brief 标签数组中检索标签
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
/// @param inst_total 整个程序的指令总数
/// @param line_no 处理到的源码行
/// @param out 输出 虚拟机指令
/// @param err 输出 错误信息
/// @return ERR_OK-成功 否则返回错误码
static Err translate_line(String_View inst_line, const Label* labels, size_t label_count, size_t inst_total, size_t line_no, Inst* out, Asm_Error* err) {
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
        asm_set_error(err, line_no, "unknown instruction `%.*s`", (int)inst_name.count, inst_name.data);
        return ERR_INVALID_PROGRAM;
    }

    Inst ret = {.type = type, .operand = 0};
    if (inst_type_has_operand(type)) {
        // 指令类型需要操作数 继续解析asm源码的操作数 操作数可能是标签
        String_View operand_sv = sv_trim(inst_line);
        if (operand_sv.count == 0) {
            asm_set_error(err, line_no, "instruction `%s` requires an operand", inst_type_as_cstr(type));
            return ERR_INVALID_PROGRAM;
        }
        int is_jump = type == INST_JMP || type == INST_JMP_IF;
        if (is_jump) {
            // 跳转操作数是裸地址 不装箱
            size_t label_idx = find_label(labels, label_count, operand_sv);
            if (label_idx < label_count) {
                // jmp跳的标签
                size_t addr = labels[label_idx].addr;
                if (addr >= inst_total) {
                    asm_set_error(err, line_no, "jump target out of range");
                    return ERR_INVALID_PROGRAM;
                }
                ret.operand = (Value)addr;
            } else if (sv_is_integer(operand_sv)) {
                // jmp跳的地址
                int64_t addr;
                if (!sv_to_int64_checked(operand_sv, &addr)) {
                    asm_set_error(err, line_no, "integer out of range `%.*s`", (int)operand_sv.count, operand_sv.data);
                    return ERR_INVALID_PROGRAM;
                }
                if (addr < 0) {
                    asm_set_error(err, line_no, "jump target must be non-negative `%.*s`", (int)operand_sv.count, operand_sv.data);
                    return ERR_INVALID_PROGRAM;
                }
                if ((uint64_t)addr >= (uint64_t)inst_total) {
                    asm_set_error(err, line_no, "jump target out of range `%.*s`", (int)operand_sv.count, operand_sv.data);
                    return ERR_INVALID_PROGRAM;
                }
                ret.operand = (Value)(uint64_t)addr;
            } else {
                asm_set_error(err, line_no, "undefined label `%.*s`", (int)operand_sv.count, operand_sv.data);
                return ERR_INVALID_PROGRAM;
            }
        } else if (type == INST_PUSH) {
            // PUSH操作数是NaN-boxing的Value位模式
            double d;
            size_t label_idx = find_label(labels, label_count, operand_sv);
            if (sv_eq_ignore_case(operand_sv, cstr_as_string_view("true"))) {
                // 操作数是布尔值 true
                ret.operand = v_bool(true);
            } else if (sv_eq_ignore_case(operand_sv, cstr_as_string_view("false"))) {
                // 操作数是布尔值 false
                ret.operand = v_bool(false);
            } else if (sv_eq_ignore_case(operand_sv, cstr_as_string_view("null"))) {
                // 操作数是null
                ret.operand = v_null();
            } else if (sv_is_integer(operand_sv)) {
                // 操作数是整数
                int64_t iv;
                if (!sv_to_int64_checked(operand_sv, &iv)) {
                    asm_set_error(err, line_no, "integer out of range `%.*s`", (int)operand_sv.count, operand_sv.data);
                    return ERR_INVALID_PROGRAM;
                }
                if (iv < INT48_MIN || iv > INT48_MAX) {
                    asm_set_error(err, line_no, "integer out of 48-bit range `%.*s`", (int)operand_sv.count, operand_sv.data);
                    return ERR_INVALID_PROGRAM;
                }
                ret.operand = v_int(iv);
            } else if (label_idx < label_count) {
                // 操作数是标签 引用地址构造成整数
                if ((uint64_t)labels[label_idx].addr > (uint64_t)INT48_MAX) {
                    asm_set_error(err, line_no, "label address out of 48-bit range");
                    return ERR_INVALID_PROGRAM;
                }
                ret.operand = v_int((int64_t)labels[label_idx].addr);
            } else if (sv_to_double_checked(operand_sv, &d)) {
                // 操作数是浮点数
                ret.operand = v_double(d);
            } else {
                asm_set_error(err, line_no, "undefined label `%.*s`", (int)operand_sv.count, operand_sv.data);
                return ERR_INVALID_PROGRAM;
            }
        } else {
            // DUP等指令的操作数是裸整数或标签地址
            size_t label_idx = find_label(labels, label_count, operand_sv);
            if (sv_is_integer(operand_sv)) {
                int64_t iv;
                if (!sv_to_int64_checked(operand_sv, &iv)) {
                    asm_set_error(err, line_no, "integer out of range `%.*s`", (int)operand_sv.count, operand_sv.data);
                    return ERR_INVALID_PROGRAM;
                }
                if (iv < 0) {
                    asm_set_error(err, line_no, "operand must be non-negative `%.*s`", (int)operand_sv.count, operand_sv.data);
                    return ERR_INVALID_PROGRAM;
                }
                ret.operand = (Value)(uint64_t)iv;
            } else if (label_idx < label_count) {
                ret.operand = (Value)labels[label_idx].addr;
            } else {
                asm_set_error(err, line_no, "undefined label `%.*s`", (int)operand_sv.count, operand_sv.data);
                return ERR_INVALID_PROGRAM;
            }
        }
    }
    *out = ret;
    return ERR_OK;
}

Err asm_translate(String_View source, Inst* program, size_t program_capacity, size_t* program_size, Asm_Error* err) {
    asm_clear_error(err);
    if (program_size == NULL) {
        asm_set_error(err, 0, "program_size must not be NULL");
        return ERR_INVALID_PROGRAM;
    }
    *program_size = 0;
    if (program == NULL && program_capacity > 0) {
        asm_set_error(err, 0, "program must not be NULL");
        return ERR_INVALID_PROGRAM;
    }

    Label labels[LABEL_CAPACITY];
    size_t label_count = 0;
    size_t translated = 0;
    // 指令偏移 没有注释 没有label 纯代码中每个指令的offset
    size_t inst_count = 0;

    // 第一遍扫描asm源码 收集label标签及对应的指令地址
    {
        String_View lines = source;
        size_t line_no = 0;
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
                    asm_set_error(err, line_no, "invalid label name `%.*s`", (int)label.count, label.data);
                    return ERR_INVALID_PROGRAM;
                }
                if (find_label(labels, label_count, label) < label_count) {
                    // asm源码出现了标签重名情况
                    asm_set_error(err, line_no, "duplicate label `%.*s`", (int)label.count, label.data);
                    return ERR_INVALID_PROGRAM;
                }
                if (label_count >= LABEL_CAPACITY) {
                    asm_set_error(err, line_no, "too many labels (max %d)", LABEL_CAPACITY);
                    return ERR_PROGRAM_TOO_LARGE;
                }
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
            if (translated >= program_capacity) {
                asm_set_error(err, line_no, "program capacity exceeded");
                return ERR_PROGRAM_TOO_LARGE;
            }
            Inst inst;
            Err e = translate_line(rest, labels, label_count, inst_count, line_no, &inst, err);
            if (e != ERR_OK) {
                return e;
            }
            program[translated++] = inst;
        }
    }
    *program_size = translated;
    return ERR_OK;
}

Err asm_translate_file(const char* file_path, Inst* program, size_t program_capacity, size_t* program_size, Asm_Error* err) {
    asm_clear_error(err);
    if (file_path == NULL) {
        asm_set_error(err, 0, "file path must not be NULL");
        return ERR_IO;
    }
    String_View source = sv_slurp_file(file_path);
    if (source.data == NULL) {
        int saved_errno = errno;
        asm_set_error(err, 0, "could not read file '%s': %s", file_path, strerror(saved_errno));
        return ERR_IO;
    }
    Err result = asm_translate(source, program, program_capacity, program_size, err);
    // 释放sv_slurp_file申请的内存
    sv_free(source);
    return result;
}
