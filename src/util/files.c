#include "files.h"
    
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <unistd.h>

const char *base_name(const char *path) {
    const char *s = strrchr(path, '/');
    return s ? s + 1 : path;
}

int slurp_stream(FILE *in, char **out_buf) {
    size_t cap = 8192;
    size_t len = 0;
    char *buf = malloc(cap);
    if (!buf) {
        return -1;
    }

    for (;;) {
        if (len + 4096 + 1 > cap) {
            size_t ncap = cap * 2;
            char *tmp = realloc(buf, ncap);
            if (!tmp) {
                free(buf);
                return -1;
            }
            buf = tmp;
            cap = ncap;
        }
        size_t n = fread(buf + len, 1, 4096, in);
        len += n;
        if (n < 4096) {
            if (ferror(in)) {
                free(buf);
                return -1;
            }
            break;
        }
    }
    buf[len] = '\0';
    *out_buf = buf;
    return 0;
}

int copy_file_raw(const char *src, const char *dst) {
    FILE *in = fopen(src, "rb");
    if (!in) {
        return -1;
    }
    FILE *out = fopen(dst, "wb");
    if (!out) {
        fclose(in);
        return -1;
    }

    char buf[8192];
    int rc = 0;
    for (;;) {
        size_t n = fread(buf, 1, sizeof(buf), in);
        if (n && fwrite(buf, 1, n, out) != n) {
            rc = -1;
            break;
        }
        if (n < sizeof(buf)) {
            if (ferror(in)) {
                rc = -1;
            }
            break;
        }
    }
    if (fclose(in) != 0) {
        rc = -1;
    }
    if (fclose(out) != 0) {
        rc = -1;
    }
    return rc;
}
