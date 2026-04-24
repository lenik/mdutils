#include "strings.h"

#include <stdlib.h>
#include <string.h>

char *xstrdup(const char *s) {
    size_t n = strlen(s) + 1;
    char *dup = malloc(n);
    if (!dup) {
        return NULL;
    }
    memcpy(dup, s, n);
    return dup;
}
