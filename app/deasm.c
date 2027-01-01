#include "instruction.h"
#include "vm.h"

#include <assert.h>
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>

#define argv_shift(arr, arr_sz) (assert(arr_sz > 0), --arr_sz, *arr++)

void print_usage(FILE* stream, const char* program_name) {
    fprintf(stream, "Usage: %s <input.vm>\n", program_name);
}

/// 字符串打印小写
static void print_lower(const char* s) {
    for (; *s; ++s) {
        putchar(tolower((unsigned char)*s));
    }
}

VM vm;

int main(int argc, char** argv) {
    vm_init(&vm);
    char* program_name = argv_shift(argv, argc);
    if (argc == 0) {
        print_usage(stderr, program_name);
        fprintf(stderr, "ERROR: expected input\n");
        exit(1);
    }

    const char* input_file_path = argv_shift(argv, argc);

    Err err = vm_load_program_from_file(&vm, input_file_path);
    if (err != ERR_OK) {
        fprintf(stderr, "ERROR: Could not load '%s': %s\n", input_file_path, err_as_cstr(err));
        return 1;
    }
    for (size_t i = 0; i < (size_t)vm.program_size; ++i) {
        const char* name = inst_type_as_cstr(vm.program[i].type);
        print_lower(name);
        if (inst_type_has_operand(vm.program[i].type)) {
            if (vm.program[i].type == INST_PUSH) {
                putchar(' ');
                value_print(stdout, vm.program[i].operand);
            } else {
                printf(" %llu", (unsigned long long)vm.program[i].operand);
            }
        }
        putchar('\n');
    }

    return 0;
}
