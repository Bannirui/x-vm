#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>

#define VM_STACK_CAPACITY 1024

typedef enum {
    ERR_OK = 0,
    ERR_STACK_OVERFLOW,
    ERR_STACK_UNDERFLOW,
    ERR_ILLEGAL_INST,
} Err;

const char* trap_as_cstr(Err trap) {
    switch (trap) {
        case ERR_OK:
            return "ERR_OK";
        case ERR_STACK_OVERFLOW:
            return "ERR_STACK_OVERFLOW";
        case ERR_STACK_UNDERFLOW:
            return "ERR_STACK_UNDERFLOW";
        case ERR_ILLEGAL_INST:
            return "ERR_ILLEGAL_INST";
        default:
            assert(0 && "trap_as_cstr: Unreachable");
            break;
    }
}

typedef int64_t Word;

typedef struct {
    Word stack[VM_STACK_CAPACITY];
    size_t stack_size;
} VM;

typedef enum {
    INST_PUSH,
    INST_PLUS
} Inst_Type;

typedef struct {
    Inst_Type type;
    Word operand;
} Inst;

#define MAKE_INST_PUSH(value) {.type = INST_PUSH, .operand = (value)}
#define MAKE_INST_PLUS {.type = INST_PLUS}

Err vm_execute_inst(VM* vm, Inst inst) {
    switch (inst.type) {
        case INST_PUSH:
            if (vm->stack_size >= VM_STACK_CAPACITY) {
                return ERR_STACK_OVERFLOW;
            }
            vm->stack[vm->stack_size++] = inst.operand;
            break;
        case INST_PLUS:
            if (vm->stack_size < 2) {
                return ERR_STACK_UNDERFLOW;
            }
            vm->stack[vm->stack_size - 2] += vm->stack[vm->stack_size - 1];
            vm->stack_size -= 1;
            break;
        default:
            return ERR_ILLEGAL_INST;           
    }
    return ERR_OK;
}

void vm_dump(FILE* stream, const VM* vm) {
    fprintf(stream, "Stack:\n");
    if (vm->stack_size == 0) {
        fprintf(stream, "  [empty]\n");
        return;
    }
    for (size_t i = 0; i < vm->stack_size; ++i) {
        fprintf(stream, "  %ld\n", vm->stack[i]);
    }
}

#define ARRAY_SIZE(arr) (sizeof(arr) / sizeof((arr)[0]))

VM vm = {0};

Inst program[] = {
    MAKE_INST_PUSH(69),
    MAKE_INST_PUSH(420),
    MAKE_INST_PLUS,
};

int main(void) { 
    vm_dump(stdout, &vm);
    for (size_t i = 0; i < ARRAY_SIZE(program); ++i) {
        Err trap = vm_execute_inst(&vm, program[i]);
        if (trap != ERR_OK) {
            fprintf(stderr, "Error: %s\n", trap_as_cstr(trap));
            vm_dump(stderr, &vm);
            exit(1);
        }
    }
    vm_dump(stdout, &vm);

    return 0; 
}
