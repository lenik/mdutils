#ifndef MARKDOWN_H
#define MARKDOWN_H

#include <stdbool.h>
#include <stddef.h>

enum index_style { IDX_NONE = 0, IDX_PREFIX, IDX_SUFFIX };

struct heading_line {
    size_t line_index;
    int md_level;
    enum index_style style;
    bool trailing_dot;
    char *line_no_nl;
    char *body;
    char *rest;
};

void free_headings(struct heading_line *heads, size_t n);
bool parse_number_token(const char *s, size_t len, bool *trailing_dot);
enum index_style detect_style(const char *body, char **rest_out, bool *trailing_dot);
int detect_heading(const char *line, int *md_level, char **body);
int write_number(FILE *out, int *counts, int base, int level);
int reindex_markdown_text(const char *input, FILE *out);

#endif /* MARKDOWN_H */