#include "vm.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <errno.h>
#include <stdlib.h>

static void vm_dump_stack_value(FILE* stream, Value v) {
    value_print(stream, v);
}

void vm_dump_stack(FILE* stream, const VM* vm) {
    fprintf(stream, "Stack:\n");
    if (vm->stack_size == 0) {
        fprintf(stream, "  [empty]\n");
        return;
    }
    for (uint64_t i = 0; i < vm->stack_size; ++i) {
        fprintf(stream, "  ");
        vm_dump_stack_value(stream, vm->stack[i]);
        fputc('\n', stream);
    }
}

void vm_load_program_from_memory(VM* vm, Inst* program, size_t program_size) {
    assert(program_size <= VM_PROGRAM_CAPACITY);
    memcpy(vm->program, program, sizeof(program[0]) * program_size);
    vm->program_size = program_size;
}

void vm_load_program_from_file(VM* vm, const char* file_path) {
    FILE* f = fopen(file_path, "rb");
    if (f == NULL) {
        fprintf(stderr, "ERROR: Could not open file: '%s': %s\n", file_path, strerror(errno));
        exit(1);
    }
    if (fseek(f, 0, SEEK_END) < 0) {
        goto read_fatal;
    }
    long m = ftell(f);
    if (m < 0) {
        goto read_fatal;
    }
    assert(m % sizeof(vm->program[0]) == 0);
    assert((size_t)m <= VM_PROGRAM_CAPACITY * sizeof(vm->program[0]));
    if (fseek(f, 0, SEEK_SET) < 0) {
        goto read_fatal;
    }
    vm->program_size = fread(vm->program, sizeof(vm->program[0]), m / sizeof(vm->program[0]), f);
    if (ferror(f)) {
        goto read_fatal;
    }
    fclose(f);
    return;

read_fatal: {
    int err = errno;
    fclose(f);
    fprintf(stderr, "ERROR: Could not read file: '%s': %s\n", file_path, strerror(err));
    exit(1);
}
}

void vm_save_program_to_file(const VM* vm, const char* file_path) {
    FILE* f = fopen(file_path, "wb");
    if (f == NULL) {
        fprintf(stderr, "ERROR: Could not open file: '%s': %s\n", file_path, strerror(errno));
        exit(1);
    }
    fwrite(vm->program, sizeof(vm->program[0]), vm->program_size, f);
    if (ferror(f)) {
        fprintf(stderr, "ERROR: Could not write to file: '%s': %s\n", file_path, strerror(errno));
        exit(1);
    }
    fclose(f);
}

Err vm_execute_program(VM* vm, int limit) {
    while (limit != 0 && !vm->halt) {
        Err err = vm_execute_inst(vm);
        if (err != ERR_OK) {
            return err;
        }
        if (limit > 0) {
            --limit;
        }
    }
    return ERR_OK;
}
