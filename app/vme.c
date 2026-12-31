/// An emulator for vm, load vm instruction and execute

#include "vm.h"

#include <assert.h>
#include <stdlib.h>

#define argv_shift(arr, arr_sz) (assert(arr_sz > 0), --arr_sz, *arr++)

void print_usage(FILE* stream, const char* program_name) {
    fprintf(stream, "Usage: %s <input.vm>\n", program_name);
}

VM vm = {0};

int main(int argc, char** argv) {
    char* program_name = argv_shift(argv, argc);
    if (argc == 0) {
        print_usage(stderr, program_name);
        fprintf(stderr, "ERROR: expected input\n");
        exit(1);
    }

    const char* input_file_path = argv_shift(argv, argc);
    vm_load_program_from_file(&vm, input_file_path);

    Err ret = vm_execute_program(&vm, 20);
    vm_dump_stack(stdout, &vm);

    if (ret != ERR_OK) {
        fprintf(stderr, "Error: %s\n", err_as_cstr(ret));
        exit(1);
    }

    return 0;
}
