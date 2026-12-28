#ifndef OFUI_EDITOR_H
#define OFUI_EDITOR_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "ofui/status.h"
#include "ofui/str.h"

#define OFUI_EDITOR_MAX_LINES 512u
#define OFUI_EDITOR_LINE_CAP  256u
#define OFUI_EDITOR_MAX_UNDO  32u

typedef struct ofui_editor {
    char lines[OFUI_EDITOR_MAX_LINES][OFUI_EDITOR_LINE_CAP];
    size_t line_count;
    size_t cur_line;
    size_t cur_col;
    size_t top_line;
    bool modified;
    bool mark_active;
    bool mark_block;
    size_t mark_line;
    char file_path[256];
    char undo_stack[OFUI_EDITOR_MAX_UNDO][OFUI_EDITOR_LINE_CAP * 4u];
    size_t undo_count;
    bool has_undo;
} ofui_editor_t;

void ofui_editor_init(ofui_editor_t *ed);
ofui_editor_t *ofui_editor_default_get(void);
void ofui_editor_default_reset(void);

ofui_status_t ofui_editor_load_file(ofui_editor_t *ed, const char *path);
ofui_status_t ofui_editor_save_file(ofui_editor_t *ed, const char *path);
void ofui_editor_set_text(ofui_editor_t *ed, const char *text);
void ofui_editor_apply_user_text(ofui_editor_t *ed, const char *text);
size_t ofui_editor_get_text(const ofui_editor_t *ed, char *out_buf, size_t cap);

void ofui_editor_insert(ofui_editor_t *ed, const char *text);
void ofui_editor_delete_lines(ofui_editor_t *ed, size_t count);
bool ofui_editor_find(ofui_editor_t *ed, const char *needle);
bool ofui_editor_find_replace(ofui_editor_t *ed, const char *needle, const char *replacement);
void ofui_editor_advance(ofui_editor_t *ed, int32_t delta);
void ofui_editor_scroll(ofui_editor_t *ed, int32_t delta);
void ofui_editor_set_top_line(ofui_editor_t *ed, size_t line_1based);
void ofui_editor_move_home(ofui_editor_t *ed);
void ofui_editor_move_end(ofui_editor_t *ed);
void ofui_editor_move_tof(ofui_editor_t *ed);
void ofui_editor_move_bof(ofui_editor_t *ed);
void ofui_editor_mark_open(ofui_editor_t *ed, bool block_mode);
void ofui_editor_mark_close(ofui_editor_t *ed);
void ofui_editor_undo(ofui_editor_t *ed);

#endif /* OFUI_EDITOR_H */
