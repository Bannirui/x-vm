/// 指令的具体实现

#include "vm.h"

#include <stdio.h>

#define INT64_MUL_SAFE 3037000499LL

// nop占位指令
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
        result = v_int_or_double(v_as_int(a) + v_as_int(b));
    } else {
        double da, db;
        if (!value_to_number(a, &da) || !value_to_number(b, &db)) {
            return ERR_TYPE_ERROR;
        }
        result = v_double(da + db);
    }
    vm->stack[vm->stack_size - 2] = result;
    vm->stack_size--;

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
        result = v_int_or_double(v_as_int(a) - v_as_int(b));
    } else {
        double da, db;
        if (!value_to_number(a, &da) || !value_to_number(b, &db)) {
            return ERR_TYPE_ERROR;
        }
        result = v_double(da - db);
    }
    vm->stack[vm->stack_size - 2] = result;
    vm->stack_size--;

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
        if (ia >= -INT64_MUL_SAFE && ia <= INT64_MUL_SAFE && ib >= -INT64_MUL_SAFE && ib <= INT64_MUL_SAFE) {
            result = v_int_or_double(ia * ib);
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
    vm->stack_size--;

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
        result = v_int_or_double(ia / ib);
    } else {
        double da, db;
        if (!value_to_number(a, &da) || !value_to_number(b, &db)) {
            return ERR_TYPE_ERROR;
        }
        // 浮点除零遵循IEEE 754得到inf或NaN
        result = v_double(da / db);
    }
    vm->stack[vm->stack_size - 2] = result;
    vm->stack_size--;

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
    if (inst.operand >= vm->program_size) {
        return ERR_ILLEGAL_INST_ACCESS;
    }
    Value cond = vm->stack[vm->stack_size - 1];
    // 操作数栈pop
    vm->stack_size -= 1;
    if (value_truthy(cond)) {
        // 操作数栈顶真 进行跳转
        vm->ip = inst.operand;
    } else {
        // 不跳转 顺序执行
        vm->ip++;
    }
    return ERR_OK;
}

/// @brief 比较操作数栈顶两个元素 == 比较结果放到栈上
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
    vm->stack_size--;

    vm->ip++;
    return ERR_OK;
}

/// @brief 对栈顶两个数值做比较 结果放到栈上
/// @param cmp比较函数 参数顺序为a b 对应栈底方向a 栈顶方向b
static Err exec_cmp_number(VM* vm, Inst inst, int (*cmp)(double, double)) {
    (void)inst;
    if (vm->stack_size < 2) {
        return ERR_STACK_UNDERFLOW;
    }
    Value a = vm->stack[vm->stack_size - 2];
    Value b = vm->stack[vm->stack_size - 1];
    if (!value_is_number(a) || !value_is_number(b)) {
        return ERR_TYPE_ERROR;
    }
    double da, db;
    value_to_number(a, &da);
    value_to_number(b, &db);
    vm->stack[vm->stack_size - 2] = v_bool(cmp(da, db));
    vm->stack_size--;

    vm->ip++;
    return ERR_OK;
}

static int cmp_ge(double a, double b) {
    return a >= b;
}

static int cmp_le(double a, double b) {
    return a <= b;
}

/// @brief 比较操作数栈顶两个元素 >= 比较结果放到栈上
static Err exec_INST_GE(VM* vm, Inst inst) {
    return exec_cmp_number(vm, inst, cmp_ge);
}

/// @brief 比较操作数栈顶两个元素 <= 比较结果放到栈上
static Err exec_INST_LE(VM* vm, Inst inst) {
    return exec_cmp_number(vm, inst, cmp_le);
}

/// @brief 停机
static Err exec_INST_HALT(VM* vm, Inst inst) {
    (void)inst;
    vm->halt = 1;
    return ERR_OK;
}

/// @brief 消费栈顶 观察栈 会将栈顶元素pop出来观察
static Err exec_INST_PRINT_DEBUG(VM* vm, Inst inst) {
    (void)inst;
    if (vm->stack_size < 1) {
        return ERR_STACK_UNDERFLOW;
    }
    Value v = vm->stack[vm->stack_size - 1];
    value_print(stdout, v);
    putchar('\n');
    vm->stack_size--;

    vm->ip++;
    return ERR_OK;
}

/// @brief 复制操作数栈里面指定位置的元素到栈顶
/// @param inst 距离栈顶多远的元素复制到栈顶
/// 栈底 [a b c d e f]
/// 现在栈顶是在f 指定复制距离=1 就是把e复制
/// [a b c d e f e]
static Err exec_INST_DUP(VM* vm, Inst inst) {
    // dup指令操作数是裸数 距离栈顶多远
    uint64_t offset = inst.operand;
    if (offset >= vm->stack_size) {
        return ERR_STACK_UNDERFLOW;
    }
    if (vm->stack_size >= VM_STACK_CAPACITY) {
        return ERR_STACK_OVERFLOW;
    }
    // 元素复制到栈顶
    vm->stack[vm->stack_size] = vm->stack[vm->stack_size - 1 - offset];
    vm->stack_size++;

    vm->ip++;
    return ERR_OK;
}

/// @brief 交换操作数栈顶两个元素
static Err exec_INST_SWAP(VM* vm, Inst inst) {
    (void)inst;
    if (vm->stack_size < 2) {
        return ERR_STACK_UNDERFLOW;
    }
    Value tmp = vm->stack[vm->stack_size - 1];
    vm->stack[vm->stack_size - 1] = vm->stack[vm->stack_size - 2];
    vm->stack[vm->stack_size - 2] = tmp;

    vm->ip++;
    return ERR_OK;
}

static Err exec_INST_NOT(VM* vm, Inst inst) {
    (void)inst;
    if (vm->stack_size < 1) {
        return ERR_STACK_UNDERFLOW;
    }
    Value v = vm->stack[vm->stack_size - 1];
    vm->stack[vm->stack_size - 1] = v_bool(!value_truthy(v));

    vm->ip++;
    return ERR_OK;
}

/// @brief 执行指令寄存器指向的程序指令
Err vm_execute_inst(VM* vm) {
    if (vm->ip >= vm->program_size) {
        return ERR_ILLEGAL_INST_ACCESS;
    }
    Inst inst = vm->program[vm->ip];
    if ((unsigned)inst.type >= INST_COUNT) {
        return ERR_ILLEGAL_INST;
    }
    switch (inst.type) {
#define X(id, name, operand_kind, desc) \
    case id:                            \
        return exec_##id(vm, inst);
        INST_TYPES(X)
#undef X
        case INST_COUNT:
            return ERR_ILLEGAL_INST;
    }
    return ERR_ILLEGAL_INST;
}
