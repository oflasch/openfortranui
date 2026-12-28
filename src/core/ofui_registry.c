#include "ofui/registry.h"

#include <string.h>

#include "ofui/editor.h"
#include "ofui/gl_print.h"
#include "ofui/runtime.h"
#include "ofui/services.h"

/* All 132 cross-platform official ClearWin+ %xx format codes */
static const ofui_fmt_spec_t k_official_formats[] = {
    {"ac", OFUI_FMT_CHROME, "Accelerator Key"},
    {"ap", OFUI_FMT_LAYOUT, "Absolute Position"},
    {"aw", OFUI_FMT_WINDOW, "Attach MDI Child Window"},
    {"bb", OFUI_FMT_BUTTON, "Revised Button"},
    {"bc", OFUI_FMT_STYLE, "Button Background Colour"},
    {"bd", OFUI_FMT_LAYOUT, "Borders"},
    {"bf", OFUI_FMT_STYLE, "Bold Font"},
    {"bg", OFUI_FMT_STYLE, "Background Colour"},
    {"bi", OFUI_FMT_BUTTON, "Button Icon"},
    {"bk", OFUI_FMT_WINDOW, "Right-click Callback"},
    {"bm", OFUI_FMT_GRAPHICS, "Bitmap"},
    {"bn", OFUI_FMT_BUTTON, "Split Button"},
    {"br", OFUI_FMT_CONTAINER, "Bar / Progress Bar"},
    {"bt", OFUI_FMT_BUTTON, "Button"},
    {"bv", OFUI_FMT_CONTAINER, "Branch View"},
    {"bx", OFUI_FMT_LAYOUT, "Grey Bar"},
    {"ca", OFUI_FMT_WINDOW, "Caption"},
    {"cb", OFUI_FMT_LAYOUT, "Close Box"},
    {"cc", OFUI_FMT_WINDOW, "Control Closure"},
    {"ch", OFUI_FMT_WINDOW, "Child Window"},
    {"cl", OFUI_FMT_GRAPHICS, "Colour Palette"},
    {"cn", OFUI_FMT_STYLE, "Centre"},
    {"co", OFUI_FMT_EDIT, "Options for Edit"},
    {"cu", OFUI_FMT_SERVICE, "Cursor"},
    {"cv", OFUI_FMT_EDIT, "Control Variable"},
    {"cw", OFUI_FMT_WINDOW, "ClearWin Window"},
    {"dc", OFUI_FMT_SERVICE, "Default Cursor"},
    {"dd", OFUI_FMT_EDIT, "Spin for Integer"},
    {"de", OFUI_FMT_EDIT, "Disable"},
    {"df", OFUI_FMT_EDIT, "Spin for Float"},
    {"dl", OFUI_FMT_SERVICE, "Timer"},
    {"dp", OFUI_FMT_CONTAINER, "Integer parameter"},
    {"dr", OFUI_FMT_SERVICE, "OnDragDrop Callback"},
    {"dy", OFUI_FMT_LAYOUT, "Vertical Displacement"},
    {"eb", OFUI_FMT_EDIT, "Edit Box"},
    {"el", OFUI_FMT_CONTAINER, "Editable Combo Box"},
    {"em", OFUI_FMT_CHROME, "Enhanced Menu"},
    {"ep", OFUI_FMT_CONTAINER, "Enumerated parameter"},
    {"eq", OFUI_FMT_DISPLAY, "Equation"},
    {"es", OFUI_FMT_WINDOW, "Escape Closes"},
    {"fb", OFUI_FMT_STYLE, "Button Font"},
    {"fd", OFUI_FMT_STYLE, "Standard Font"},
    {"ff", OFUI_FMT_LAYOUT, "Form Feed"},
    {"fl", OFUI_FMT_EDIT, "Float Limit"},
    {"fn", OFUI_FMT_STYLE, "Font"},
    {"fp", OFUI_FMT_CONTAINER, "Floating point parameter"},
    {"fr", OFUI_FMT_WINDOW, "MDI Frame"},
    {"fs", OFUI_FMT_SERVICE, "Directory for File Dialog"},
    {"ft", OFUI_FMT_SERVICE, "Filter for File Dialog"},
    {"ga", OFUI_FMT_LAYOUT, "Gang Controls"},
    {"gb", OFUI_FMT_LAYOUT, "Group box"},
    {"gd", OFUI_FMT_CONTAINER, "Grid"},
    {"gi", OFUI_FMT_GRAPHICS, "GIF"},
    {"gp", OFUI_FMT_WINDOW, "Window Position"},
    {"gr", OFUI_FMT_GRAPHICS, "Graphics Region"},
    {"he", OFUI_FMT_SERVICE, "Help Location"},
    {"ht", OFUI_FMT_DISPLAY, "Hypertext"},
    {"hx", OFUI_FMT_CONTAINER, "Horizontal Scroll Bar"},
    {"ib", OFUI_FMT_BUTTON, "Image Button"},
    {"ic", OFUI_FMT_DISPLAY, "Icon"},
    {"id", OFUI_FMT_BUTTON, "Identify a button"},
    {"if", OFUI_FMT_EDIT, "Initial Focus"},
    {"il", OFUI_FMT_EDIT, "Integer Limit"},
    {"it", OFUI_FMT_STYLE, "Italic"},
    {"ld", OFUI_FMT_DISPLAY, "LED"},
    {"ln", OFUI_FMT_LAYOUT, "Etched Line"},
    {"ls", OFUI_FMT_CONTAINER, "List Box or Combo Box"},
    {"lv", OFUI_FMT_CONTAINER, "List View"},
    {"lw", OFUI_FMT_WINDOW, "Leave Window Open"},
    {"mb", OFUI_FMT_CHROME, "Multi-button Toolbar"},
    {"mi", OFUI_FMT_WINDOW, "Minimised Icon"},
    {"mn", OFUI_FMT_CHROME, "Menu"},
    {"ms", OFUI_FMT_CONTAINER, "Multi-select Box"},
    {"mv", OFUI_FMT_WINDOW, "OnMove Callback"},
    {"nd", OFUI_FMT_LAYOUT, "No Down Slide"},
    {"nl", OFUI_FMT_LAYOUT, "Newline"},
    {"nr", OFUI_FMT_LAYOUT, "No Right Slide"},
    {"nw", OFUI_FMT_WINDOW, "Change Window Properties"},
    {"ob", OFUI_FMT_LAYOUT, "Open Box"},
    {"og", OFUI_FMT_GRAPHICS, "OpenGL Graphics Region"},
    {"pb", OFUI_FMT_CONTAINER, "Parameter Box"},
    {"pd", OFUI_FMT_DISPLAY, "Sterling Pound"},
    {"pl", OFUI_FMT_GRAPHICS, "SIMPLEPLOT Graphics Region"},
    {"pm", OFUI_FMT_CHROME, "Popup Menu"},
    {"ps", OFUI_FMT_CONTAINER, "Property Sheet Container"},
    {"pv", OFUI_FMT_LAYOUT, "Pivot"},
    {"rb", OFUI_FMT_BUTTON, "Radio Button or Check box"},
    {"rc", OFUI_FMT_SERVICE, "Register Command"},
    {"rd", OFUI_FMT_EDIT, "Edit Integer"},
    {"re", OFUI_FMT_EDIT, "Multiline Edit Box"},
    {"rf", OFUI_FMT_EDIT, "Edit Floating Point"},
    {"rj", OFUI_FMT_STYLE, "Right Justify"},
    {"rp", OFUI_FMT_LAYOUT, "Relative Position"},
    {"rs", OFUI_FMT_EDIT, "Edit String"},
    {"sb", OFUI_FMT_CHROME, "Status Bar"},
    {"sc", OFUI_FMT_WINDOW, "OnShow Callback"},
    {"sd", OFUI_FMT_STYLE, "Subscript"},
    {"sf", OFUI_FMT_STYLE, "Standard Font"},
    {"sh", OFUI_FMT_CONTAINER, "Property Sheet"},
    {"si", OFUI_FMT_DISPLAY, "Standard Icon"},
    {"sl", OFUI_FMT_CONTAINER, "Slider"},
    {"sp", OFUI_FMT_WINDOW, "Window Position"},
    {"ss", OFUI_FMT_SERVICE, "Use INI file"},
    {"st", OFUI_FMT_DISPLAY, "Variable String"},
    {"su", OFUI_FMT_STYLE, "Superscript"},
    {"sy", OFUI_FMT_WINDOW, "Dialog Style"},
    {"sz", OFUI_FMT_WINDOW, "Window Size"},
    {"ta", OFUI_FMT_LAYOUT, "Next Tabstop"},
    {"tb", OFUI_FMT_BUTTON, "Bitmap Button"},
    {"tc", OFUI_FMT_STYLE, "Text Colour"},
    {"th", OFUI_FMT_SERVICE, "Tooltip Help"},
    {"tl", OFUI_FMT_LAYOUT, "Tab Locations"},
    {"tp", OFUI_FMT_CONTAINER, "Text parameter"},
    {"ts", OFUI_FMT_STYLE, "Text Size"},
    {"tt", OFUI_FMT_CHROME, "Textual Toolbar"},
    {"tv", OFUI_FMT_CONTAINER, "Tree Control"},
    {"tx", OFUI_FMT_DISPLAY, "Text Array"},
    {"ty", OFUI_FMT_DISPLAY, "Text Array Background"},
    {"ud", OFUI_FMT_SERVICE, "User data"},
    {"ul", OFUI_FMT_STYLE, "Underlined"},
    {"up", OFUI_FMT_CONTAINER, "User callback parameter"},
    {"uw", OFUI_FMT_WINDOW, "Include Window"},
    {"vx", OFUI_FMT_CONTAINER, "Vertical Scrollbar"},
    {"wc", OFUI_FMT_DISPLAY, "Display Character"},
    {"wd", OFUI_FMT_DISPLAY, "Display Integer"},
    {"we", OFUI_FMT_DISPLAY, "Display Real E"},
    {"wf", OFUI_FMT_DISPLAY, "Display Real F"},
    {"wg", OFUI_FMT_DISPLAY, "Display Real G"},
    {"wp", OFUI_FMT_GRAPHICS, "Wallpaper bitmap"},
    {"ws", OFUI_FMT_DISPLAY, "Display String"},
    {"ww", OFUI_FMT_WINDOW, "Window Style"},
    {"wx", OFUI_FMT_DISPLAY, "Write Hex"}
};

/* All 63 cross-platform official CLEARWIN_INFO@ keys */
static const char *const k_official_info_keys[] = {
    "ACTION_X", "ACTION_Y", "ACTIVE_EDIT_BOX", "BUTTON_NUMBER",
    "COLUMN_NUMBER", "DRAGGED_ICON", "DROPPED_COUNT", "DROPPED_CURRENT",
    "DROPPED_ICON", "EDITABLE_LISTBOX_INDEX", "EDIT_KEY", "FILTER_ITEM_SELECTED",
    "GAINING_FOCUS", "GIF_MOUSE_X", "GIF_MOUSE_Y", "GRAPHICS_DEPTH",
    "GRAPHICS_MOUSE_FLAGS", "GRAPHICS_MOUSEWHEEL_ROTATION", "GRAPHICS_MOUSE_X",
    "GRAPHICS_MOUSE_Y", "GRAPHICS_RESIZING", "GRAPHICS_WIDTH", "INTERMEDIATE_SCROLL",
    "KEYBOARD_KEY", "LATEST_VARIABLE", "LISTBOX_ITEM_SELECTED", "LOSING_FOCUS",
    "MAX_GRAPHS_PER_PLOT", "OPENGL_ALIVE", "OPENGL_DEPTH", "OPENGL_WIDTH",
    "PIXELS_PER_H_UNIT", "PIXELS_PER_V_UNIT", "POPUP_X", "POPUP_Y",
    "PRINTER_COLLATE", "PRINTER_COPIES", "PRINTER_DEFAULT_FROM_PAGE",
    "PRINTER_DEFAULT_MAX_PAGE", "PRINTER_DEFAULT_MIN_PAGE", "PRINTER_DEFAULT_TO_PAGE",
    "PRINTER_FIRST_PAGE", "PRINTER_LAST_PAGE", "PRINTER_PAGENUMBERS",
    "PRINTER_SELECTION", "ROW_NUMBER", "SCREEN_DEPTH", "SCREEN_NUM_COLOURS",
    "SCREEN_WIDTH", "SHEET_NO", "SPIN_CONTROL_USED", "SYSTEM_FONT_HEIGHT",
    "TEXT_ARRAY_CHAR", "TEXT_ARRAY_DEPTH", "TEXT_ARRAY_HEIGHT",
    "TEXT_ARRAY_MOUSE_FLAGS", "TEXT_ARRAY_RESIZING", "TEXT_ARRAY_WIDTH",
    "TEXT_ARRAY_X", "TEXT_ARRAY_Y", "TREEVIEW_ITEM_SELECTED",
    "USER_DATA", "USER_WINDOW_DATA"
};

/* All 13 cross-platform official CLEARWIN_STRING@ keys */
static const char *const k_official_string_keys[] = {
    "CALLBACK_REASON", "CHECKING_DIRECTORY", "CURRENT_MENU_ITEM",
    "CURRENT_TEXT_DOCUMENT", "CURRENT_TEXT_ITEM", "CURRENT_TEXT_TITLE",
    "CURRENT_URL", "DROPPED_FILE", "EDITED_TEXT", "ERROR_REPORT",
    "FILE_FOUND", "FIND_FILE_CALLBACK_REASON", "PRINTER_DOCUMENT"
};

/* All 63 cross-platform official CALLBACK_REASON values */
static const char *const k_official_cb_reasons[] = {
    "ACCELERATOR", "BEGIN_DRAG", "BEGIN_EDIT", "BUTTON_PRESS",
    "CHECKBOX_CHANGE", "CLOSEUP", "COLOURING", "DATA_ALTERATION",
    "DIRTY", "DO_COMMAND", "DRAG_AND_DROP", "DROP_TARGET",
    "DROPDOWN", "DROPPED_FILE", "EDIT_KEY_DOWN", "END_DRAG",
    "END_EDIT", "ENUMERATED_PARAMETER", "FILE_OPEN", "GAINING_FOCUS",
    "HSCROLL", "HYPERTEXT_CHANGE", "HYPERTEXT_LINK", "ITEM_DOUBLE_CLICKED",
    "ITEM_EXPANDED", "ITEM_SELECTED", "KEY_DOWN", "LEFT_MOUSE_PRESS",
    "LOSING_FOCUS", "MB_COMMAND", "MB_CUSTOMISE?", "MB_DELETE?",
    "MB_DROPDOWN?", "MB_HELP", "MB_INSERT?", "MDI_PAGE_TURN",
    "MENU_SELECTION", "MOUSE_CLICK", "MOUSE_ENTER", "MOUSE_LEAVE",
    "MOUSE_LEFT_CLICK", "MOUSE_LEFT_RELEASE", "MOUSE_DOUBLE_CLICK",
    "MOUSE_MIDDLE_CLICK", "MOUSE_MIDDLE_RELEASE", "MOUSE_MOVE",
    "MOUSE_RIGHT_CLICK", "MOUSE_RIGHT_RELEASE", "PLOT_ADJUST",
    "RESIZE", "SCROLL", "SET_SELECTION", "SETUP", "SIZE_ADJUST",
    "STRING_CHANGE", "TIMER", "USER_PARAMETER", "VSCROLL",
    "WINDOW_CLOSE", "WINDOW_CLOSED", "WINDOW_STARTUP", "+", "?"
};

/* All 39 cross-platform official Standard Callbacks */
static const char *const k_official_std_cbs[] = {
    "ABOUT", "BEEP", "CASCADE", "CONFIRM_EXIT",
    "COPY", "CUT", "PASTE", "COPY_TEXT", "CONTINUE",
    "EDIT_FILE_OPEN", "EDIT_FILE", "EDIT_FILE_SAVE", "EDIT_FILE_SAVE_AS",
    "EDIT_UNDO", "EXIT", "DEC", "FATAL",
    "FILE_OPENR", "FILE_OPENW", "GPRINTER_OPEN",
    "HELP_CONTENTS", "HELP_LOOKUP", "INC", "INTERNET_HYPERLINK",
    "MINIMISE", "MAXIMISE", "RESTORE", "PRINT_ABORT",
    "PRINTER_OPEN", "PRINTER_OPEN1", "PRINTER_SELECT", "PRINTER_SETUP",
    "SELECT_ALL", "SET", "SETF", "SOUND", "STOP",
    "SUPER_MAXIMISE", "TEXT", "TEXT_HISTORY",
    "TILE_HORIZONTALLY", "TILE_VERTICALLY", "TOGGLE", "+"
};

static ofui_kv_store_t g_default_kv;
static bool g_default_kv_init = false;

const ofui_fmt_spec_t *ofui_fmt_lookup(const char *code) {
    if (code == NULL) {
        return NULL;
    }
    size_t n = sizeof(k_official_formats) / sizeof(k_official_formats[0]);
    for (size_t i = 0u; i < n; i++) {
        if (strcmp(k_official_formats[i].code, code) == 0) {
            return &k_official_formats[i];
        }
    }
    return NULL;
}

size_t ofui_fmt_count(void) {
    return sizeof(k_official_formats) / sizeof(k_official_formats[0]);
}

const ofui_fmt_spec_t *ofui_fmt_at(size_t index) {
    if (index >= ofui_fmt_count()) {
        return NULL;
    }
    return &k_official_formats[index];
}

static bool sv_in_list(ofui_str_view_t key, const char *const *list, size_t n) {
    for (size_t i = 0u; i < n; i++) {
        if (ofui_sv_equals_ci(key, ofui_sv_from_cstr(list[i]))) {
            return true;
        }
    }
    return false;
}

bool ofui_info_key_is_official(ofui_str_view_t key) {
    return sv_in_list(key, k_official_info_keys,
                      sizeof(k_official_info_keys) / sizeof(k_official_info_keys[0]));
}

size_t ofui_info_key_count(void) {
    return sizeof(k_official_info_keys) / sizeof(k_official_info_keys[0]);
}

const char *ofui_info_key_at(size_t index) {
    if (index >= ofui_info_key_count()) {
        return NULL;
    }
    return k_official_info_keys[index];
}

bool ofui_string_key_is_official(ofui_str_view_t key) {
    return sv_in_list(key, k_official_string_keys,
                      sizeof(k_official_string_keys) / sizeof(k_official_string_keys[0]));
}

size_t ofui_string_key_count(void) {
    return sizeof(k_official_string_keys) / sizeof(k_official_string_keys[0]);
}

const char *ofui_string_key_at(size_t index) {
    if (index >= ofui_string_key_count()) {
        return NULL;
    }
    return k_official_string_keys[index];
}

bool ofui_cb_reason_is_official(ofui_str_view_t reason) {
    return sv_in_list(reason, k_official_cb_reasons,
                      sizeof(k_official_cb_reasons) / sizeof(k_official_cb_reasons[0]));
}

size_t ofui_cb_reason_count(void) {
    return sizeof(k_official_cb_reasons) / sizeof(k_official_cb_reasons[0]);
}

const char *ofui_cb_reason_at(size_t index) {
    if (index >= ofui_cb_reason_count()) {
        return NULL;
    }
    return k_official_cb_reasons[index];
}

void ofui_kv_init(ofui_kv_store_t *store) {
    if (store == NULL) {
        return;
    }
    memset(store, 0, sizeof(*store));
    ofui_sv_copy_to_buf(ofui_sv_from_cstr("hide_error"), store->error_mode,
                        sizeof(store->error_mode));
    (void)ofui_kv_set_int(store, ofui_sv_from_cstr("SCREEN_WIDTH"), 1920);
    (void)ofui_kv_set_int(store, ofui_sv_from_cstr("SCREEN_DEPTH"), 1080);
    (void)ofui_kv_set_int(store, ofui_sv_from_cstr("SCREEN_NUM_COLOURS"), 16777216);
    (void)ofui_kv_set_int(store, ofui_sv_from_cstr("PIXELS_PER_H_UNIT"), 8);
    (void)ofui_kv_set_int(store, ofui_sv_from_cstr("PIXELS_PER_V_UNIT"), 16);
    (void)ofui_kv_set_int(store, ofui_sv_from_cstr("SYSTEM_FONT_HEIGHT"), 16);
    (void)ofui_kv_set_int(store, ofui_sv_from_cstr("GRAPHICS_WIDTH"), 640);
    (void)ofui_kv_set_int(store, ofui_sv_from_cstr("GRAPHICS_DEPTH"), 480);
    (void)ofui_kv_set_int(store, ofui_sv_from_cstr("OPENGL_WIDTH"), 320);
    (void)ofui_kv_set_int(store, ofui_sv_from_cstr("OPENGL_DEPTH"), 240);
    (void)ofui_kv_set_int(store, ofui_sv_from_cstr("MAX_GRAPHS_PER_PLOT"), 16);
    (void)ofui_kv_set_int(store, ofui_sv_from_cstr("SHEET_NO"), 1);
    (void)ofui_kv_set_int(store, ofui_sv_from_cstr("PRINTER_COPIES"), 1);
    (void)ofui_kv_set_int(store, ofui_sv_from_cstr("PRINTER_FIRST_PAGE"), 1);
    (void)ofui_kv_set_int(store, ofui_sv_from_cstr("PRINTER_LAST_PAGE"), 1);
    (void)ofui_kv_set_str(store, ofui_sv_from_cstr("CALLBACK_REASON"), ofui_sv_from_cstr("?"));
    (void)ofui_kv_set_str(store, ofui_sv_from_cstr("PRINTER_DOCUMENT"),
                          ofui_sv_from_cstr("ClearWin+ Output"));
}

ofui_status_t ofui_kv_set_int(ofui_kv_store_t *store, ofui_str_view_t key, int64_t val) {
    if (store == NULL || key.len == 0u) {
        return OFUI_ERR_INVALID_ARG;
    }
    for (size_t i = 0u; i < store->int_count; i++) {
        if (ofui_sv_equals_ci(ofui_sv_from_cstr(store->ints[i].key), key)) {
            store->ints[i].val = val;
            return OFUI_OK;
        }
    }
    if (store->int_count >= OFUI_KV_MAX_ENTRIES) {
        return OFUI_ERR_STATE;
    }
    ofui_sv_copy_to_buf(key, store->ints[store->int_count].key,
                        sizeof(store->ints[store->int_count].key));
    store->ints[store->int_count].val = val;
    store->int_count++;
    return OFUI_OK;
}

int64_t ofui_kv_get_int(const ofui_kv_store_t *store, ofui_str_view_t key) {
    if (store == NULL) {
        return 0;
    }
    for (size_t i = 0u; i < store->int_count; i++) {
        if (ofui_sv_equals_ci(ofui_sv_from_cstr(store->ints[i].key), key)) {
            return store->ints[i].val;
        }
    }
    return 0;
}

ofui_status_t ofui_kv_set_str(ofui_kv_store_t *store, ofui_str_view_t key, ofui_str_view_t val) {
    if (store == NULL || key.len == 0u) {
        return OFUI_ERR_INVALID_ARG;
    }
    for (size_t i = 0u; i < store->str_count; i++) {
        if (ofui_sv_equals_ci(ofui_sv_from_cstr(store->strs[i].key), key)) {
            ofui_sv_copy_to_buf(val, store->strs[i].val, sizeof(store->strs[i].val));
            return OFUI_OK;
        }
    }
    if (store->str_count >= OFUI_KV_MAX_ENTRIES) {
        return OFUI_ERR_STATE;
    }
    ofui_sv_copy_to_buf(key, store->strs[store->str_count].key,
                        sizeof(store->strs[store->str_count].key));
    ofui_sv_copy_to_buf(val, store->strs[store->str_count].val,
                        sizeof(store->strs[store->str_count].val));
    store->str_count++;
    return OFUI_OK;
}

void ofui_kv_get_str(const ofui_kv_store_t *store,
                     ofui_str_view_t key,
                     char *out_buf,
                     size_t cap) {
    if (out_buf == NULL || cap == 0u) {
        return;
    }
    out_buf[0] = '\0';
    if (store == NULL) {
        return;
    }
    for (size_t i = 0u; i < store->str_count; i++) {
        if (ofui_sv_equals_ci(ofui_sv_from_cstr(store->strs[i].key), key)) {
            ofui_sv_copy_to_buf(ofui_sv_from_cstr(store->strs[i].val), out_buf, cap);
            return;
        }
    }
}

ofui_status_t ofui_kv_set_float(ofui_kv_store_t *store, ofui_str_view_t key, double val) {
    if (store == NULL || key.len == 0u) {
        return OFUI_ERR_INVALID_ARG;
    }
    for (size_t i = 0u; i < store->flt_count; i++) {
        if (ofui_sv_equals_ci(ofui_sv_from_cstr(store->flts[i].key), key)) {
            store->flts[i].val = val;
            return OFUI_OK;
        }
    }
    if (store->flt_count >= OFUI_KV_MAX_ENTRIES) {
        return OFUI_ERR_STATE;
    }
    ofui_sv_copy_to_buf(key, store->flts[store->flt_count].key,
                        sizeof(store->flts[store->flt_count].key));
    store->flts[store->flt_count].val = val;
    store->flt_count++;
    return OFUI_OK;
}

double ofui_kv_get_float(const ofui_kv_store_t *store, ofui_str_view_t key) {
    if (store == NULL) {
        return 0.0;
    }
    for (size_t i = 0u; i < store->flt_count; i++) {
        if (ofui_sv_equals_ci(ofui_sv_from_cstr(store->flts[i].key), key)) {
            return store->flts[i].val;
        }
    }
    return 0.0;
}

void ofui_cb_reason_emit(ofui_kv_store_t *store, const char *reason) {
    if (store == NULL || reason == NULL) {
        return;
    }
    (void)ofui_kv_set_str(store, ofui_sv_from_cstr("CALLBACK_REASON"), ofui_sv_from_cstr(reason));
}

static ofui_str_view_t strip_cb_brackets(ofui_str_view_t name) {
    for (size_t i = 0u; i < name.len; i++) {
        if (name.data[i] == '[') {
            return ofui_sv_from_parts(name.data, i);
        }
    }
    return name;
}

bool ofui_std_cb_exists(ofui_str_view_t name) {
    ofui_str_view_t base = strip_cb_brackets(ofui_sv_trim(name));
    return sv_in_list(base, k_official_std_cbs,
                      sizeof(k_official_std_cbs) / sizeof(k_official_std_cbs[0]));
}

size_t ofui_std_cb_count(void) {
    return sizeof(k_official_std_cbs) / sizeof(k_official_std_cbs[0]);
}

const char *ofui_std_cb_at(size_t index) {
    if (index >= ofui_std_cb_count()) {
        return NULL;
    }
    return k_official_std_cbs[index];
}

int32_t ofui_std_cb_invoke(ofui_kv_store_t *store,
                           ofui_str_view_t name,
                           int32_t *io_int,
                           double *io_dbl) {
    ofui_str_view_t base = strip_cb_brackets(ofui_sv_trim(name));
    if (!ofui_std_cb_exists(base)) {
        return -1;
    }
    if (ofui_sv_equals_ci(base, ofui_sv_from_cstr("EXIT")) ||
        ofui_sv_equals_ci(base, ofui_sv_from_cstr("CONFIRM_EXIT")) ||
        ofui_sv_equals_ci(base, ofui_sv_from_cstr("STOP")) ||
        ofui_sv_equals_ci(base, ofui_sv_from_cstr("FATAL"))) {
        ofui_cb_reason_emit(store, "WINDOW_CLOSE");
        return 0;
    }
    if (ofui_sv_equals_ci(base, ofui_sv_from_cstr("INC")) && io_int != NULL) {
        (*io_int)++;
        return 1;
    }
    if (ofui_sv_equals_ci(base, ofui_sv_from_cstr("DEC")) && io_int != NULL) {
        (*io_int)--;
        return 1;
    }
    if (ofui_sv_equals_ci(base, ofui_sv_from_cstr("TOGGLE")) && io_int != NULL) {
        *io_int = (*io_int == 0) ? 1 : 0;
        return 1;
    }
    if (ofui_sv_equals_ci(base, ofui_sv_from_cstr("SET")) && io_int != NULL) {
        *io_int = 1;
        return 1;
    }
    if (ofui_sv_equals_ci(base, ofui_sv_from_cstr("SETF")) && io_dbl != NULL) {
        *io_dbl = 1.0;
        return 1;
    }
    if (ofui_sv_equals_ci(base, ofui_sv_from_cstr("BEEP")) ||
        ofui_sv_equals_ci(base, ofui_sv_from_cstr("SOUND"))) {
        ofui_svc_beep(ofui_services_default_get());
        return 1;
    }
    if (ofui_sv_equals_ci(base, ofui_sv_from_cstr("COPY")) ||
        ofui_sv_equals_ci(base, ofui_sv_from_cstr("COPY_TEXT")) ||
        ofui_sv_equals_ci(base, ofui_sv_from_cstr("CUT"))) {
        char buf[512];
        ofui_editor_t *ed = ofui_editor_default_get();
        (void)ofui_editor_get_text(ed, buf, sizeof(buf));
        (void)ofui_svc_clipboard_set(ofui_services_default_get(), buf);
        if (ofui_sv_equals_ci(base, ofui_sv_from_cstr("CUT"))) {
            ofui_editor_delete_lines(ed, ed->line_count);
        }
        return 1;
    }
    if (ofui_sv_equals_ci(base, ofui_sv_from_cstr("PASTE"))) {
        char buf[512];
        (void)ofui_svc_clipboard_get(ofui_services_default_get(), buf, sizeof(buf));
        ofui_editor_insert(ofui_editor_default_get(), buf);
        return 1;
    }
    if (ofui_sv_equals_ci(base, ofui_sv_from_cstr("EDIT_UNDO"))) {
        ofui_editor_undo(ofui_editor_default_get());
        return 1;
    }
    if (ofui_sv_equals_ci(base, ofui_sv_from_cstr("SELECT_ALL"))) {
        ofui_editor_move_tof(ofui_editor_default_get());
        ofui_editor_mark_open(ofui_editor_default_get(), false);
        ofui_editor_move_bof(ofui_editor_default_get());
        return 1;
    }
    if (ofui_sv_equals_ci(base, ofui_sv_from_cstr("EDIT_FILE")) ||
        ofui_sv_equals_ci(base, ofui_sv_from_cstr("EDIT_FILE_OPEN")) ||
        ofui_sv_equals_ci(base, ofui_sv_from_cstr("EDIT_FILE_SAVE")) ||
        ofui_sv_equals_ci(base, ofui_sv_from_cstr("EDIT_FILE_SAVE_AS"))) {
        ofui_cb_reason_emit(store, "FILE_OPEN");
        return 1;
    }
    if (ofui_sv_equals_ci(base, ofui_sv_from_cstr("FILE_OPENR")) ||
        ofui_sv_equals_ci(base, ofui_sv_from_cstr("FILE_OPENW"))) {
        char path[256];
        (void)ofui_svc_get_file_name(ofui_services_default_get(), "File", "*.*",
                                     ofui_sv_equals_ci(base, ofui_sv_from_cstr("FILE_OPENW")),
                                     path, sizeof(path));
        ofui_cb_reason_emit(store, "FILE_OPEN");
        return 1;
    }
    if (ofui_sv_equals_ci(base, ofui_sv_from_cstr("PRINTER_OPEN")) ||
        ofui_sv_equals_ci(base, ofui_sv_from_cstr("PRINTER_OPEN1")) ||
        ofui_sv_equals_ci(base, ofui_sv_from_cstr("GPRINTER_OPEN")) ||
        ofui_sv_equals_ci(base, ofui_sv_from_cstr("PRINTER_SELECT")) ||
        ofui_sv_equals_ci(base, ofui_sv_from_cstr("PRINTER_SETUP"))) {
        (void)ofui_printer_default_get();
        return 1;
    }
    if (ofui_sv_equals_ci(base, ofui_sv_from_cstr("PRINT_ABORT"))) {
        (void)ofui_printer_close(ofui_printer_default_get());
        return 1;
    }
    if (ofui_sv_equals_ci(base, ofui_sv_from_cstr("ABOUT"))) {
        (void)ofui_svc_message_box(ofui_services_default_get(), "About OpenFortranUI",
                                   "OpenFortranUI - Clean-Room ClearWin+ for Modern Fortran", 0);
        ofui_cb_reason_emit(store, "BUTTON_PRESS");
        return 1;
    }
    if (ofui_sv_equals_ci(base, ofui_sv_from_cstr("HELP_CONTENTS")) ||
        ofui_sv_equals_ci(base, ofui_sv_from_cstr("HELP_LOOKUP")) ||
        ofui_sv_equals_ci(base, ofui_sv_from_cstr("TEXT")) ||
        ofui_sv_equals_ci(base, ofui_sv_from_cstr("TEXT_HISTORY"))) {
        (void)ofui_svc_win_help(ofui_services_default_get(), "ClearWin+", "Contents");
        ofui_cb_reason_emit(store, "HYPERTEXT_CHANGE");
        return 1;
    }
    if (ofui_sv_equals_ci(base, ofui_sv_from_cstr("INTERNET_HYPERLINK"))) {
        char url[256];
        ofui_kv_get_str(store, ofui_sv_from_cstr("CURRENT_URL"), url, sizeof(url));
        const ofui_pal_t *pal = ofui_ctx_pal(ofui_ctx_default_get());
        if (pal->open_url != NULL && url[0] != '\0') {
            (void)pal->open_url(pal->backend_data, url);
        }
        ofui_cb_reason_emit(store, "HYPERTEXT_LINK");
        return 1;
    }
    if (ofui_sv_equals_ci(base, ofui_sv_from_cstr("MINIMISE"))) {
        (void)ofui_runtime_set_window_state(ofui_runtime_default_get(), 0, OFUI_WIN_MINIMISE);
        ofui_cb_reason_emit(store, "RESIZE");
        return 1;
    }
    if (ofui_sv_equals_ci(base, ofui_sv_from_cstr("MAXIMISE"))) {
        (void)ofui_runtime_set_window_state(ofui_runtime_default_get(), 0, OFUI_WIN_MAXIMISE);
        ofui_cb_reason_emit(store, "RESIZE");
        return 1;
    }
    if (ofui_sv_equals_ci(base, ofui_sv_from_cstr("RESTORE"))) {
        (void)ofui_runtime_set_window_state(ofui_runtime_default_get(), 0, OFUI_WIN_RESTORE);
        ofui_cb_reason_emit(store, "RESIZE");
        return 1;
    }
    if (ofui_sv_equals_ci(base, ofui_sv_from_cstr("SUPER_MAXIMISE"))) {
        (void)ofui_runtime_set_window_state(ofui_runtime_default_get(), 0, OFUI_WIN_SUPER_MAXIMISE);
        ofui_cb_reason_emit(store, "RESIZE");
        return 1;
    }
    if (ofui_sv_equals_ci(base, ofui_sv_from_cstr("CASCADE"))) {
        (void)ofui_runtime_arrange_windows(ofui_runtime_default_get(), 0);
        ofui_cb_reason_emit(store, "RESIZE");
        return 1;
    }
    if (ofui_sv_equals_ci(base, ofui_sv_from_cstr("TILE_HORIZONTALLY"))) {
        (void)ofui_runtime_arrange_windows(ofui_runtime_default_get(), 1);
        ofui_cb_reason_emit(store, "RESIZE");
        return 1;
    }
    if (ofui_sv_equals_ci(base, ofui_sv_from_cstr("TILE_VERTICALLY"))) {
        (void)ofui_runtime_arrange_windows(ofui_runtime_default_get(), 2);
        ofui_cb_reason_emit(store, "RESIZE");
        return 1;
    }
    if (ofui_sv_equals_ci(base, ofui_sv_from_cstr("+"))) {
        ofui_cb_reason_emit(store, "+");
        return 1;
    }
    ofui_cb_reason_emit(store, "BUTTON_PRESS");
    return 1;
}

ofui_kv_store_t *ofui_kv_default_get(void) {
    if (!g_default_kv_init) {
        ofui_kv_init(&g_default_kv);
        g_default_kv_init = true;
    }
    return &g_default_kv;
}

void ofui_kv_default_reset(void) {
    ofui_kv_init(&g_default_kv);
    g_default_kv_init = true;
}
