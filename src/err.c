#include "err.h"

#include <stddef.h>

const char* err_as_cstr(Err type) {
    static const char* const names[ERR_COUNT] = {
#define X(id, name) [id] = name,
        ERR_TYPES(X)
#undef X
    };
    if ((unsigned)type >= ERR_COUNT || names[type] == NULL) {
        return "UNKNOWN";
    }
    return names[type];
}