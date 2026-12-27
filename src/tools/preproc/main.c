#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "ofui/preproc.h"

static int run_preproc_file(const char *in_path, const char *out_path, bool fixed_form) {
    FILE *fin = fopen(in_path, "rb");
    if (fin == NULL) {
        fprintf(stderr, "ofui-preproc: cannot open input '%s'\n", in_path);
        return 1;
    }
    fseek(fin, 0, SEEK_END);
    long sz = ftell(fin);
    fseek(fin, 0, SEEK_SET);
    size_t len = sz > 0 ? (size_t)sz : 0u;
    char *buf = (char *)malloc(len + 1u);
    size_t rd = len > 0u ? fread(buf, 1u, len, fin) : 0u;
    fclose(fin);
    buf[rd] = '\0';

    ofui_preproc_opts_t opts = {fixed_form};
    ofui_diag_t diag;
    char *out = NULL;
    size_t out_len = 0u;
    (void)ofui_preproc_transform(NULL, ofui_sv_from_parts(buf, rd), &opts, &out, &out_len, &diag);
    free(buf);

    FILE *fout = out_path != NULL ? fopen(out_path, "wb") : stdout;
    if (fout == NULL) {
        fprintf(stderr, "ofui-preproc: cannot open output '%s'\n", out_path);
        ofui_mem_free(NULL, out);
        return 1;
    }
    if (out_len > 0u) {
        fwrite(out, 1u, out_len, fout);
    }
    if (out_path != NULL) {
        fclose(fout);
    }
    ofui_mem_free(NULL, out);
    return 0;
}

int main(int argc, char **argv) {
    bool fixed = false;
    const char *in_path = NULL;
    const char *out_path = NULL;
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--fixed") == 0) {
            fixed = true;
        } else if (strcmp(argv[i], "-o") == 0 && i + 1 < argc) {
            out_path = argv[++i];
        } else {
            in_path = argv[i];
        }
    }
    if (in_path == NULL) {
        fprintf(stderr, "Usage: ofui-preproc [--fixed] [-o out.f90] input.f90\n");
        return 2;
    }
    return run_preproc_file(in_path, out_path, fixed);
}
