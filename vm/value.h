/// NaN Boxing编码

#pragma once

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

/// 操作数栈 8字节NaN-boxing值 不管是什么类型编码成Value都是IEEE 754的NaN
/// - double: 直接以IEEE 754位模式存储
/// - 其他类型: 高16位为标签 低48位为负载
typedef uint64_t Value;

#define VALUE_TAG_SHIFT 48
#define VALUE_PAYLOAD_MASK 0x0000FFFFFFFFFFFFULL

#define INT48_MIN (-(1LL << 47))
#define INT48_MAX ((1LL << 47) - 1)

// tag用的IEEE 754的nan定义 如果有个数高位符合tag 它一定是nan
typedef enum VTag {
    VTAG_INT = 0xFFF9,
    VTAG_BOOL = 0xFFFA,
    VTAG_NULL = 0xFFFB,
    VTAG_PTR = 0xFFFC,
} VTag;

/// 高16位>=0xFFF9 判为带标签值 否则是double
static inline bool v_is_tagged(Value v) {
    return (v >> VALUE_TAG_SHIFT) >= (uint64_t)VTAG_INT;
}

static inline bool v_is_double(Value v) {
    return !v_is_tagged(v);
}

static inline VTag v_tag(Value v) {
    return (VTag)(v >> VALUE_TAG_SHIFT);
}

static inline uint64_t v_payload(Value v) {
    return v & VALUE_PAYLOAD_MASK;
}

static inline bool v_is_int(Value v) {
    return v_is_tagged(v) && v_tag(v) == VTAG_INT;
}

static inline bool v_is_bool(Value v) {
    return v_is_tagged(v) && v_tag(v) == VTAG_BOOL;
}

static inline bool v_is_null(Value v) {
    return v_is_tagged(v) && v_tag(v) == VTAG_NULL;
}

static inline bool v_is_ptr(Value v) {
    return v_is_tagged(v) && v_tag(v) == VTAG_PTR;
}

static inline Value v_make_tagged(VTag tag, uint64_t payload) {
    return ((uint64_t)tag << VALUE_TAG_SHIFT) | (payload & VALUE_PAYLOAD_MASK);
}

/// @brief double直接以IEEE 754位模式存储
static inline Value v_double(double d) {
    uint64_t bits;
    memcpy(&bits, &d, sizeof(bits));
    if (v_is_tagged(bits)) {
        // double的高16位撞上了其他类型的tag位 反正double已经是nan了 给它换一个nan值 并不改变nan的语义
        bits = 0x7FF8000000000000ULL;
    }
    return bits;
}

static inline double v_as_double(Value v) {
    double d;
    memcpy(&d, &v, sizeof(d));
    return d;
}

static inline Value v_int(int64_t i) {
    return v_make_tagged(VTAG_INT, (uint64_t)i & VALUE_PAYLOAD_MASK);
}

static inline int64_t v_as_int(Value v) {
    int64_t p = (int64_t)(v & VALUE_PAYLOAD_MASK);
    if (p & (1LL << 47)) {
        p -= (1LL << 48);
    }
    return p;
}

static inline Value v_bool(bool b) {
    return v_make_tagged(VTAG_BOOL, b ? 1ULL : 0ULL);
}

static inline bool v_as_bool(Value v) {
    return v_payload(v) != 0;
}

static inline Value v_null(void) {
    return v_make_tagged(VTAG_NULL, 0);
}

static inline Value v_ptr(void* p) {
    return v_make_tagged(VTAG_PTR, (uint64_t)(uintptr_t)p);
}

static inline void* v_as_ptr(Value v) {
    return (void*)(uintptr_t)v_payload(v);
}

/// 按值的类型打印到流
void value_print(FILE* stream, Value v);

/// 数值提取 int/double->double 其他类型返回0
int value_to_number(Value v, double* out);
int value_is_number(Value v);

/// 真值判断
int value_truthy(Value v);

/// 整数超出 48 位可表示范围时自动提升为 double
Value v_int_or_double(int64_t i);
