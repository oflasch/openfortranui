#ifndef OFUI_STR_H
#define OFUI_STR_H

#include <stdbool.h>
#include <stddef.h>

typedef struct ofui_str_view {
    const char *data;
    size_t len;
} ofui_str_view_t;

ofui_str_view_t ofui_sv_from_cstr(const char *cstr);
ofui_str_view_t ofui_sv_from_parts(const char *data, size_t len);
bool ofui_sv_equals(ofui_str_view_t a, ofui_str_view_t b);
bool ofui_sv_equals_ci(ofui_str_view_t a, ofui_str_view_t b);
bool ofui_sv_starts_with(ofui_str_view_t sv, ofui_str_view_t prefix);
ofui_str_view_t ofui_sv_trim(ofui_str_view_t sv);
size_t ofui_sv_copy_to_buf(ofui_str_view_t sv, char *dst, size_t dst_cap);

#endif /* OFUI_STR_H */
