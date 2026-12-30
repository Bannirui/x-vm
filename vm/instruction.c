#include "instruction.h"

#include <stddef.h>

// 指令序列化
const char* inst_type_as_cstr(Inst_Type type) {
    static const char* const names[INST_COUNT] = {
#define X(id, name, has_operand) [id] = name,
        INST_TYPES(X)
#undef X
    };
    if ((unsigned)type >= INST_COUNT || names[type] == NULL) {
        return "UNKNOWN";
    }
    return names[type];
}

int inst_type_has_operand(Inst_Type type) {
    static const int has_operand[INST_COUNT] = {
#define X(id, name, has_operand) [id] = has_operand,
        INST_TYPES(X)
#undef X
    };
    if ((unsigned)type >= INST_COUNT) {
        return 0;
    }
    return has_operand[type];
}