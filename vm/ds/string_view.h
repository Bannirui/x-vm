#pragma once

#include <stddef.h>
#include <stdint.h>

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

/// @param sv 判断字符串是不是整数(可带正负号)
/// @return 1-表示整数
int sv_is_integer(String_View sv);
/// @brief 解析整数，必须完整消费且不溢出
/// @return 1-成功，0-失败
int sv_to_int64_checked(String_View sv, int64_t* out);
int64_t sv_to_int64(String_View sv);
/// @brief 尝试把字符串解析为浮点数 必须完整消费
/// @return 1-成功，0-失败
int sv_to_double_checked(String_View sv, double* out);

/// @brief 读取文件
/// @param file_path 文件路径
/// @return 成功时data指向堆缓冲区(需sv_free)；失败时data==NULL且保留errno
String_View sv_slurp_file(const char* file_path);
/// @brief 释放 sv_slurp_file 返回的缓冲区
void sv_free(String_View sv);