#ifndef OFUI_PAL_H
#define OFUI_PAL_H

#include <stdbool.h>
#include <stdint.h>

#include "ofui/status.h"

#define OFUI_PAL_MAX_WINDOWS 32u

typedef struct ofui_pal ofui_pal_t;

typedef struct ofui_win_desc {
    char caption[256];
    int32_t x;
    int32_t y;
    int32_t w;
    int32_t h;
    bool has_pos;
    bool resizable;
    bool minimizable;
    bool maximizable;
    bool sysmenu;
    bool leave_open;
    bool is_child;
    uintptr_t parent_handle;
} ofui_win_desc_t;

typedef struct ofui_win_callbacks {
    bool (*on_should_close)(void *user_data);
    void (*on_will_close)(void *user_data);
    void (*on_resize)(void *user_data, int32_t w, int32_t h);
    void (*on_move)(void *user_data, int32_t x, int32_t y);
    void *user_data;
} ofui_win_callbacks_t;

typedef bool (*ofui_modal_continue_fn)(void *user_data);

typedef ofui_status_t (*ofui_pal_init_fn)(void *backend_data, ofui_diag_t *diag);
typedef void (*ofui_pal_shutdown_fn)(void *backend_data);
typedef ofui_status_t (*ofui_pal_win_create_fn)(void *backend_data,
                                                const ofui_win_desc_t *desc,
                                                uintptr_t *out_handle,
                                                ofui_diag_t *diag);
typedef void (*ofui_pal_win_destroy_fn)(void *backend_data, uintptr_t handle);
typedef ofui_status_t (*ofui_pal_win_set_text_fn)(void *backend_data,
                                                  uintptr_t handle,
                                                  const char *text);
typedef ofui_status_t (*ofui_pal_win_show_fn)(void *backend_data, uintptr_t handle, bool visible);
typedef ofui_status_t (*ofui_pal_win_enable_fn)(void *backend_data, uintptr_t handle, bool enabled);
typedef ofui_status_t (*ofui_pal_win_update_fn)(void *backend_data, uintptr_t handle);
typedef ofui_status_t (*ofui_pal_win_move_fn)(void *backend_data,
                                              uintptr_t handle,
                                              int32_t x,
                                              int32_t y);
typedef ofui_status_t (*ofui_pal_win_resize_fn)(void *backend_data,
                                                uintptr_t handle,
                                                int32_t w,
                                                int32_t h);
typedef ofui_status_t (*ofui_pal_win_get_rect_fn)(void *backend_data,
                                                  uintptr_t handle,
                                                  int32_t *out_x,
                                                  int32_t *out_y,
                                                  int32_t *out_w,
                                                  int32_t *out_h);
typedef ofui_status_t (*ofui_pal_win_set_callbacks_fn)(void *backend_data,
                                                       uintptr_t handle,
                                                       const ofui_win_callbacks_t *cbs);
typedef void (*ofui_pal_poll_events_fn)(void *backend_data);
typedef void (*ofui_pal_run_modal_fn)(void *backend_data,
                                      ofui_modal_continue_fn should_continue,
                                      void *user_data);
typedef void (*ofui_pal_stop_modal_fn)(void *backend_data);
typedef ofui_status_t (*ofui_pal_ctrl_create_fn)(void *backend_data,
                                                 uintptr_t win_handle,
                                                 int32_t kind,
                                                 int32_t x,
                                                 int32_t y,
                                                 int32_t w,
                                                 int32_t h,
                                                 const char *text,
                                                 const char *tooltip,
                                                 bool password,
                                                 uintptr_t *out_ctrl_handle);
typedef struct ofui_ctrl_callbacks {
    void (*on_click)(void *user_data, int32_t ctrl_id);
    void (*on_toggle)(void *user_data, int32_t ctrl_id, bool checked);
    void (*on_text_change)(void *user_data, int32_t ctrl_id, const char *text);
    void (*on_focus)(void *user_data, int32_t ctrl_id, bool gained);
    void (*on_select)(void *user_data, int32_t ctrl_id, int32_t row, int32_t col);
    void (*on_value_change)(void *user_data, int32_t ctrl_id, double value);
    void *user_data;
} ofui_ctrl_callbacks_t;

typedef struct ofui_ctrl_style {
    char font_family[64];
    double font_size_pt;
    double font_scale;
    bool bold;
    bool italic;
    bool underline;
    uint8_t fg_r, fg_g, fg_b;
    uint8_t bg_r, bg_g, bg_b;
    bool has_bg;
} ofui_ctrl_style_t;

typedef ofui_status_t (*ofui_pal_ctrl_set_text_fn)(void *backend_data,
                                                   uintptr_t ctrl_handle,
                                                   const char *text);
typedef ofui_status_t (*ofui_pal_ctrl_set_checked_fn)(void *backend_data,
                                                      uintptr_t ctrl_handle,
                                                      bool checked);
typedef ofui_status_t (*ofui_pal_ctrl_set_enabled_fn)(void *backend_data,
                                                      uintptr_t ctrl_handle,
                                                      bool enabled);
typedef ofui_status_t (*ofui_pal_ctrl_set_focus_fn)(void *backend_data,
                                                    uintptr_t win_handle,
                                                    uintptr_t ctrl_handle);
typedef ofui_status_t (*ofui_pal_ctrl_set_style_fn)(void *backend_data,
                                                    uintptr_t ctrl_handle,
                                                    const ofui_ctrl_style_t *style);
typedef ofui_status_t (*ofui_pal_ctrl_set_callbacks_fn)(void *backend_data,
                                                        uintptr_t ctrl_handle,
                                                        int32_t ctrl_id,
                                                        const ofui_ctrl_callbacks_t *cbs);
typedef ofui_status_t (*ofui_pal_ctrl_create_box_fn)(void *backend_data,
                                                     uintptr_t win_handle,
                                                     int32_t x,
                                                     int32_t y,
                                                     int32_t w,
                                                     int32_t h,
                                                     const char *title,
                                                     int32_t box_style,
                                                     uintptr_t *out_handle);
typedef void (*ofui_menu_click_fn)(void *user_data, int32_t item_id);
typedef ofui_status_t (*ofui_pal_menu_attach_fn)(void *backend_data,
                                                 uintptr_t win_handle,
                                                 const void *menu_bar,
                                                 ofui_menu_click_fn on_click,
                                                 void *user_data);
typedef ofui_status_t (*ofui_pal_ctrl_set_double_fn)(void *backend_data,
                                                     uintptr_t ctrl_handle,
                                                     double val);
typedef ofui_status_t (*ofui_pal_ctrl_add_item_fn)(void *backend_data,
                                                   uintptr_t ctrl_handle,
                                                   const char *item);
typedef ofui_status_t (*ofui_pal_ctrl_set_selection_fn)(void *backend_data,
                                                        uintptr_t ctrl_handle,
                                                        int32_t index_1based);
typedef void (*ofui_mouse_event_fn)(void *user_data,
                                    int32_t kind,
                                    int32_t x,
                                    int32_t y,
                                    int32_t flags);
typedef ofui_status_t (*ofui_pal_canvas_attach_fn)(void *backend_data,
                                                   uintptr_t ctrl_handle,
                                                   const uint8_t *rgba,
                                                   int32_t width,
                                                   int32_t height,
                                                   ofui_mouse_event_fn on_mouse,
                                                   void *user_data);
typedef ofui_status_t (*ofui_pal_canvas_invalidate_fn)(void *backend_data, uintptr_t ctrl_handle);
typedef ofui_status_t (*ofui_pal_image_load_fn)(void *backend_data,
                                                const char *path,
                                                int32_t frame_index,
                                                uint8_t **out_rgba,
                                                int32_t *out_w,
                                                int32_t *out_h,
                                                int32_t *out_frames);
typedef ofui_status_t (*ofui_pal_image_save_fn)(void *backend_data,
                                                const char *path,
                                                const uint8_t *rgba,
                                                int32_t width,
                                                int32_t height,
                                                const char *format);
typedef void (*ofui_timer_fire_fn)(void *user_data, int32_t timer_id);
typedef bool (*ofui_find_file_fn)(void *user_data, const char *dir, const char *file);

typedef ofui_status_t (*ofui_pal_dialog_msgbox_fn)(void *backend_data,
                                                   const char *title,
                                                   const char *body,
                                                   int32_t style,
                                                   int32_t *out_ret);
typedef ofui_status_t (*ofui_pal_dialog_file_fn)(void *backend_data,
                                                 const char *title,
                                                 const char *filter,
                                                 bool save_mode,
                                                 bool dir_only,
                                                 char *out_path,
                                                 size_t cap);
typedef ofui_status_t (*ofui_pal_dialog_colour_fn)(void *backend_data,
                                                   uint8_t r,
                                                   uint8_t g,
                                                   uint8_t b,
                                                   uint8_t *out_r,
                                                   uint8_t *out_g,
                                                   uint8_t *out_b);
typedef ofui_status_t (*ofui_pal_dialog_font_fn)(void *backend_data,
                                                 const char *family,
                                                 double size_pt,
                                                 char *out_family,
                                                 size_t cap,
                                                 double *out_size_pt);
typedef ofui_status_t (*ofui_pal_clipboard_set_fn)(void *backend_data, const char *text);
typedef ofui_status_t (*ofui_pal_clipboard_get_fn)(void *backend_data, char *out_buf, size_t cap);
typedef void (*ofui_pal_audio_beep_fn)(void *backend_data);
typedef ofui_status_t (*ofui_pal_timer_start_fn)(void *backend_data,
                                                 int32_t timer_id,
                                                 uint32_t interval_ms,
                                                 ofui_timer_fire_fn on_fire,
                                                 void *user_data);
typedef ofui_status_t (*ofui_pal_timer_stop_fn)(void *backend_data, int32_t timer_id);
typedef ofui_status_t (*ofui_pal_find_files_fn)(void *backend_data,
                                                const char *dir_path,
                                                const char *pattern,
                                                ofui_find_file_fn on_found,
                                                void *user_data);
typedef ofui_status_t (*ofui_pal_open_url_fn)(void *backend_data, const char *url);
typedef ofui_status_t (*ofui_pal_toolbar_attach_fn)(void *backend_data,
                                                    uintptr_t win_handle,
                                                    const void *toolbar_ptr,
                                                    ofui_menu_click_fn on_click,
                                                    void *user_data);
typedef ofui_status_t (*ofui_pal_statusbar_attach_fn)(void *backend_data,
                                                      uintptr_t win_handle,
                                                      size_t pane_count);
typedef ofui_status_t (*ofui_pal_statusbar_set_text_fn)(void *backend_data,
                                                        uintptr_t win_handle,
                                                        size_t pane_idx,
                                                        const char *text);
typedef ofui_status_t (*ofui_pal_menu_popup_fn)(void *backend_data,
                                                uintptr_t win_handle,
                                                const void *menu_bar_ptr,
                                                int32_t x,
                                                int32_t y,
                                                ofui_menu_click_fn on_click,
                                                void *user_data);
typedef ofui_status_t (*ofui_pal_table_set_data_fn)(void *backend_data,
                                                    uintptr_t ctrl_handle,
                                                    const char *const *headers,
                                                    size_t col_count,
                                                    const char *const *cells,
                                                    size_t row_count);
typedef ofui_status_t (*ofui_pal_tree_set_data_fn)(void *backend_data,
                                                   uintptr_t ctrl_handle,
                                                   const void *tree_ptr);
typedef ofui_status_t (*ofui_pal_canvas_draw_text_fn)(void *backend_data,
                                                      uint8_t *rgba,
                                                      int32_t width,
                                                      int32_t height,
                                                      int32_t x,
                                                      int32_t y,
                                                      const char *text,
                                                      uint8_t r,
                                                      uint8_t g,
                                                      uint8_t b,
                                                      int32_t scale);
typedef void (*ofui_pal_gl_paint_fn)(int32_t width, int32_t height, void *user_data);
typedef ofui_status_t (*ofui_pal_gl_render_fn)(void *backend_data,
                                               int32_t width,
                                               int32_t height,
                                               ofui_pal_gl_paint_fn paint_cb,
                                               void *user_data,
                                               uint8_t *out_rgba);
typedef ofui_status_t (*ofui_pal_win_set_state_fn)(void *backend_data,
                                                   uintptr_t handle,
                                                   int32_t state);
typedef ofui_status_t (*ofui_pal_win_set_parent_fn)(void *backend_data,
                                                    uintptr_t child_handle,
                                                    uintptr_t parent_handle);
typedef ofui_status_t (*ofui_pal_ctrl_set_frame_fn)(void *backend_data,
                                                    uintptr_t ctrl_handle,
                                                    int32_t x,
                                                    int32_t y,
                                                    int32_t w,
                                                    int32_t h);
typedef void (*ofui_pal_ctrl_destroy_fn)(void *backend_data, uintptr_t ctrl_handle);

enum ofui_win_state {
    OFUI_WIN_RESTORE = 0,
    OFUI_WIN_MINIMISE = 1,
    OFUI_WIN_MAXIMISE = 2,
    OFUI_WIN_SUPER_MAXIMISE = 3
};

struct ofui_pal {
    const char *name;
    void *backend_data;
    ofui_pal_init_fn init;
    ofui_pal_shutdown_fn shutdown;
    ofui_pal_win_create_fn window_create;
    ofui_pal_win_destroy_fn window_destroy;
    ofui_pal_win_set_text_fn window_set_text;
    ofui_pal_win_show_fn window_show;
    ofui_pal_win_enable_fn window_enable;
    ofui_pal_win_update_fn window_update;
    ofui_pal_win_move_fn window_move;
    ofui_pal_win_resize_fn window_resize;
    ofui_pal_win_get_rect_fn window_get_rect;
    ofui_pal_win_set_callbacks_fn window_set_callbacks;
    ofui_pal_poll_events_fn poll_events;
    ofui_pal_run_modal_fn run_modal;
    ofui_pal_stop_modal_fn stop_modal;
    ofui_pal_ctrl_create_fn control_create;
    ofui_pal_ctrl_set_text_fn control_set_text;
    ofui_pal_ctrl_set_checked_fn control_set_checked;
    ofui_pal_ctrl_set_enabled_fn control_set_enabled;
    ofui_pal_ctrl_set_focus_fn control_set_focus;
    ofui_pal_ctrl_set_style_fn control_set_style;
    ofui_pal_ctrl_set_callbacks_fn control_set_callbacks;
    ofui_pal_ctrl_create_box_fn control_create_box;
    ofui_pal_ctrl_set_double_fn control_set_double;
    ofui_pal_ctrl_add_item_fn control_add_item;
    ofui_pal_ctrl_set_selection_fn control_set_selection;
    ofui_pal_menu_attach_fn menu_attach;
    ofui_pal_canvas_attach_fn canvas_attach;
    ofui_pal_canvas_invalidate_fn canvas_invalidate;
    ofui_pal_image_load_fn image_load_file;
    ofui_pal_image_save_fn image_save_file;
    ofui_pal_dialog_msgbox_fn dialog_msgbox;
    ofui_pal_dialog_file_fn dialog_file;
    ofui_pal_dialog_colour_fn dialog_colour;
    ofui_pal_dialog_font_fn dialog_font;
    ofui_pal_clipboard_set_fn clipboard_set;
    ofui_pal_clipboard_get_fn clipboard_get;
    ofui_pal_audio_beep_fn audio_beep;
    ofui_pal_timer_start_fn timer_start;
    ofui_pal_timer_stop_fn timer_stop;
    ofui_pal_find_files_fn find_files;
    ofui_pal_open_url_fn open_url;
    ofui_pal_toolbar_attach_fn toolbar_attach;
    ofui_pal_statusbar_attach_fn statusbar_attach;
    ofui_pal_statusbar_set_text_fn statusbar_set_text;
    ofui_pal_menu_popup_fn menu_popup;
    ofui_pal_table_set_data_fn table_set_data;
    ofui_pal_tree_set_data_fn tree_set_data;
    ofui_pal_canvas_draw_text_fn canvas_draw_text;
    ofui_pal_gl_render_fn gl_render_offscreen;
    ofui_pal_win_set_state_fn window_set_state;
    ofui_pal_win_set_parent_fn window_set_parent;
    ofui_pal_ctrl_set_frame_fn control_set_frame;
    ofui_pal_ctrl_destroy_fn control_destroy;
};

typedef struct ofui_headless_win {
    bool in_use;
    uintptr_t handle;
    ofui_win_desc_t desc;
    bool visible;
    bool enabled;
    uint32_t update_calls;
    ofui_win_callbacks_t cbs;
} ofui_headless_win_t;

typedef struct ofui_headless_state {
    bool initialized;
    uint32_t init_calls;
    uint32_t shutdown_calls;
    bool fail_next_init;
    bool fail_next_win_create;
    uintptr_t next_handle;
    uint32_t poll_calls;
    uint32_t modal_calls;
    uint32_t stop_modal_calls;
    ofui_headless_win_t windows[OFUI_PAL_MAX_WINDOWS];
} ofui_headless_state_t;

ofui_pal_t ofui_pal_headless_make(ofui_headless_state_t *state);

#endif /* OFUI_PAL_H */
