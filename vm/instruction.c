#include "instruction.h"

#include "ds/string_view.h"

#include <stddef.h>

typedef struct {
    // 指令名称 push plus
    const char* name;
    // 指令的字符串长度
    size_t name_count;
    // 指令操作数的语义类型
    Operand_Kind operand_kind;
    // 指令的作用描述
    const char* desc;
} Inst_Info;

// 直接用数组脚标(枚举值)检索
static const Inst_Info inst_infos[INST_COUNT] = {
#define X(id, name, operand_kind, desc) [id] = {name, sizeof(name) - 1, operand_kind, desc},
    INST_TYPES(X)
#undef X
};

_Static_assert(sizeof(inst_infos) / sizeof(inst_infos[0]) == INST_COUNT,
               "instruction info table must cover every instruction");

const char* inst_type_as_cstr(Inst_Type type) {
    if ((unsigned)type >= INST_COUNT || inst_infos[type].name == NULL) {
        return "unknown";
    }
    return inst_infos[type].name;
}

Operand_Kind inst_type_operand_kind(Inst_Type type) {
    if ((unsigned)type >= INST_COUNT || inst_infos[type].name == NULL) {
        return OPERAND_COUNT;
    }
    return inst_infos[type].operand_kind;
}

const char* inst_type_desc(Inst_Type type) {
    if ((unsigned)type >= INST_COUNT || inst_infos[type].desc == NULL) {
        return "";
    }
    return inst_infos[type].desc;
}

Inst_Type inst_type_from_sv_ignore_case(String_View name) {
    for (int i = 0; i < INST_COUNT; ++i) {
        if (name.count != inst_infos[i].name_count) {
            continue;
        }
        String_View candidate = {
            .count = inst_infos[i].name_count,
            .data = inst_infos[i].name,
        };
        if (sv_eq_ignore_case(name, candidate)) {
            return (Inst_Type)i;
        }
    }
    return INST_COUNT;
}
