#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>

#define ARRAY_SIZE(arr) (sizeof(arr) / sizeof((arr)[0]))
#define VM_STACK_CAPACITY 1024
#define VM_PROGRAM_CAPACITY 1024
#define VM_EXECUTION_LIMIT 64
typedef int64_t Word;

typedef enum {
    ERR_OK = 0,
    ERR_STACK_OVERFLOW,
    ERR_STACK_UNDERFLOW,
    ERR_ILLEGAL_INST,
    ERR_ILLEGAL_INST_ACCESS,
    ERR_DIV_BY_ZERO,
} Err;

const char* err_as_cstr(Err trap) {
    switch (trap) {
        case ERR_OK:
            return "ERR_OK";
        case ERR_STACK_OVERFLOW:
            return "ERR_STACK_OVERFLOW";
        case ERR_STACK_UNDERFLOW:
            return "ERR_STACK_UNDERFLOW";
        case ERR_ILLEGAL_INST:
            return "ERR_ILLEGAL_INST";
        case ERR_ILLEGAL_INST_ACCESS:
            return "ERR_ILLEGAL_INST_ACCESS";
        case ERR_DIV_BY_ZERO:
            return "ERR_DIV_BY_ZERO";
        default:
            assert(0 && "trap_as_cstr: Unreachable");
    }
}

// 列表宏
// X表示宏 对每条指令做什么
// 指令 指令名 是否需要操作数
#define INST_TYPES(X)         \
    X(INST_PUSH, "PUSH", 1)   \
    X(INST_PLUS, "PLUS", 0)   \
    X(INST_MINUS, "MINUS", 0) \
    X(INST_MULT, "MULT", 0)   \
    X(INST_DIV, "DIV", 0)     \
    X(INST_JMP, "JMP", 1)     \
    X(INST_HALT, "HALT", 0)

// 指令枚举
typedef enum {
#define X(id, name, has_op) id,
    INST_TYPES(X)
#undef X
    // 最后插入一个守卫 它的编码代表了实际有多少条指令
    INST_COUNT
} Inst_Type;

// 指令序列化
const char* inst_type_as_cstr(Inst_Type type) {
    static const char* const names[INST_COUNT] = {
#define X(id, name, has_op) [id] = name,
        INST_TYPES(X)
#undef X
    };
    if ((unsigned)type >= INST_COUNT || names[type] == NULL) {
        return "UNKNOWN";
    }
    return names[type];
}

typedef struct {
    Inst_Type type;
    Word operand;
} Inst;

typedef struct {
    // 存放指令
    Word stack[VM_STACK_CAPACITY];
    Word stack_size;

    Inst program[VM_PROGRAM_CAPACITY];
    Word program_size;
    // 指令地址 也就是栈中的数组脚标
    Word ip;

    // 标识挂起状态
    int halt;
} VM;

// 指令handler
typedef Err (*Inst_Handler) (VM*, Inst);

// 前置声明每条指令的handler
#define X(id, name, has_op) static Err exec_##id(VM* vm, Inst inst);
INST_TYPES(X)
#undef X

// 指令分发数组
static const Inst_Handler handlers[INST_COUNT] = {
#define X(id, name, has_op) [id] = exec_##id,
    INST_TYPES(X)
#undef X
};

Err vm_execute_inst(VM* vm) {
    if (vm->ip <0 || vm->ip >= vm->program_size) {
        return ERR_ILLEGAL_INST;
    }
    Inst inst = vm->program[vm->ip];
    if ((unsigned)inst.type >= INST_COUNT) {
        return ERR_ILLEGAL_INST;
    }
    return handlers[inst.type](vm, inst);
}

static Err exec_INST_PUSH(VM* vm, Inst inst) {
    if (vm->stack_size >= VM_STACK_CAPACITY) {
        return ERR_STACK_OVERFLOW;
    }
    vm->stack[vm->stack_size++] = inst.operand;
    vm->ip++;
    return ERR_OK;
}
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
    (void)inst;
    vm->ip = inst.operand;
    return ERR_OK;
}
static Err exec_INST_HALT(VM* vm, Inst inst) {
    (void)inst;
    vm->halt = 1;
    return ERR_OK;
}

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
    assert(program_size < VM_PROGRAM_CAPACITY);
    memcpy(vm->program, program, sizeof(program[0]) * program_size);
    vm->program_size = program_size;
}

VM vm = {
    .stack_size = 0,
    .ip = 0,
    .halt = 0,
};

Inst program[] = {
    {.type = INST_PUSH, .operand = 0},
    {.type = INST_PUSH, .operand = 1},
    {.type = INST_PLUS},
    {.type = INST_JMP, .operand = 1},
};

int main(void) { 
    vm_load_program_from_memory(&vm, program, ARRAY_SIZE(program));
    vm_dump_stack(stdout, &vm);
    for (int i = 0; i < VM_EXECUTION_LIMIT && !vm.halt; ++i) {
        Err err = vm_execute_inst(&vm);
        vm_dump_stack(stdout, &vm);
        if (err != ERR_OK) {
            fprintf(stderr, "Error: %s\n", err_as_cstr(err));
            exit(1);
        }
    }

    return 0; 
}
