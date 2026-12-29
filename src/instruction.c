#include "instruction.h"

#include <stddef.h>

// 指令序列化
const char* inst_type_as_cstr(Inst_Type type) {
    static const char* const names[INST_COUNT] = {
#define X(id, name, has_op) [id] = name,
        INST_TYPES(X)
#undef X
    };
    if ((unsigned)type >= INST_COUNT || names[type] == NULL) {
        return "UNKNOWN";
    }
    return names[type];
}