/// An interpreter for vm, load vm instruction and execute

#include "vm.h"

#include <stdlib.h>

VM vm = {0};

int main(int argc, char** argv) {
    if (argc < 2) {
        fprintf(stderr, "Usage: ./vmi <input.vm>\n");
        fprintf(stderr, "ERROR: expected input \n");
        exit(1);
    }
    const char* input_file_path = argv[1];
    vm_load_program_from_file(&vm, input_file_path);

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
