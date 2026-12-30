#include "string_view.h"

#include <ctype.h>
#include <string.h>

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

int sv_to_int(String_View sv) {
    int ret = 0;
    for (size_t i = 0; i < sv.count && isdigit(sv.data[i]); ++i) {
        ret = ret * 10 + sv.data[i] - '0';
    }
    return ret;
}