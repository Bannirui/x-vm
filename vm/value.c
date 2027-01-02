#include "value.h"

#include <ctype.h>

void value_print(FILE* stream, Value v) {
    if (v_is_double(v)) {
        // NaN会进这个分支
        // 缓存需要格式化的字符串
        char buf[64];
        // %g按照数值大小自动选择定点或者科学计数法 去掉数随0 对NaN和Inf的输出是nan和inf
        snprintf(buf, sizeof(buf), "%.17g", v_as_double(v));
        int needs_decimal = 1;
        for (const char* p = buf; *p != '\0'; ++p) {
            // 检查格式化字符串有没有小数点 没有小数点再补全.0
            if (*p == '.' || isalpha((unsigned char)*p)) {
                needs_decimal = 0;
                break;
            }
        }
        fputs(buf, stream);
        if (needs_decimal) {
            fputs(".0", stream);
        }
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
        return d != 0.0 && d == d;  // NaN 为假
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
