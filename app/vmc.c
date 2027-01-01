/// a compiler for vm, is responsible for the translation from asm to vm instruction

#include "assembler.h"
#include "vm.h"

#include <assert.h>
#include <stdlib.h>

#define argv_shift(arr, arr_sz) (assert(arr_sz > 0), --arr_sz, *arr++)

void print_usage(FILE* stream, const char* program_name) {
    fprintf(stream, "Usage: %s <input.asm> <output.vm>\n", program_name);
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
    if (argc == 0) {
        print_usage(stderr, program_name);
        fprintf(stderr, "ERROR: expected output\n");
        exit(1);
    }

    const char* ouput_file_path = argv_shift(argv, argc);

    vm.program_size = (uint64_t)asm_translate_file(input_file_path, vm.program, VM_PROGRAM_CAPACITY);

    Err err = vm_save_program_to_file(&vm, ouput_file_path);
    if (err != ERR_OK) {
        fprintf(stderr, "ERROR: Could not save '%s': %s\n", ouput_file_path, err_as_cstr(err));
        return 1;
    }

    return 0;
}
