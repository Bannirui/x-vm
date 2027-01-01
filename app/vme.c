/// An emulator for vm, load vm instruction and execute

#include "cli.h"
#include "err.h"
#include "vm.h"

#include <stdlib.h>
#include <string.h>

void print_usage(FILE* stream, const char* program_name) {
    fprintf(stream, "Usage: %s -i <input.vm> [-l <limit>]\n", program_name);
}

VM vm;

int main(int argc, char** argv) {
    vm_init(&vm);
    Cli_Args args;
    cli_args_init(&args, argc, argv);
    const char* program_name = cli_args_next(&args);
    if (program_name == NULL) {
        program_name = "vme";
    }
    const char* input_file_path = NULL;
    int limit = -1;

    while (args.argc > 0) {
        const char* flag = cli_args_next(&args);
        if (strcmp(flag, "-i") == 0) {
            if (args.argc == 0) {
                print_usage(stderr, program_name);
                fprintf(stderr, "ERROR: No argument is provided for flag `%s`\n", flag);
                exit(1);
            }
            input_file_path = cli_args_next(&args);
        } else if (strcmp(flag, "-l") == 0) {
            if (args.argc == 0) {
                print_usage(stderr, program_name);
                fprintf(stderr, "ERROR: No argument is provided for flag `%s`\n", flag);
                exit(1);
            }
            const char* limit_str = cli_args_next(&args);
            if (!cli_parse_int(limit_str, &limit)) {
                print_usage(stderr, program_name);
                fprintf(stderr, "ERROR: invalid integer for flag `-l`: `%s`\n", limit_str);
                exit(1);
            }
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
