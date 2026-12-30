#include "vm.h"

#include <stdlib.h>

// 数组有多少个元素
#define ARRAY_SIZE(arr) (sizeof(arr) / sizeof((arr)[0]))

VM vm = {0};

Inst program[] = {
    {.type = INST_PUSH, .operand = 0},
    {.type = INST_PUSH, .operand = 1},
    {.type = INST_DUP, .operand = 1},
    {.type = INST_DUP, .operand = 1},
    {.type = INST_PLUS},
    {.type = INST_JMP, .operand = 2},
};

char* source_code = 
"push 0\n"
"push 1\n"
"dup 1\n"
"dup 1\n"
"plus\n"
"jmp 2"
;

int main(void) {
    // vm_save_program_to_file("fib.vm", program, ARRAY_SIZE(program));

    // vm_load_program_from_memory(&vm, program, ARRAY_SIZE(program));
    // vm_load_program_from_file(&vm, "./fib.vm");

    vm.program_size = vm_translate_asm(cstr_as_string_view(source_code), vm.program, VM_PROGRAM_CAPACITY);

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
