/*
 * Copyright (C) 2026 Lenik <mdutils@bodz.net>
 *
 * SPDX-License-Identifier: AGPL-3.0-or-later
 */

#define _POSIX_C_SOURCE 200809L

#include "md-reindex.h"
#include "config.h"

#include "util/files.h"
#include "util/markdown.h"
#include "util/strings.h"

#include <bas/locale/i18n.h>
#include <bas/log/deflog.h>
#include <bas/proc/env.h>

#include <getopt.h>
#include <libintl.h>
#include <limits.h>
#include <locale.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#define TEXT_DOMAIN "mdutils"
#define _(s) dgettext(TEXT_DOMAIN, s)

define_logger();

enum { OPT_VERSION = 256 };

void usage(FILE *out) {
    fputs(_("Usage: md-reindex [OPTION]... [FILE]...\n"
            "Re-index markdown headings.\n"),
          out);
    fputs("\n", out);
    fputs("  -c, --stdout       ", out);
    fputs(_("write output to standard output\n"), out);
    fputs("  -k, --backup       ", out);
    fputs(_("save backup file(s) with .bak extension\n"), out);
    fputs("  -o, --outdir DIR   ", out);
    fputs(_("write result files to DIR\n"), out);
    fputs("  -v, --verbose      ", out);
    fputs(_("repeat for more verbose loggings\n"), out);
    fputs("  -q, --quiet        ", out);
    fputs(_("show less logging messages\n"), out);
    fputs("  -h, --help         ", out);
    fputs(_("display this help and exit\n"), out);
    fputs("      --version      ", out);
    fputs(_("output version information and exit\n"), out);
    fputs("\n", out);
    fprintf(out, _("Report bugs to: <%s>\n"), PROJECT_EMAIL);
}

static int write_processed_file(const char *input_path, const char *target_path, bool backup) {
    FILE *in = fopen(input_path, "rb");
    if (!in) {
        return -1;
    }
    char *buf = NULL;
    int rc = slurp_stream(in, &buf);
    fclose(in);
    if (rc != 0) {
        return -1;
    }

    if (backup) {
        size_t n = strlen(target_path) + 5;
        char *bak = malloc(n);
        if (!bak) {
            free(buf);
            return -1;
        }
        snprintf(bak, n, "%s.bak", target_path);
        if (access(target_path, F_OK) == 0 && copy_file_raw(target_path, bak) != 0) {
            free(bak);
            free(buf);
            return -1;
        }
        free(bak);
    }

    FILE *out = fopen(target_path, "wb");
    if (!out) {
        free(buf);
        return -1;
    }
    rc = reindex_markdown_text(buf, out);
    free(buf);
    if (fclose(out) != 0) {
        rc = -1;
    }
    return rc;
}

static int process_stdin(FILE *out) {
    char *buf = NULL;
    if (slurp_stream(stdin, &buf) != 0) {
        return -1;
    }
    int rc = reindex_markdown_text(buf, out);
    free(buf);
    return rc;
}

int main(int argc, char **argv) {
    const char *exe = self_exe();
    init_i18n(exe, LOCALEDIR, TEXT_DOMAIN);
    bool opt_stdout = false;
    bool opt_backup = false;
    const char *opt_outdir = NULL;

    static const struct option long_opts[] = {
        {"stdout", no_argument, NULL, 'c'},          {"backup", no_argument, NULL, 'k'},
        {"outdir", required_argument, NULL, 'o'},    {"verbose", no_argument, NULL, 'v'},
        {"quiet", no_argument, NULL, 'q'},           {"help", no_argument, NULL, 'h'},
        {"version", no_argument, NULL, OPT_VERSION}, {NULL, 0, NULL, 0},
    };

    for (;;) {
        int c = getopt_long(argc, argv, "cko:vqh", long_opts, NULL);
        if (c == -1) {
            break;
        }
        switch (c) {
        case 'c':
            opt_stdout = true;
            break;
        case 'k':
            opt_backup = true;
            break;
        case 'o':
            opt_outdir = optarg;
            break;
        case 'v':
            log_more();
            break;
        case 'q':
            log_less();
            break;
        case 'h':
            usage(stdout);
            return 0;
        case OPT_VERSION:
            printf("md-reindex %s\n", PROJECT_VERSION);
            printf(_("Copyright (C) %d %s\n"), PROJECT_YEAR, PROJECT_AUTHOR);
            fputs(_("License AGPL-3.0-or-later: <https://www.gnu.org/licenses/agpl-3.0.html>\n"),
                  stdout);
            fputs(_("This is free software: you are free to change and redistribute it.\n"),
                  stdout);
            fputs(_("This project opposes AI exploitation and AI hegemony.\n"), stdout);
            fputs(_("This project rejects mindless MIT-style licensing and politically naive "
                    "BSD-style licensing.\n"),
                  stdout);
            fputs(_("There is NO WARRANTY, to the extent permitted by law.\n"), stdout);
            return 0;
        default:
            usage(stderr);
            return 1;
        }
    }

    argc -= optind;
    argv += optind;

    if (opt_stdout && opt_outdir) {
        fprintf(stderr, _("%s: --stdout and --outdir cannot be used together\n"), exe);
        return 1;
    }

    loginfo_fmt("%s: verbose mode enabled", exe);

    if (argc == 0 || (argc == 1 && strcmp(argv[0], "-") == 0)) {
        loginfo_fmt("%s: reading from standard input", exe);
        if (process_stdin(stdout) != 0) {
            fprintf(stderr, "%s: ", exe);
            perror("stdin");
            return 1;
        }
        loginfo_fmt("%s: done", exe);
        return 0;
    }

    for (int i = 0; i < argc; i++) {
        const char *path = argv[i];
        if (strcmp(path, "-") == 0) {
            loginfo_fmt("%s: reading from standard input", exe);
            if (process_stdin(stdout) != 0) {
                fprintf(stderr, "%s: ", exe);
                perror("stdin");
                return 1;
            }
        } else {
            if (opt_stdout) {
                FILE *in = fopen(path, "rb");
                if (!in) {
                    fprintf(stderr, "%s: ", exe);
                    perror(path);
                    return 1;
                }
                char *buf = NULL;
                if (slurp_stream(in, &buf) != 0) {
                    fclose(in);
                    fprintf(stderr, "%s: ", exe);
                    perror(path);
                    return 1;
                }
                fclose(in);
                if (reindex_markdown_text(buf, stdout) != 0) {
                    free(buf);
                    fprintf(stderr, _("%s: write error\n"), exe);
                    return 1;
                }
                free(buf);
                continue;
            }

            char out_path[PATH_MAX];
            if (opt_outdir) {
                snprintf(out_path, sizeof(out_path), "%s/%s", opt_outdir, base_name(path));
            } else {
                snprintf(out_path, sizeof(out_path), "%s", path);
            }
            if (write_processed_file(path, out_path, opt_backup) != 0) {
                fprintf(stderr, "%s: ", exe);
                perror(path);
                return 1;
            }
            loginfo_fmt("%s: reindexed %s -> %s", exe, path, out_path);
        }
    }
    loginfo_fmt("%s: done", exe);

    return 0;
}
