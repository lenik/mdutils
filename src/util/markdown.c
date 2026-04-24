#include "markdown.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>

#include "strings.h"

void free_headings(struct heading_line *heads, size_t n) {
    for (size_t i = 0; i < n; i++) {
        free(heads[i].line_no_nl);
        free(heads[i].body);
        free(heads[i].rest);
    }
    free(heads);
}

bool parse_number_token(const char *s, size_t len, bool *trailing_dot) {
    size_t i = 0;
    bool saw_digit = false;
    bool saw_dot_sep = false;

    while (i < len) {
        size_t start = i;
        while (i < len && s[i] >= '0' && s[i] <= '9') {
            i++;
        }
        if (i == start) {
            return false;
        }
        saw_digit = true;
        if (i == len) {
            break;
        }
        if (s[i] != '.') {
            return false;
        }
        if (i + 1 == len) {
            if (trailing_dot) {
                *trailing_dot = true;
            }
            return saw_digit;
        }
        saw_dot_sep = true;
        i++;
    }

    if (trailing_dot) {
        *trailing_dot = false;
    }
    return saw_digit || saw_dot_sep;
}

enum index_style detect_style(const char *body, char **rest_out, bool *trailing_dot) {
    char *copy = xstrdup(body);
    if (!copy) {
        return IDX_NONE;
    }

    size_t len = strlen(copy);
    while (len > 0 && (copy[len - 1] == ' ' || copy[len - 1] == '\t' || copy[len - 1] == '\r')) {
        copy[--len] = '\0';
    }

    const char *p = copy;
    while (*p == ' ' || *p == '\t') {
        p++;
    }

    const char *tok_end = p;
    while (*tok_end && *tok_end != ' ' && *tok_end != '\t') {
        tok_end++;
    }
    if (tok_end > p && parse_number_token(p, (size_t)(tok_end - p), trailing_dot)) {
        const char *rest = tok_end;
        while (*rest == ' ' || *rest == '\t') {
            rest++;
        }
        *rest_out = xstrdup(rest);
        free(copy);
        return *rest_out ? IDX_PREFIX : IDX_NONE;
    }

    const char *end = copy + strlen(copy);
    const char *tail = end;
    while (tail > copy && tail[-1] != ' ' && tail[-1] != '\t') {
        tail--;
    }
    if (tail < end && parse_number_token(tail, (size_t)(end - tail), trailing_dot)) {
        size_t plen = (size_t)(tail - copy);
        while (plen > 0 && (copy[plen - 1] == ' ' || copy[plen - 1] == '\t')) {
            plen--;
        }
        char *rest = malloc(plen + 1);
        if (!rest) {
            free(copy);
            return IDX_NONE;
        }
        memcpy(rest, copy, plen);
        rest[plen] = '\0';
        *rest_out = rest;
        free(copy);
        return IDX_SUFFIX;
    }

    free(copy);
    return IDX_NONE;
}

int detect_heading(const char *line, int *md_level, char **body) {
    int level = 0;
    const char *p = line;
    while (*p == '#') {
        level++;
        p++;
    }
    if (level < 1 || level > 6) {
        return -1;
    }
    if (*p != ' ' && *p != '\t') {
        return -1;
    }
    while (*p == ' ' || *p == '\t') {
        p++;
    }
    *md_level = level;
    *body = xstrdup(p);
    return *body ? 0 : -1;
}

int write_number(FILE *out, int *counts, int base, int level) {
    bool first = true;
    for (int i = base; i <= level; i++) {
        if (counts[i] <= 0) {
            continue;
        }
        if (!first && fputc('.', out) == EOF) {
            return -1;
        }
        if (fprintf(out, "%d", counts[i]) < 0) {
            return -1;
        }
        first = false;
    }
    return first ? -1 : 0;
}

int reindex_markdown_text(const char *input, FILE *out) {
    size_t cap = 32;
    size_t nheads = 0;
    struct heading_line *heads = calloc(cap, sizeof(*heads));
    int candidates[7][3] = {{0}};
    int active_style[7] = {0};
    int counters[7] = {0};
    int base_level = 7;

    if (!heads) {
        return -1;
    }

    size_t line_no = 0;
    const char *p = input;
    while (*p) {
        const char *line_start = p;
        while (*p && *p != '\n') {
            p++;
        }
        size_t len = (size_t)(p - line_start);
        char *line = malloc(len + 1);
        if (!line) {
            free_headings(heads, nheads);
            return -1;
        }
        memcpy(line, line_start, len);
        line[len] = '\0';

        int md_level = 0;
        char *body = NULL;
        if (detect_heading(line, &md_level, &body) == 0) {
            char *rest = NULL;
            bool trailing_dot = false;
            enum index_style style = detect_style(body, &rest, &trailing_dot);
            if (style != IDX_NONE) {
                if (nheads == cap) {
                    size_t ncap = cap * 2;
                    struct heading_line *tmp = realloc(heads, ncap * sizeof(*heads));
                    if (!tmp) {
                        free(line);
                        free(body);
                        free(rest);
                        free_headings(heads, nheads);
                        return -1;
                    }
                    heads = tmp;
                    cap = ncap;
                }
                heads[nheads++] = (struct heading_line){
                    .line_index = line_no,
                    .md_level = md_level,
                    .style = style,
                    .trailing_dot = trailing_dot,
                    .line_no_nl = line,
                    .body = body,
                    .rest = rest ? rest : xstrdup(""),
                };
                if (!heads[nheads - 1].rest) {
                    free_headings(heads, nheads);
                    return -1;
                }
                candidates[md_level][style]++;
                line = NULL;
                body = NULL;
            }
            free(body);
        }
        free(line);

        if (*p == '\n') {
            p++;
        }
        line_no++;
    }

    for (int lvl = 1; lvl <= 6; lvl++) {
        if (candidates[lvl][IDX_PREFIX] >= 2 || candidates[lvl][IDX_SUFFIX] >= 2) {
            active_style[lvl] = candidates[lvl][IDX_PREFIX] >= candidates[lvl][IDX_SUFFIX]
                                    ? IDX_PREFIX
                                    : IDX_SUFFIX;
            if (lvl < base_level) {
                base_level = lvl;
            }
        }
    }

    if (base_level == 7) {
        if (fputs(input, out) == EOF) {
            free_headings(heads, nheads);
            return -1;
        }
        free_headings(heads, nheads);
        return 0;
    }

    size_t hi = 0;
    line_no = 0;
    p = input;
    while (*p) {
        const char *line_start = p;
        while (*p && *p != '\n') {
            p++;
        }
        size_t len = (size_t)(p - line_start);
        int line_heading_level = 0;
        bool line_is_heading = false;

        char *line = malloc(len + 1);
        if (!line) {
            free_headings(heads, nheads);
            return -1;
        }
        memcpy(line, line_start, len);
        line[len] = '\0';

        char *line_body = NULL;
        if (detect_heading(line, &line_heading_level, &line_body) == 0) {
            line_is_heading = true;
            for (int i = line_heading_level + 1; i <= 6; i++) {
                counters[i] = 0;
            }
        }
        free(line_body);
        free(line);

        bool rewritten = false;
        if (hi < nheads && heads[hi].line_index == line_no &&
            active_style[heads[hi].md_level] == heads[hi].style) {
            int level = heads[hi].md_level;
            counters[level]++;
            if (!line_is_heading || line_heading_level != level) {
                for (int i = level + 1; i <= 6; i++) {
                    counters[i] = 0;
                }
            }
            for (int i = 1; i < level; i++) {
                if (counters[i] == 0) {
                    counters[i] = 1;
                }
            }

            for (int i = 0; i < level; i++) {
                if (fputc('#', out) == EOF) {
                    free_headings(heads, nheads);
                    return -1;
                }
            }
            if (fputc(' ', out) == EOF) {
                free_headings(heads, nheads);
                return -1;
            }

            if (heads[hi].style == IDX_PREFIX) {
                if (write_number(out, counters, base_level, level) != 0) {
                    free_headings(heads, nheads);
                    return -1;
                }
                if (heads[hi].trailing_dot && fputc('.', out) == EOF) {
                    free_headings(heads, nheads);
                    return -1;
                }
                if (heads[hi].rest[0] && fprintf(out, " %s", heads[hi].rest) < 0) {
                    free_headings(heads, nheads);
                    return -1;
                }
            } else {
                if (heads[hi].rest[0] && fprintf(out, "%s ", heads[hi].rest) < 0) {
                    free_headings(heads, nheads);
                    return -1;
                }
                if (write_number(out, counters, base_level, level) != 0) {
                    free_headings(heads, nheads);
                    return -1;
                }
                if (heads[hi].trailing_dot && fputc('.', out) == EOF) {
                    free_headings(heads, nheads);
                    return -1;
                }
            }
            rewritten = true;
            hi++;
        }

        if (!rewritten && fwrite(line_start, 1, len, out) != len) {
            free_headings(heads, nheads);
            return -1;
        }
        if (*p == '\n') {
            if (fputc('\n', out) == EOF) {
                free_headings(heads, nheads);
                return -1;
            }
            p++;
        }
        line_no++;
    }

    free_headings(heads, nheads);
    return 0;
}
