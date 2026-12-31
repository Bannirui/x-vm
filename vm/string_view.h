#pragma once

#include <stddef.h>

typedef struct String_View {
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

/// @brief 读取文件
/// @param file_path 文件路径
String_View sv_slurp_file(const char* file_path);

/// @param sv 判断字符串是不是纯数字
/// @return 1-表示纯数字
int sv_is_decimal(String_View sv);