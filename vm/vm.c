#include "vm.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <errno.h>
#include <stdlib.h>

#define INT64_MUL_SAFE 3037000499LL

static void vm_dump_stack_value(FILE* stream, Value v) {
    value_print(stream, v);
}

void vm_dump_stack(FILE* stream, const VM* vm) {
    fprintf(stream, "Stack:\n");
    if (vm->stack_size == 0) {
        fprintf(stream, "  [empty]\n");
        return;
    }
    for (uint64_t i = 0; i < vm->stack_size; ++i) {
        fprintf(stream, "  ");
        vm_dump_stack_value(stream, vm->stack[i]);
        fputc('\n', stream);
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
    if (vm->ip >= vm->program_size) {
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

// 数值提取：int/double -> double，其他类型返回 0
static int value_to_number(Value v, double* out) {
    if (v_is_double(v)) {
        *out = v_as_double(v);
        return 1;
    }
    if (v_is_int(v)) {
        *out = (double)v_as_int(v);
        return 1;
    }
    return 0;
}

static int value_is_number(Value v) {
    return v_is_double(v) || v_is_int(v);
}

// 真值判断
static int value_truthy(Value v) {
    if (v_is_double(v)) {
        double d = v_as_double(v);
        return d != 0.0 && d == d; // NaN 为假
    }
    if (v_is_int(v)) {
        return v_as_int(v) != 0;
    }
    if (v_is_bool(v)) {
        return v_as_bool(v);
    }
    if (v_is_null(v)) {
        return 0;
    }
    if (v_is_ptr(v)) {
        return v_as_ptr(v) != NULL;
    }
    return 0;
}

// 整数结果超出 48 位可表示范围时自动提升为 double
static Value box_int_or_double(int64_t r) {
    if (r >= INT48_MIN && r <= INT48_MAX) {
        return v_int(r);
    }
    return v_double((double)r);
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
    Value a = vm->stack[vm->stack_size - 2];
    Value b = vm->stack[vm->stack_size - 1];
    Value result;
    if (v_is_int(a) && v_is_int(b)) {
        result = box_int_or_double(v_as_int(a) + v_as_int(b));
    } else {
        double da, db;
        if (!value_to_number(a, &da) || !value_to_number(b, &db)) {
            return ERR_TYPE_ERROR;
        }
        result = v_double(da + db);
    }
    vm->stack[vm->stack_size - 2] = result;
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
    Value a = vm->stack[vm->stack_size - 2];
    Value b = vm->stack[vm->stack_size - 1];
    Value result;
    if (v_is_int(a) && v_is_int(b)) {
        result = box_int_or_double(v_as_int(a) - v_as_int(b));
    } else {
        double da, db;
        if (!value_to_number(a, &da) || !value_to_number(b, &db)) {
            return ERR_TYPE_ERROR;
        }
        result = v_double(da - db);
    }
    vm->stack[vm->stack_size - 2] = result;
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
    Value a = vm->stack[vm->stack_size - 2];
    Value b = vm->stack[vm->stack_size - 1];
    Value result;
    if (v_is_int(a) && v_is_int(b)) {
        int64_t ia = v_as_int(a);
        int64_t ib = v_as_int(b);
        if (ia >= -INT64_MUL_SAFE && ia <= INT64_MUL_SAFE &&
            ib >= -INT64_MUL_SAFE && ib <= INT64_MUL_SAFE) {
            result = box_int_or_double(ia * ib);
        } else {
            result = v_double((double)ia * (double)ib);
        }
    } else {
        double da, db;
        if (!value_to_number(a, &da) || !value_to_number(b, &db)) {
            return ERR_TYPE_ERROR;
        }
        result = v_double(da * db);
    }
    vm->stack[vm->stack_size - 2] = result;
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
    Value a = vm->stack[vm->stack_size - 2];
    Value b = vm->stack[vm->stack_size - 1];
    Value result;
    if (v_is_int(a) && v_is_int(b)) {
        int64_t ia = v_as_int(a);
        int64_t ib = v_as_int(b);
        if (ib == 0) {
            return ERR_DIV_BY_ZERO;
        }
        result = box_int_or_double(ia / ib);
    } else {
        double da, db;
        if (!value_to_number(a, &da) || !value_to_number(b, &db)) {
            return ERR_TYPE_ERROR;
        }
        // 浮点除零遵循 IEEE 754：得到 inf 或 NaN
        result = v_double(da / db);
    }
    vm->stack[vm->stack_size - 2] = result;
    vm->stack_size -= 1;
    vm->ip++;
    return ERR_OK;
}

static Err exec_INST_JMP(VM* vm, Inst inst) {
    // 跳到指令数组中哪个指令 operand为裸目标地址 与program_size同为无符号 单次比较即完成越界检查
    if (inst.operand >= vm->program_size) {
        return ERR_ILLEGAL_INST_ACCESS;
    }
    vm->ip = inst.operand;
    return ERR_OK;
}

/// @brief cmp的结果缓存在了操作数栈 看栈顶的真假值决定下一条指定地址
static Err exec_INST_JMP_IF(VM* vm, Inst inst) {
    if (vm->stack_size < 1) {
        return ERR_STACK_UNDERFLOW;
    }
    if (value_truthy(vm->stack[vm->stack_size - 1])) {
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
    Value a = vm->stack[vm->stack_size - 2];
    Value b = vm->stack[vm->stack_size - 1];
    int eq;
    if (value_is_number(a) && value_is_number(b)) {
        double da, db;
        value_to_number(a, &da);
        value_to_number(b, &db);
        eq = (da == db);
    } else {
        eq = (a == b);
    }
    vm->stack[vm->stack_size - 2] = v_bool(eq);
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
    Value v = vm->stack[vm->stack_size - 1];
    value_print(stdout, v);
    putchar('\n');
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
    uint64_t offset = inst.operand;
    if (offset >= vm->stack_size) {
        return ERR_STACK_UNDERFLOW;
    }
    // 元素复制到栈顶
    vm->stack[vm->stack_size] = vm->stack[vm->stack_size - 1 - offset];
    vm->stack_size++;
    vm->ip++;
    return ERR_OK;
}
