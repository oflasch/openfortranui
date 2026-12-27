#include "ofui/preproc.h"

#include <string.h>

static bool is_ident_char(char ch) {
    return (ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z') || (ch >= '0' && ch <= '9') ||
           ch == '_';
}

ofui_status_t ofui_preproc_transform(const ofui_alloc_t *alloc,
                                     ofui_str_view_t input,
                                     const ofui_preproc_opts_t *opts,
                                     char **out_buf,
                                     size_t *out_len,
                                     ofui_diag_t *diag) {
    ofui_diag_clear(diag);
    if (out_buf == NULL) {
        ofui_diag_set(diag, OFUI_ERR_INVALID_ARG, 0u, 0u, 0u, "out_buf must not be NULL");
        return OFUI_ERR_INVALID_ARG;
    }
    *out_buf = NULL;
    if (out_len != NULL) {
        *out_len = 0u;
    }

    bool fixed_form = (opts != NULL && opts->fixed_form);
    char *buf = (char *)ofui_mem_alloc(alloc, input.len + 1u);
    if (buf == NULL) {
        ofui_diag_set(diag, OFUI_ERR_OUT_OF_MEMORY, 0u, 0u, 0u, "out of memory in preprocessor");
        return OFUI_ERR_OUT_OF_MEMORY;
    }

    size_t i = 0u;
    bool at_line_start = true;
    bool in_comment = false;
    char quote = '\0';

    while (i < input.len) {
        char ch = input.data[i];

        if (ch == '\n') {
            buf[i] = ch;
            at_line_start = true;
            in_comment = false;
            quote = '\0';
            i++;
            continue;
        }

        if (at_line_start && fixed_form && (ch == 'C' || ch == 'c' || ch == '*')) {
            in_comment = true;
        }
        at_line_start = false;

        if (in_comment) {
            buf[i] = ch;
            i++;
            continue;
        }

        if (quote != '\0') {
            buf[i] = ch;
            if (ch == quote) {
                if (i + 1u < input.len && input.data[i + 1u] == quote) {
                    buf[i + 1u] = quote;
                    i += 2u;
                    continue;
                }
                quote = '\0';
            }
            i++;
            continue;
        }

        if (ch == '!') {
            in_comment = true;
            buf[i] = ch;
            i++;
            continue;
        }

        if (ch == '\'' || ch == '"') {
            quote = ch;
            buf[i] = ch;
            i++;
            continue;
        }

        if (ch == '@' && i > 0u && is_ident_char(input.data[i - 1u])) {
            buf[i] = '$';
        } else {
            buf[i] = ch;
        }
        i++;
    }

    buf[input.len] = '\0';
    *out_buf = buf;
    if (out_len != NULL) {
        *out_len = input.len;
    }
    return OFUI_OK;
}
