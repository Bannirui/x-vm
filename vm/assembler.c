#include "assembler.h"

#include "instruction.h"
#include "string_view.h"

#include <assert.h>
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>

#define LABEL_CAPACITY 1024

// asm汇编码中的标签
typedef struct {
    // 标签的token
    String_View name;
    // 在删除所有注释 纯代码中的offset
    size_t addr;
} Label;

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
/// @param line_no 处理到的源码行
/// @param inst_total 整个程序的指令总数
/// @return 虚拟机指令
static Inst translate_line(String_View inst_line, const Label* labels, size_t label_count, size_t inst_total, size_t line_no) {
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
        if (is_jump) {
            // 跳转操作数是裸地址 不装箱
            size_t label_idx = find_label(labels, label_count, operand_sv);
            if (label_idx < label_count) {
                // jmp跳的标签
                size_t addr = labels[label_idx].addr;
                if (addr >= inst_total) {
                    fprintf(stderr, "ERROR: line %zu: jump target out of range\n", line_no);
                    exit(1);
                }
                ret.operand = (Value)addr;
            } else if (sv_is_integer(operand_sv)) {
                // jmp跳的地址
                int64_t addr;
                if (!sv_to_int64_checked(operand_sv, &addr)) {
                    fprintf(stderr, "ERROR: line %zu: integer out of range `%.*s`\n", line_no, (int)operand_sv.count, operand_sv.data);
                    exit(1);
                }
                if (addr < 0) {
                    fprintf(stderr, "ERROR: line %zu: jump target must be non-negative `%.*s`\n", line_no, (int)operand_sv.count, operand_sv.data);
                    exit(1);
                }
                if ((uint64_t)addr >= (uint64_t)inst_total) {
                    fprintf(stderr, "ERROR: line %zu: jump target out of range `%.*s`\n", line_no, (int)operand_sv.count, operand_sv.data);
                    exit(1);
                }
                ret.operand = (Value)(uint64_t)addr;
            } else {
                fprintf(stderr, "ERROR: line %zu: undefined label `%.*s`\n", line_no, (int)operand_sv.count, operand_sv.data);
                exit(1);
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
                    fprintf(stderr, "ERROR: line %zu: integer out of range `%.*s`\n", line_no, (int)operand_sv.count, operand_sv.data);
                    exit(1);
                }
                if (iv < INT48_MIN || iv > INT48_MAX) {
                    fprintf(stderr, "ERROR: line %zu: integer out of 48-bit range `%.*s`\n", line_no, (int)operand_sv.count, operand_sv.data);
                    exit(1);
                }
                ret.operand = v_int(iv);
            } else if (label_idx < label_count) {
                // 操作数是标签 引用地址构造成整数
                if ((uint64_t)labels[label_idx].addr > (uint64_t)INT48_MAX) {
                    fprintf(stderr, "ERROR: line %zu: label address out of 48-bit range\n", line_no);
                    exit(1);
                }
                ret.operand = v_int((int64_t)labels[label_idx].addr);
            } else if (sv_to_double_checked(operand_sv, &d)) {
                // 操作数是浮点数
                ret.operand = v_double(d);
            } else {
                fprintf(stderr, "ERROR: line %zu: undefined label `%.*s`\n", line_no, (int)operand_sv.count, operand_sv.data);
                exit(1);
            }
        } else {
            // DUP等指令的操作数是裸整数或标签地址
            size_t label_idx = find_label(labels, label_count, operand_sv);
            if (sv_is_integer(operand_sv)) {
                int64_t iv;
                if (!sv_to_int64_checked(operand_sv, &iv)) {
                    fprintf(stderr, "ERROR: line %zu: integer out of range `%.*s`\n", line_no, (int)operand_sv.count, operand_sv.data);
                    exit(1);
                }
                if (iv < 0) {
                    fprintf(stderr, "ERROR: line %zu: operand must be non-negative `%.*s`\n", line_no, (int)operand_sv.count, operand_sv.data);
                    exit(1);
                }
                ret.operand = (Value)(uint64_t)iv;
            } else if (label_idx < label_count) {
                ret.operand = (Value)labels[label_idx].addr;
            } else {
                fprintf(stderr, "ERROR: line %zu: undefined label `%.*s`\n", line_no, (int)operand_sv.count, operand_sv.data);
                exit(1);
            }
        }
    }
    return ret;
}

size_t asm_translate(String_View source, Inst* program, size_t program_capacity) {
    Label labels[LABEL_CAPACITY];
    size_t label_count = 0;
    size_t program_size = 0;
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
            if (program_size >= program_capacity) {
                fprintf(stderr, "ERROR: line %zu: program capacity exceeded\n", line_no);
                exit(1);
            }
            program[program_size++] = translate_line(rest, labels, label_count, inst_count, line_no);
        }
    }
    return program_size;
}

size_t asm_translate_file(const char* file_path, Inst* program, size_t program_capacity) {
    String_View source = sv_slurp_file(file_path);
    return asm_translate(source, program, program_capacity);
}
