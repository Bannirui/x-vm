#include "string_map.h"

#include <stdint.h>
#include <stdlib.h>

#define STRING_MAP_INITIAL_CAPACITY 16

_Static_assert((STRING_MAP_INITIAL_CAPACITY & (STRING_MAP_INITIAL_CAPACITY - 1)) == 0,
               "initial capacity must be a power of two");

struct String_Map_Entry {
    String_View key;
    size_t value;
    int occupied;
};

static uint64_t string_map_hash(String_View key) {
    uint64_t hash = 14695981039346656037ULL;
    for (size_t i = 0; i < key.count; ++i) {
        hash ^= (unsigned char)key.data[i];
        hash *= 1099511628211ULL;
    }
    return hash;
}

/// @brief 查找key所在槽位
/// @return 若key已存在返回其槽位 否则返回第一个空槽位
static size_t string_map_find_slot(const String_Map_Entry* entries, size_t capacity, String_View key) {
    size_t mask = capacity - 1;
    size_t slot = (size_t)string_map_hash(key) & mask;
    while (entries[slot].occupied) {
        if (sv_eq(entries[slot].key, key)) {
            return slot;
        }
        slot = (slot + 1) & mask;
    }
    return slot;
}

static int string_map_resize(String_Map* map, size_t new_capacity) {
    String_Map_Entry* new_entries = calloc(new_capacity, sizeof(new_entries[0]));
    if (new_entries == NULL) {
        return 0;
    }
    size_t mask = new_capacity - 1;
    for (size_t i = 0; i < map->capacity; ++i) {
        if (!map->entries[i].occupied) {
            continue;
        }
        size_t slot = (size_t)string_map_hash(map->entries[i].key) & mask;
        while (new_entries[slot].occupied) {
            slot = (slot + 1) & mask;
        }
        new_entries[slot] = map->entries[i];
    }
    free(map->entries);
    map->entries = new_entries;
    map->capacity = new_capacity;
    return 1;
}

void string_map_init(String_Map* map) {
    map->entries = NULL;
    map->capacity = 0;
    map->count = 0;
}

void string_map_free(String_Map* map) {
    free(map->entries);
    map->entries = NULL;
    map->capacity = 0;
    map->count = 0;
}

int string_map_put(String_Map* map, String_View key, size_t value) {
    if (map->capacity == 0) {
        if (!string_map_resize(map, STRING_MAP_INITIAL_CAPACITY)) {
            return 0;
        }
    }
    size_t slot = string_map_find_slot(map->entries, map->capacity, key);
    if (map->entries[slot].occupied) {
        map->entries[slot].value = value;
        return 1;
    }
    if (map->count + 1 > map->capacity / 2) {
        if (map->capacity > SIZE_MAX / 2) {
            return 0;
        }
        if (!string_map_resize(map, map->capacity * 2)) {
            return 0;
        }
        slot = string_map_find_slot(map->entries, map->capacity, key);
    }
    map->entries[slot].key = key;
    map->entries[slot].value = value;
    map->entries[slot].occupied = 1;
    map->count++;
    return 1;
}

int string_map_get(const String_Map* map, String_View key, size_t* out) {
    if (map->capacity == 0 || map->entries == NULL) {
        return 0;
    }
    size_t slot = string_map_find_slot(map->entries, map->capacity, key);
    if (!map->entries[slot].occupied) {
        return 0;
    }
    if (out != NULL) {
        *out = map->entries[slot].value;
    }
    return 1;
}

size_t string_map_count(const String_Map* map) {
    return map->count;
}
