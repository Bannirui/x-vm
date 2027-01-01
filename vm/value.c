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

int value_to_number(Value v, double* out) {
    if (v_is_double(v)) {
        *out = v_as_double(v);
        return 1;
    }
    if (v_is_int(v)) {
        *out = (double)v_as_int(v);
        return 1;
    }
    return 0;
}

int value_is_number(Value v) {
    return v_is_double(v) || v_is_int(v);
}

int value_truthy(Value v) {
    if (v_is_double(v)) {
        double d = v_as_double(v);
        return d != 0.0 && d == d; // NaN 为假
    }
    if (v_is_int(v)) {
        return v_as_int(v) != 0;
    }
    if (v_is_bool(v)) {
        return v_as_bool(v);
    }
    if (v_is_null(v)) {
        return 0;
    }
    if (v_is_ptr(v)) {
        return v_as_ptr(v) != NULL;
    }
    return 0;
}

Value v_int_or_double(int64_t i) {
    if (i >= INT48_MIN && i <= INT48_MAX) {
        return v_int(i);
    }
    return v_double((double)i);
}
