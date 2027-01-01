#include "string_view.h"

#include <ctype.h>
#include <errno.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>

String_View cstr_as_string_view(const char* cstr) {
    return (String_View){
        .count = strlen(cstr),
        .data = cstr,
    };
}

String_View sv_trim_left(String_View sv) {
    size_t i = 0;
    while (i < sv.count && isspace(sv.data[i])) {
        i++;
    }
    return (String_View) {
        .count = sv.count - i,
        .data = sv.data + i,
    };
}

String_View sv_trim_right(String_View sv) {
    size_t i = 0;
    while (i < sv.count && isspace(sv.data[sv.count - 1 - i])) {
        i++;
    }
    return (String_View) {
        .count = sv.count - i,
        .data = sv.data,
    };
}

String_View sv_trim(String_View sv) {
    return sv_trim_right(sv_trim_left(sv));
}

String_View sv_chop_by_delim(String_View* sv, char delim) {
    size_t i = 0;
    while (i < sv->count && sv->data[i] != delim) {
        i++;
    }
    String_View ret = {
        .count = i,
        .data = sv->data,
    };
    if (i < sv->count) {
        sv->count -= i + 1;
        sv->data += i + 1;
    } else {
        sv->count -= i;
        sv->data += i;
    }
    return ret;
}

int sv_eq(String_View a, String_View b) {
    if (a.count != b.count) {
        return 0;
    } else {
        return memcmp(a.data, b.data, a.count) == 0;
    }
}

int sv_eq_ignore_case(String_View a, String_View b) {
    if (a.count != b.count) {
        return 0;
    }
    for (size_t i = 0; i < a.count; ++i) {
        if (tolower((unsigned char)a.data[i]) != tolower((unsigned char)b.data[i])) {
            return 0;
        }
    }
    return 1;
}

int sv_is_integer(String_View sv) {
    if (sv.count == 0) {
        return 0;
    }
    size_t i = 0;
    if (sv.data[0] == '-' || sv.data[0] == '+') {
        i = 1;
    }
    if (i >= sv.count) {
        return 0;
    }
    for (; i < sv.count; ++i) {
        if (!isdigit((unsigned char)sv.data[i])) {
            return 0;
        }
    }
    return 1;
}

int sv_to_int64_checked(String_View sv, int64_t* out) {
    if (!sv_is_integer(sv)) {
        return 0;
    }
    size_t i = 0;
    int neg = 0;
    if (sv.data[0] == '-' || sv.data[0] == '+') {
        neg = sv.data[0] == '-';
        i = 1;
    }
    uint64_t limit = neg ? (uint64_t)INT64_MAX + 1 : (uint64_t)INT64_MAX;
    uint64_t acc = 0;
    for (; i < sv.count; ++i) {
        unsigned digit = (unsigned)(sv.data[i] - '0');
        if (acc > (limit - digit) / 10) {
            return 0;
        }
        acc = acc * 10 + digit;
    }
    if (neg) {
        if (acc == (uint64_t)INT64_MAX + 1) {
            *out = INT64_MIN;
        } else {
            *out = -(int64_t)acc;
        }
    } else {
        *out = (int64_t)acc;
    }
    return 1;
}

int64_t sv_to_int64(String_View sv) {
    int64_t out = 0;
    if (!sv_to_int64_checked(sv, &out)) {
        return 0;
    }
    return out;
}

int sv_to_double_checked(String_View sv, double* out) {
    if (sv.count == 0 || sv.count >= 63) {
        return 0;
    }
    char buf[64];
    memcpy(buf, sv.data, sv.count);
    buf[sv.count] = '\0';
    char* end = NULL;
    errno = 0;
    double val = strtod(buf, &end);
    if (end == buf || end != buf + sv.count) {
        return 0;
    }
    if (errno == ERANGE) {
        return 0;
    }
    *out = val;
    return 1;
}

String_View sv_slurp_file(const char* file_path) {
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

