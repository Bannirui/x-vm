#include "cli.h"
#include "instruction.h"
#include "vm.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>

void print_usage(FILE* stream, const char* program_name) {
    fprintf(stream, "Usage: %s <input.vm>\n", program_name);
}

VM vm;

int main(int argc, char** argv) {
    vm_init(&vm);
    Cli_Args args;
    cli_args_init(&args, argc, argv);
    const char* program_name = cli_args_next(&args);
    if (program_name == NULL) {
        program_name = "deasm";
    }

    const char* input_file_path = cli_args_next(&args);
    if (input_file_path == NULL) {
        print_usage(stderr, program_name);
        fprintf(stderr, "ERROR: expected input\n");
        exit(1);
    }

    if (args.argc > 0) {
        print_usage(stderr, program_name);
        fprintf(stderr, "ERROR: unexpected argument `%s`\n", cli_args_next(&args));
        exit(1);
    }

    Err err = vm_load_program_from_file(&vm, input_file_path);
    if (err != ERR_OK) {
        fprintf(stderr, "ERROR: Could not load '%s': %s\n", input_file_path, err_as_cstr(err));
        return 1;
    }
    for (size_t i = 0; i < (size_t)vm.program_size; ++i) {
        const char* name = inst_type_as_cstr(vm.program[i].type);
        printf("%s", name);
        switch (inst_type_operand_kind(vm.program[i].type)) {
        case OPERAND_NONE:
        case OPERAND_COUNT:
            break;
        case OPERAND_VALUE:
            // push后面跟的是Value编码
            putchar(' ');
            value_print(stdout, vm.program[i].operand);
            break;
        case OPERAND_JUMP_TARGET:
        case OPERAND_STACK_OFFSET:
            // 其他指令后面跟的操作数是裸数
            printf(" %lld", (long long)(int64_t)vm.program[i].operand);
            break;
        }
        const char* desc = inst_type_desc(vm.program[i].type);
        if (desc[0] != '\0') {
            printf("\t# %s", desc);
        }
        putchar('\n');
    }

    return 0;
}
