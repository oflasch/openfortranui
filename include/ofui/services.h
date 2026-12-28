#ifndef OFUI_SERVICES_H
#define OFUI_SERVICES_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "ofui/arg.h"
#include "ofui/ctx.h"
#include "ofui/status.h"
#include "ofui/style.h"

#define OFUI_MAX_TIMERS 16u
#define OFUI_MAX_PROFILE_ENTRIES 64u

typedef enum ofui_msgbox_style {
    OFUI_MB_OK = 0,
    OFUI_MB_OKCANCEL = 1,
    OFUI_MB_YESNO = 2,
    OFUI_MB_YESNOCANCEL = 3
} ofui_msgbox_style_t;

typedef enum ofui_dialog_result {
    OFUI_IDOK = 1,
    OFUI_IDCANCEL = 2,
    OFUI_IDYES = 6,
    OFUI_IDNO = 7
} ofui_dialog_result_t;

typedef struct ofui_timer_slot {
    bool active;
    int32_t id;
    uint32_t interval_ms;
    uint32_t accum_ms;
    ofui_arg_t cb;
    uint32_t fire_count;
} ofui_timer_slot_t;

typedef struct ofui_profile_entry {
    char section[64];
    char key[64];
    char value[256];
} ofui_profile_entry_t;

typedef struct ofui_services {
    ofui_ctx_t *ctx;
    /* Scripted responses for deterministic headless testing */
    int32_t scripted_msgbox_ret;
    char scripted_file_path[256];
    ofui_color_t scripted_color;
    ofui_font_t scripted_font;
    int32_t scripted_find_action;
    /* Clipboard */
    char clipboard[512];
    /* Timers */
    ofui_timer_slot_t timers[OFUI_MAX_TIMERS];
    /* Audio & Help & Drag-Drop */
    uint32_t beep_count;
    char last_sound[128];
    char last_help_doc[256];
    char last_help_topic[128];
    char last_drop_file[256];
    bool has_drop_cb;
    ofui_arg_t drop_cb;
    /* Profile / INI store */
    ofui_profile_entry_t profile[OFUI_MAX_PROFILE_ENTRIES];
    size_t profile_count;
} ofui_services_t;

ofui_status_t ofui_services_create(ofui_ctx_t *ctx, ofui_services_t **out_svc, ofui_diag_t *diag);
void ofui_services_destroy(ofui_services_t *svc);

/* Dialogs */
int32_t ofui_svc_message_box(ofui_services_t *svc,
                             const char *title,
                             const char *body,
                             ofui_msgbox_style_t style);
ofui_status_t ofui_svc_get_file_name(ofui_services_t *svc,
                                     const char *title,
                                     const char *filter,
                                     bool save_mode,
                                     char *out_path,
                                     size_t cap);
ofui_status_t ofui_svc_get_directory(ofui_services_t *svc,
                                     const char *title,
                                     char *out_path,
                                     size_t cap);
ofui_status_t ofui_svc_get_colour(ofui_services_t *svc,
                                  ofui_color_t initial,
                                  ofui_color_t *out_color);
ofui_status_t ofui_svc_get_font(ofui_services_t *svc,
                                const ofui_font_t *initial,
                                ofui_font_t *out_font);
ofui_status_t ofui_svc_find_replace(ofui_services_t *svc,
                                    const char *query,
                                    const char *replacement,
                                    int32_t *out_action);

/* Clipboard */
ofui_status_t ofui_svc_clipboard_set(ofui_services_t *svc, const char *text);
ofui_status_t ofui_svc_clipboard_get(const ofui_services_t *svc, char *out_buf, size_t cap);

/* Timers */
ofui_status_t ofui_svc_timer_set(ofui_services_t *svc,
                                 int32_t timer_id,
                                 uint32_t interval_ms,
                                 ofui_arg_t cb);
ofui_status_t ofui_svc_timer_kill(ofui_services_t *svc, int32_t timer_id);
uint32_t ofui_svc_timer_tick(ofui_services_t *svc, uint32_t elapsed_ms);

/* Audio, Drag-Drop, Help */
ofui_status_t ofui_svc_play_sound(ofui_services_t *svc, const char *sound_name);
void ofui_svc_beep(ofui_services_t *svc);
ofui_status_t ofui_svc_drop_register(ofui_services_t *svc, ofui_arg_t cb);
ofui_status_t ofui_svc_drop_notify(ofui_services_t *svc, const char *file_path);
ofui_status_t ofui_svc_win_help(ofui_services_t *svc, const char *doc, const char *topic);

/* Profile / INI settings */
ofui_status_t ofui_svc_profile_write(ofui_services_t *svc,
                                     const char *section,
                                     const char *key,
                                     const char *value);
ofui_status_t ofui_svc_profile_read(const ofui_services_t *svc,
                                    const char *section,
                                    const char *key,
                                    const char *default_val,
                                    char *out_buf,
                                    size_t cap);
ofui_status_t ofui_svc_profile_serialize_ini(const ofui_services_t *svc,
                                             char *out_buf,
                                             size_t cap,
                                             size_t *out_len);
ofui_status_t ofui_svc_profile_parse_ini(ofui_services_t *svc, ofui_str_view_t ini_text);

/* Pure C17 RIFF/WAV 16-bit PCM codec */
typedef struct ofui_wav_file ofui_wav_file_t;
ofui_status_t ofui_wav_open_read(const char *path,
                                 int32_t *out_channels,
                                 int32_t *out_samples,
                                 int32_t *out_sample_rate,
                                 int32_t *out_handle);
ofui_status_t ofui_wav_open_write(const char *path,
                                  int32_t channels,
                                  int32_t sample_rate,
                                  int32_t *out_handle);
ofui_status_t ofui_wav_read(int32_t handle, int16_t *left, int16_t *right, int32_t count);
ofui_status_t ofui_wav_write(int32_t handle, const int16_t *left, const int16_t *right, int32_t count);
ofui_status_t ofui_wav_close(int32_t handle);
ofui_status_t ofui_wav_write_all(const char *path,
                                 int32_t channels,
                                 int32_t sample_rate,
                                 int32_t count,
                                 const int16_t *left,
                                 const int16_t *right);

/* Default singleton for Fortran API */
ofui_services_t *ofui_services_default_get(void);
void ofui_services_default_reset(void);

#ifdef __APPLE__
bool ofui_cocoa_services_probe(const char *clip_text, char *clip_out, size_t clip_cap);
#endif

#endif /* OFUI_SERVICES_H */
