#include "vm.h"

#include <stdio.h>
#include <stdlib.h>

VM vm = {0};

int main(int argc, char** argv) {
    if (argc < 2) {
        fprintf(stderr, "Usage: ./deasm <input.vm>\n");
        exit(1);
    }
    const char* input_file_path = argv[1];
    vm_load_program_from_file(&vm, input_file_path);
    for (size_t i = 0; i < (size_t)vm.program_size; ++i) {
        const char* name = inst_type_as_cstr(vm.program[i].type);
        if (inst_type_has_operand(vm.program[i].type)) {
            printf("%s %ld\n", name, vm.program[i].operand);
        } else {
            printf("%s\n", name);
        }
    }

    return 0;
}
