#include "ofui/editor.h"

#include <stdio.h>
#include <string.h>

static ofui_editor_t g_default_editor;
static bool g_default_editor_init = false;

static void save_undo(ofui_editor_t *ed) {
    if (ed->undo_count >= OFUI_EDITOR_MAX_UNDO) {
        for (size_t i = 1u; i < OFUI_EDITOR_MAX_UNDO; i++) {
            memcpy(ed->undo_stack[i - 1u], ed->undo_stack[i], sizeof(ed->undo_stack[0]));
        }
        ed->undo_count = OFUI_EDITOR_MAX_UNDO - 1u;
    }
    (void)ofui_editor_get_text(ed, ed->undo_stack[ed->undo_count],
                               sizeof(ed->undo_stack[0]));
    ed->undo_count++;
    ed->has_undo = true;
}

void ofui_editor_init(ofui_editor_t *ed) {
    if (ed == NULL) {
        return;
    }
    memset(ed, 0, sizeof(*ed));
    ed->line_count = 1u;
}

ofui_editor_t *ofui_editor_default_get(void) {
    if (!g_default_editor_init) {
        ofui_editor_init(&g_default_editor);
        g_default_editor_init = true;
    }
    return &g_default_editor;
}

void ofui_editor_default_reset(void) {
    ofui_editor_init(&g_default_editor);
    g_default_editor_init = true;
}

void ofui_editor_set_text(ofui_editor_t *ed, const char *text) {
    if (ed == NULL || text == NULL) {
        return;
    }
    ed->line_count = 0u;
    const char *p = text;
    while (ed->line_count < OFUI_EDITOR_MAX_LINES) {
        const char *nl = strchr(p, '\n');
        size_t len = (nl != NULL) ? (size_t)(nl - p) : strlen(p);
        if (len > 0u && p[len - 1u] == '\r') {
            len--;
        }
        if (len >= OFUI_EDITOR_LINE_CAP) {
            len = OFUI_EDITOR_LINE_CAP - 1u;
        }
        if (len > 0u) {
            memcpy(ed->lines[ed->line_count], p, len);
        }
        ed->lines[ed->line_count][len] = '\0';
        ed->line_count++;
        if (nl == NULL) {
            break;
        }
        p = nl + 1;
    }
    ed->cur_line = 0u;
    ed->cur_col = 0u;
    ed->top_line = 0u;
}

void ofui_editor_apply_user_text(ofui_editor_t *ed, const char *text) {
    if (ed == NULL || text == NULL) {
        return;
    }
    char cur[OFUI_EDITOR_LINE_CAP * 4u];
    (void)ofui_editor_get_text(ed, cur, sizeof(cur));
    if (strcmp(cur, text) == 0) {
        return;
    }
    save_undo(ed);
    ofui_editor_set_text(ed, text);
    ed->modified = true;
}

size_t ofui_editor_get_text(const ofui_editor_t *ed, char *out_buf, size_t cap) {
    if (ed == NULL || out_buf == NULL || cap == 0u) {
        return 0u;
    }
    size_t pos = 0u;
    for (size_t i = 0u; i < ed->line_count && pos + 1u < cap; i++) {
        if (i > 0u) {
            out_buf[pos++] = '\n';
        }
        size_t len = strlen(ed->lines[i]);
        size_t avail = cap - 1u - pos;
        if (len > avail) {
            len = avail;
        }
        if (len > 0u) {
            memcpy(out_buf + pos, ed->lines[i], len);
            pos += len;
        }
    }
    out_buf[pos] = '\0';
    return pos;
}

ofui_status_t ofui_editor_load_file(ofui_editor_t *ed, const char *path) {
    if (ed == NULL || path == NULL || path[0] == '\0') {
        return OFUI_ERR_INVALID_ARG;
    }
    FILE *fp = fopen(path, "rb");
    if (fp == NULL) {
        return OFUI_ERR_NOT_FOUND;
    }
    ofui_sv_copy_to_buf(ofui_sv_from_cstr(path), ed->file_path, sizeof(ed->file_path));
    char buf[4096];
    size_t n = fread(buf, 1u, sizeof(buf) - 1u, fp);
    fclose(fp);
    buf[n] = '\0';
    ofui_editor_set_text(ed, buf);
    ed->modified = false;
    return OFUI_OK;
}

ofui_status_t ofui_editor_save_file(ofui_editor_t *ed, const char *path) {
    if (ed == NULL) {
        return OFUI_ERR_INVALID_ARG;
    }
    const char *target = (path != NULL && path[0] != '\0') ? path : ed->file_path;
    if (target[0] == '\0') {
        return OFUI_ERR_INVALID_ARG;
    }
    ofui_sv_copy_to_buf(ofui_sv_from_cstr(target), ed->file_path, sizeof(ed->file_path));
    FILE *fp = fopen(target, "wb");
    if (fp == NULL) {
        return OFUI_ERR_BACKEND;
    }
    char buf[4096];
    size_t n = ofui_editor_get_text(ed, buf, sizeof(buf));
    if (n > 0u) {
        (void)fwrite(buf, 1u, n, fp);
    }
    fclose(fp);
    ed->modified = false;
    return OFUI_OK;
}

void ofui_editor_insert(ofui_editor_t *ed, const char *text) {
    if (ed == NULL || text == NULL) {
        return;
    }
    save_undo(ed);
    char cur[OFUI_EDITOR_LINE_CAP];
    ofui_sv_copy_to_buf(ofui_sv_from_cstr(ed->lines[ed->cur_line]), cur, sizeof(cur));
    size_t cur_len = strlen(cur);
    size_t col = ed->cur_col <= cur_len ? ed->cur_col : cur_len;
    size_t ins_len = strlen(text);
    char next[OFUI_EDITOR_LINE_CAP];
    size_t out_pos = 0u;
    for (size_t i = 0u; i < col; i++) {
        next[out_pos++] = cur[i];
    }
    for (size_t i = 0u; i < ins_len && out_pos + 1u < sizeof(next); i++) {
        next[out_pos++] = text[i];
    }
    for (size_t i = col; i < cur_len && out_pos + 1u < sizeof(next); i++) {
        next[out_pos++] = cur[i];
    }
    next[out_pos] = '\0';
    memcpy(ed->lines[ed->cur_line], next, out_pos + 1u);
    ed->cur_col = col + ins_len;
    ed->modified = true;
}

void ofui_editor_delete_lines(ofui_editor_t *ed, size_t count) {
    if (ed == NULL || count == 0u) {
        return;
    }
    save_undo(ed);
    size_t del = count;
    if (ed->cur_line + del > ed->line_count) {
        del = ed->line_count - ed->cur_line;
    }
    for (size_t i = ed->cur_line; i + del < ed->line_count; i++) {
        memcpy(ed->lines[i], ed->lines[i + del], OFUI_EDITOR_LINE_CAP);
    }
    ed->line_count -= del;
    if (ed->line_count == 0u) {
        ed->line_count = 1u;
        ed->lines[0][0] = '\0';
    }
    if (ed->cur_line >= ed->line_count) {
        ed->cur_line = ed->line_count - 1u;
    }
    ed->cur_col = 0u;
    ed->modified = true;
}

bool ofui_editor_find(ofui_editor_t *ed, const char *needle) {
    if (ed == NULL || needle == NULL || needle[0] == '\0') {
        return false;
    }
    for (size_t i = 0u; i < ed->line_count; i++) {
        const char *hit = strstr(ed->lines[i], needle);
        if (hit != NULL) {
            ed->cur_line = i;
            ed->cur_col = (size_t)(hit - ed->lines[i]);
            return true;
        }
    }
    return false;
}

bool ofui_editor_find_replace(ofui_editor_t *ed, const char *needle, const char *replacement) {
    if (ed == NULL || needle == NULL || replacement == NULL || !ofui_editor_find(ed, needle)) {
        return false;
    }
    save_undo(ed);
    const char *src = ed->lines[ed->cur_line];
    size_t nlen = strlen(needle);
    size_t rlen = strlen(replacement);
    size_t slen = strlen(src);
    char dst[OFUI_EDITOR_LINE_CAP];
    size_t pos = 0u;
    for (size_t i = 0u; i < ed->cur_col; i++) {
        dst[pos++] = src[i];
    }
    for (size_t i = 0u; i < rlen && pos + 1u < sizeof(dst); i++) {
        dst[pos++] = replacement[i];
    }
    for (size_t i = ed->cur_col + nlen; i < slen && pos + 1u < sizeof(dst); i++) {
        dst[pos++] = src[i];
    }
    dst[pos] = '\0';
    memcpy(ed->lines[ed->cur_line], dst, pos + 1u);
    ed->modified = true;
    return true;
}

void ofui_editor_advance(ofui_editor_t *ed, int32_t delta) {
    if (ed == NULL) {
        return;
    }
    int64_t next = (int64_t)ed->cur_line + (int64_t)delta;
    if (next < 0) {
        next = 0;
    }
    if ((size_t)next >= ed->line_count) {
        next = (int64_t)(ed->line_count - 1u);
    }
    ed->cur_line = (size_t)next;
}

void ofui_editor_scroll(ofui_editor_t *ed, int32_t delta) {
    if (ed == NULL) {
        return;
    }
    int64_t next = (int64_t)ed->top_line + (int64_t)delta;
    if (next < 0) {
        next = 0;
    }
    if ((size_t)next >= ed->line_count) {
        next = (int64_t)(ed->line_count - 1u);
    }
    ed->top_line = (size_t)next;
}

void ofui_editor_set_top_line(ofui_editor_t *ed, size_t line_1based) {
    if (ed == NULL) {
        return;
    }
    size_t idx = (line_1based > 0u) ? (line_1based - 1u) : 0u;
    if (idx >= ed->line_count) {
        idx = ed->line_count - 1u;
    }
    ed->top_line = idx;
}

void ofui_editor_move_home(ofui_editor_t *ed) {
    if (ed != NULL) {
        ed->cur_col = 0u;
    }
}

void ofui_editor_move_end(ofui_editor_t *ed) {
    if (ed != NULL) {
        ed->cur_col = strlen(ed->lines[ed->cur_line]);
    }
}

void ofui_editor_move_tof(ofui_editor_t *ed) {
    if (ed != NULL) {
        ed->cur_line = 0u;
        ed->cur_col = 0u;
        ed->top_line = 0u;
    }
}

void ofui_editor_move_bof(ofui_editor_t *ed) {
    if (ed != NULL) {
        ed->cur_line = ed->line_count - 1u;
        ed->cur_col = strlen(ed->lines[ed->cur_line]);
    }
}

void ofui_editor_mark_open(ofui_editor_t *ed, bool block_mode) {
    if (ed != NULL) {
        ed->mark_active = true;
        ed->mark_block = block_mode;
        ed->mark_line = ed->cur_line;
    }
}

void ofui_editor_mark_close(ofui_editor_t *ed) {
    if (ed != NULL) {
        ed->mark_active = false;
    }
}

void ofui_editor_undo(ofui_editor_t *ed) {
    if (ed == NULL || ed->undo_count == 0u) {
        return;
    }
    ed->undo_count--;
    ed->has_undo = (ed->undo_count > 0u);
    char snap[OFUI_EDITOR_LINE_CAP * 4u];
    memcpy(snap, ed->undo_stack[ed->undo_count], sizeof(snap));
    ofui_editor_set_text(ed, snap);
    ed->modified = true;
}
