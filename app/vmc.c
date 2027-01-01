/// a compiler for vm, is responsible for the translation from asm to vm instruction

#include "assembler.h"
#include "cli.h"
#include "vm.h"

#include <stdlib.h>

void print_usage(FILE* stream, const char* program_name) {
    fprintf(stream, "Usage: %s <input.asm> <output.vm>\n", program_name);
}

VM vm;

int main(int argc, char** argv) {
    vm_init(&vm);
    Cli_Args args;
    cli_args_init(&args, argc, argv);
    const char* program_name = cli_args_next(&args);
    if (program_name == NULL) {
        program_name = "vmc";
    }

    const char* input_file_path = cli_args_next(&args);
    if (input_file_path == NULL) {
        print_usage(stderr, program_name);
        fprintf(stderr, "ERROR: expected input\n");
        exit(1);
    }

    const char* output_file_path = cli_args_next(&args);
    if (output_file_path == NULL) {
        print_usage(stderr, program_name);
        fprintf(stderr, "ERROR: expected output\n");
        exit(1);
    }

    if (args.argc > 0) {
        print_usage(stderr, program_name);
        fprintf(stderr, "ERROR: unexpected argument `%s`\n", cli_args_next(&args));
        exit(1);
    }

    size_t program_size = 0;
    Asm_Error asm_err = {0};
    Err err = asm_translate_file(input_file_path, vm.program, VM_PROGRAM_CAPACITY, &program_size, &asm_err);
    if (err != ERR_OK) {
        if (asm_err.line > 0) {
            fprintf(stderr, "ERROR: line %zu: %s\n", asm_err.line, asm_err.message);
        } else if (asm_err.message[0] != '\0') {
            fprintf(stderr, "ERROR: %s\n", asm_err.message);
        } else {
            fprintf(stderr, "ERROR: %s\n", err_as_cstr(err));
        }
        return 1;
    }
    vm.program_size = (uint64_t)program_size;

    err = vm_save_program_to_file(&vm, output_file_path);
    if (err != ERR_OK) {
        fprintf(stderr, "ERROR: Could not save '%s': %s\n", output_file_path, err_as_cstr(err));
        return 1;
    }

    return 0;
}
