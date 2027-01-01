/// 键是字符串的哈希表 开放地址法

#pragma once

#include "string_view.h"

#include <stddef.h>

typedef struct String_Map_Entry String_Map_Entry;

typedef struct String_Map {
    String_Map_Entry* entries;
    size_t capacity;
    size_t count;
} String_Map;

void string_map_init(String_Map* map);
void string_map_free(String_Map* map);

/// @brief 插入或更新键值
/// @return 1-成功 0-失败(内存不足)
int string_map_put(String_Map* map, String_View key, size_t value);

/// @brief 查找键
/// @param out 输出值 可为NULL
/// @return 1-找到 0-未找到
int string_map_get(const String_Map* map, String_View key, size_t* out);

size_t string_map_count(const String_Map* map);
