#include "instruction.h"

#include <stddef.h>

typedef struct {
    // 指令名称 push plus
    const char* name;
    // 指令的字符串长度
    size_t name_count;
    // 指令是否需要操作数
    int has_operand;
} Inst_Info;

static const Inst_Info inst_infos[INST_COUNT] = {
#define X(id, name, has_operand) [id] = {name, sizeof(name) - 1, has_operand},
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

int inst_type_has_operand(Inst_Type type) {
    if ((unsigned)type >= INST_COUNT) {
        return 0;
    }
    return inst_infos[type].has_operand;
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
