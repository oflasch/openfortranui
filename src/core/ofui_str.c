#include "ofui/str.h"

#include <string.h>

static char ascii_tolower(char ch) {
    if (ch >= 'A' && ch <= 'Z') {
        return (char)(ch + ('a' - 'A'));
    }
    return ch;
}

static bool ascii_isspace(char ch) {
    return ch == ' ' || ch == '\t' || ch == '\r' || ch == '\n';
}

ofui_str_view_t ofui_sv_from_cstr(const char *cstr) {
    if (cstr == NULL) {
        ofui_str_view_t empty = {NULL, 0u};
        return empty;
    }
    ofui_str_view_t sv = {cstr, strlen(cstr)};
    return sv;
}

ofui_str_view_t ofui_sv_from_parts(const char *data, size_t len) {
    if (data == NULL) {
        ofui_str_view_t empty = {NULL, 0u};
        return empty;
    }
    ofui_str_view_t sv = {data, len};
    return sv;
}

bool ofui_sv_equals(ofui_str_view_t a, ofui_str_view_t b) {
    if (a.len != b.len) {
        return false;
    }
    if (a.len == 0u) {
        return true;
    }
    return memcmp(a.data, b.data, a.len) == 0;
}

bool ofui_sv_equals_ci(ofui_str_view_t a, ofui_str_view_t b) {
    if (a.len != b.len) {
        return false;
    }
    for (size_t i = 0u; i < a.len; i++) {
        if (ascii_tolower(a.data[i]) != ascii_tolower(b.data[i])) {
            return false;
        }
    }
    return true;
}

bool ofui_sv_starts_with(ofui_str_view_t sv, ofui_str_view_t prefix) {
    if (prefix.len > sv.len) {
        return false;
    }
    if (prefix.len == 0u) {
        return true;
    }
    return memcmp(sv.data, prefix.data, prefix.len) == 0;
}

ofui_str_view_t ofui_sv_trim(ofui_str_view_t sv) {
    size_t start = 0u;
    size_t end = sv.len;
    while (start < end && ascii_isspace(sv.data[start])) {
        start++;
    }
    while (end > start && ascii_isspace(sv.data[end - 1u])) {
        end--;
    }
    ofui_str_view_t out = {sv.data + start, end - start};
    return out;
}

size_t ofui_sv_copy_to_buf(ofui_str_view_t sv, char *dst, size_t dst_cap) {
    if (dst == NULL || dst_cap == 0u) {
        return 0u;
    }
    size_t copy_len = sv.len;
    if (copy_len >= dst_cap) {
        copy_len = dst_cap - 1u;
    }
    if (copy_len > 0u) {
        memcpy(dst, sv.data, copy_len);
    }
    dst[copy_len] = '\0';
    return copy_len;
}
