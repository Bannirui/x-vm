/// a compiler for vm, is responsible for the translation from asm to vm instruction

#include "vm.h"

#include <errno.h>
#include <stdlib.h>
#include <string.h>

String_View slurp_file(const char* file_path) {
    FILE* f = fopen(file_path, "r");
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
    if (fseek(f, 0, SEEK_SET) < 0) {
        goto read_fatal;
    }
    char* buf = malloc((size_t)m + 1);
    if (buf == NULL) {
        fprintf(stderr, "ERROR: Could not malloc for file: %s\n", strerror(errno));
        exit(1);
    }
    size_t n = fread(buf, 1, m, f);
    if (ferror(f)) {
        goto read_fatal;
    }
    buf[n] = '\0';
    fclose(f);
    return (String_View) {
        .count = n,
        .data = buf,
    };

read_fatal: {
    int err = errno;
    fclose(f);
    fprintf(stderr, "ERROR: Could not read file: '%s': %s\n", file_path, strerror(err));
    exit(1);
}
}

VM vm = {0};

int main(int argc, char** argv) {
    if (argc < 3) {
        fprintf(stderr, "Usage: ./vmc <input.asm> <output.vm>\n");
        fprintf(stderr, "ERROR: expected input and output\n");
        exit(1);
    }
    const char* input_file_path = argv[1];
    const char* ouput_file_path = argv[2];
    String_View source = slurp_file(input_file_path);
    vm.program_size = vm_translate_asm(source, vm.program, VM_PROGRAM_CAPACITY);
    vm_save_program_to_file(ouput_file_path, vm.program, vm.program_size);

    return 0;
}
