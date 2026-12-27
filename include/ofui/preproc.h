#ifndef OFUI_PREPROC_H
#define OFUI_PREPROC_H

#include <stdbool.h>
#include <stddef.h>

#include "ofui/alloc.h"
#include "ofui/status.h"
#include "ofui/str.h"

typedef struct ofui_preproc_opts {
    bool fixed_form;
} ofui_preproc_opts_t;

ofui_status_t ofui_preproc_transform(const ofui_alloc_t *alloc,
                                     ofui_str_view_t input,
                                     const ofui_preproc_opts_t *opts,
                                     char **out_buf,
                                     size_t *out_len,
                                     ofui_diag_t *diag);

#endif /* OFUI_PREPROC_H */
