#include "vm.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>

VM vm = {0};

/// 字符串打印小写
static void print_lower(const char* s) {
    for (; *s; ++s) {
        putchar(tolower((unsigned char)*s));
    }
}

int main(int argc, char** argv) {
    if (argc < 2) {
        fprintf(stderr, "Usage: ./deasm <input.vm>\n");
        fprintf(stderr, "ERROR: expected input\n");
        exit(1);
    }
    const char* input_file_path = argv[1];
    vm_load_program_from_file(&vm, input_file_path);
    for (size_t i = 0; i < (size_t)vm.program_size; ++i) {
        const char* name = inst_type_as_cstr(vm.program[i].type);
        print_lower(name);
        if (inst_type_has_operand(vm.program[i].type)) {
            printf(" %ld", vm.program[i].operand);
        }
        putchar('\n');
    }

    return 0;
}
