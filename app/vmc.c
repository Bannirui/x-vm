/// a compiler for vm, is responsible for the translation from asm to vm instruction

#include "string_view.h"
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

    String_View source = sv_slurp_file(input_file_path);
    vm.program_size = vm_translate_asm(source, vm.program, VM_PROGRAM_CAPACITY);
    vm_save_program_to_file(&vm, ouput_file_path);

    return 0;
}
