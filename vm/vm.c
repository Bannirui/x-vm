#include "vm.h"

#include <stdio.h>
#include <string.h>
#include <stdlib.h>

void vm_init(VM* vm) {
    memset(vm, 0, sizeof(*vm));
}

void vm_reset(VM* vm) {
    vm->stack_size = 0;
    vm->ip = 0;
    vm->halt = 0;
}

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

Err vm_load_program_from_memory(VM* vm, const Inst* program, size_t program_size) {
    if (program_size > VM_PROGRAM_CAPACITY) {
        return ERR_PROGRAM_TOO_LARGE;
    }
    if (program_size > 0 && program == NULL) {
        return ERR_INVALID_PROGRAM;
    }
    if (program_size > 0) {
        memcpy(vm->program, program, sizeof(program[0]) * program_size);
    }
    vm->program_size = program_size;
    vm_reset(vm);
    return ERR_OK;
}

Err vm_load_program_from_file(VM* vm, const char* file_path) {
    if (file_path == NULL) {
        return ERR_IO;
    }
    FILE* f = fopen(file_path, "rb");
    if (f == NULL) {
        return ERR_IO;
    }
    Err err = ERR_OK;
    size_t count = 0;
    Inst tmp[VM_PROGRAM_CAPACITY];
    if (fseek(f, 0, SEEK_END) < 0) {
        err = ERR_IO;
        goto cleanup;
    }
    long m = ftell(f);
    if (m < 0) {
        err = ERR_IO;
        goto cleanup;
    }
    if (m % (long)sizeof(vm->program[0]) != 0) {
        err = ERR_INVALID_PROGRAM;
        goto cleanup;
    }
    count = (size_t)m / sizeof(vm->program[0]);
    if (count > VM_PROGRAM_CAPACITY) {
        err = ERR_PROGRAM_TOO_LARGE;
        goto cleanup;
    }
    if (fseek(f, 0, SEEK_SET) < 0) {
        err = ERR_IO;
        goto cleanup;
    }
    size_t got = fread(tmp, sizeof(tmp[0]), count, f);
    if (ferror(f)) {
        err = ERR_IO;
        goto cleanup;
    }
    if (got != count) {
        err = ERR_INVALID_PROGRAM;
        goto cleanup;
    }

cleanup:
    if (fclose(f) != 0 && err == ERR_OK) {
        err = ERR_IO;
    }
    if (err == ERR_OK) {
        if (count > 0) {
            memcpy(vm->program, tmp, sizeof(tmp[0]) * count);
        }
        vm->program_size = count;
        vm_reset(vm);
    }
    return err;
}

Err vm_save_program_to_file(const VM* vm, const char* file_path) {
    if (file_path == NULL) {
        return ERR_IO;
    }
    if (vm->program_size > VM_PROGRAM_CAPACITY) {
        return ERR_PROGRAM_TOO_LARGE;
    }
    FILE* f = fopen(file_path, "wb");
    if (f == NULL) {
        return ERR_IO;
    }
    Err err = ERR_OK;
    size_t count = (size_t)vm->program_size;
    size_t written = fwrite(vm->program, sizeof(vm->program[0]), count, f);
    if (written != count || ferror(f)) {
        err = ERR_IO;
    }
    if (fclose(f) != 0 && err == ERR_OK) {
        err = ERR_IO;
    }
    if (err != ERR_OK) {
        remove(file_path);
    }
    return err;
}

Err vm_execute_program(VM* vm, int limit) {
    while (limit != 0 && !vm->halt && vm->ip < vm->program_size) {
        Err err = vm_execute_inst(vm);
        if (err != ERR_OK) {
            return err;
        }
        if (limit > 0) {
            --limit;
        }
    }
    if (!vm->halt && vm->ip >= vm->program_size) {
        // 程序执行完就算隐式结束
        vm->halt = 1;
    }
    return ERR_OK;
}
