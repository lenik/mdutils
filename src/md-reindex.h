#ifndef MD_REINDEX_H
#define MD_REINDEX_H

#include <stdio.h>

void usage(FILE *out);
int reindex_markdown_text(const char *input, FILE *out);

#endif /* MD_REINDEX_H */
