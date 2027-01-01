#include "value.h"

void value_print(FILE* stream, Value v) {
    if (v_is_double(v)) {
        fprintf(stream, "%g", v_as_double(v));
    } else if (v_is_int(v)) {
        fprintf(stream, "%lld", (long long)v_as_int(v));
    } else if (v_is_bool(v)) {
        fputs(v_as_bool(v) ? "true" : "false", stream);
    } else if (v_is_null(v)) {
        fputs("null", stream);
    } else if (v_is_ptr(v)) {
        fprintf(stream, "%p", v_as_ptr(v));
    } else {
        fprintf(stream, "<tagged:0x%llx>", (unsigned long long)v);
    }
}
