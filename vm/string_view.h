#pragma once

#include <stddef.h>

typedef struct {
    size_t count;
    const char* data;
} String_View;

String_View cstr_as_string_view(const char* cstr);
String_View sv_trim_left(String_View sv);
String_View sv_trim_right(String_View sv);
String_View sv_trim(String_View sv);
String_View sv_chop_by_delim(String_View* sv, char delim);
int sv_eq(String_View a, String_View b);
int sv_eq_ignore_case(String_View a, String_View b);
int sv_to_int(String_View sv);