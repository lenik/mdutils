#ifndef FILES_H
#define FILES_H

#include <stddef.h>
#include <stdio.h>

const char *base_name(const char *path);
int slurp_stream(FILE *in, char **out_buf);
int copy_file_raw(const char *src, const char *dst);

#endif /* FILES_H */