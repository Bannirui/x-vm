/// An emulator for vm, load vm instruction and execute

#include "err.h"
#include "vm.h"

#include <assert.h>
#include <stdlib.h>
#include <string.h>

#define argv_shift(arr, arr_sz) (assert(arr_sz > 0), --arr_sz, *arr++)

void print_usage(FILE* stream, const char* program_name) {
    fprintf(stream, "Usage: %s -i <input.vm> [-l <limit>]\n", program_name);
}

VM vm;

int main(int argc, char** argv) {
    vm_init(&vm);
    char* program_name = argv_shift(argv, argc);
    const char* input_file_path = NULL;
    int limit = -1;

    while (argc > 0) {
        char* flag = argv_shift(argv, argc);
        if (strcmp(flag, "-i") == 0) {
            if (argc == 0) {
                print_usage(stderr, program_name);
                fprintf(stderr, "ERROR: No argument is provided for flag `%s`\n", flag);
                exit(1);
            }
            input_file_path = argv_shift(argv, argc);
        } else if (strcmp(flag, "-l") == 0) {
            if (argc == 0) {
                print_usage(stderr, program_name);
                fprintf(stderr, "ERROR: No argument is provided for flag `%s`\n", flag);
                exit(1);
            }
            limit = atoi(argv_shift(argv, argc));
        } else if (strcmp(flag, "-h") == 0) {
            print_usage(stderr, program_name);
            exit(0);
        } else {
            print_usage(stderr, program_name);
            fprintf(stderr, "ERROR: Unknown flag `%s`\n", flag);
            exit(1);
        }
    }

    if (input_file_path == NULL) {
        print_usage(stderr, program_name);
        fprintf(stderr, "ERROR: Not provide inputfile\n");
        exit(1);
    }

    Err err = vm_load_program_from_file(&vm, input_file_path);
    if (err != ERR_OK) {
        fprintf(stderr, "ERROR: Could not load '%s': %s\n", input_file_path, err_as_cstr(err));
        return 1;
    }

    Err ret = vm_execute_program(&vm, limit);
    vm_dump_stack(stdout, &vm);

    if (ret != ERR_OK) {
        fprintf(stderr, "Error: %s\n", err_as_cstr(ret));
        exit(1);
    }

    return 0;
}
