#include "ofui/services.h"

#include <stdio.h>
#include <string.h>

static ofui_services_t *g_def_svc = NULL;

ofui_status_t ofui_services_create(ofui_ctx_t *ctx, ofui_services_t **out_svc, ofui_diag_t *diag) {
    ofui_diag_clear(diag);
    if (ctx == NULL || out_svc == NULL) {
        return OFUI_ERR_INVALID_ARG;
    }
    *out_svc = NULL;
    ofui_services_t *s =
        (ofui_services_t *)ofui_mem_alloc(ofui_ctx_alloc(ctx), sizeof(ofui_services_t));
    if (s == NULL) {
        return OFUI_ERR_OUT_OF_MEMORY;
    }
    memset(s, 0, sizeof(*s));
    s->ctx = ctx;
    s->scripted_msgbox_ret = OFUI_IDOK;
    s->scripted_color = ofui_color_rgb(0u, 120u, 215u);
    s->scripted_font = ofui_style_default().font;
    s->scripted_find_action = 1;
    ofui_sv_copy_to_buf(ofui_sv_from_cstr("selected.txt"), s->scripted_file_path,
                        sizeof(s->scripted_file_path));
    *out_svc = s;
    return OFUI_OK;
}

void ofui_services_destroy(ofui_services_t *svc) {
    if (svc == NULL) {
        return;
    }
    ofui_alloc_t alloc = *ofui_ctx_alloc(svc->ctx);
    ofui_mem_free(&alloc, svc);
}

int32_t ofui_svc_message_box(ofui_services_t *svc,
                             const char *title,
                             const char *body,
                             ofui_msgbox_style_t style) {
    (void)title;
    (void)body;
    (void)style;
    if (svc == NULL) {
        return OFUI_IDCANCEL;
    }
    return svc->scripted_msgbox_ret;
}

ofui_status_t ofui_svc_get_file_name(ofui_services_t *svc,
                                     const char *title,
                                     const char *filter,
                                     bool save_mode,
                                     char *out_path,
                                     size_t cap) {
    (void)title;
    (void)filter;
    (void)save_mode;
    if (svc == NULL || out_path == NULL || cap == 0u) {
        return OFUI_ERR_INVALID_ARG;
    }
    ofui_sv_copy_to_buf(ofui_sv_from_cstr(svc->scripted_file_path), out_path, cap);
    return OFUI_OK;
}

ofui_status_t ofui_svc_get_directory(ofui_services_t *svc,
                                     const char *title,
                                     char *out_path,
                                     size_t cap) {
    (void)title;
    if (svc == NULL || out_path == NULL || cap == 0u) {
        return OFUI_ERR_INVALID_ARG;
    }
    ofui_sv_copy_to_buf(ofui_sv_from_cstr(svc->scripted_file_path), out_path, cap);
    return OFUI_OK;
}

ofui_status_t ofui_svc_get_colour(ofui_services_t *svc,
                                  ofui_color_t initial,
                                  ofui_color_t *out_color) {
    (void)initial;
    if (svc == NULL || out_color == NULL) {
        return OFUI_ERR_INVALID_ARG;
    }
    *out_color = svc->scripted_color;
    return OFUI_OK;
}

ofui_status_t ofui_svc_get_font(ofui_services_t *svc,
                                const ofui_font_t *initial,
                                ofui_font_t *out_font) {
    (void)initial;
    if (svc == NULL || out_font == NULL) {
        return OFUI_ERR_INVALID_ARG;
    }
    *out_font = svc->scripted_font;
    return OFUI_OK;
}

ofui_status_t ofui_svc_find_replace(ofui_services_t *svc,
                                    const char *query,
                                    const char *replacement,
                                    int32_t *out_action) {
    (void)replacement;
    if (svc == NULL || query == NULL || out_action == NULL) {
        return OFUI_ERR_INVALID_ARG;
    }
    *out_action = svc->scripted_find_action;
    return OFUI_OK;
}

ofui_status_t ofui_svc_clipboard_set(ofui_services_t *svc, const char *text) {
    if (svc == NULL || text == NULL) {
        return OFUI_ERR_INVALID_ARG;
    }
    ofui_sv_copy_to_buf(ofui_sv_from_cstr(text), svc->clipboard, sizeof(svc->clipboard));
    return OFUI_OK;
}

ofui_status_t ofui_svc_clipboard_get(const ofui_services_t *svc, char *out_buf, size_t cap) {
    if (svc == NULL || out_buf == NULL || cap == 0u) {
        return OFUI_ERR_INVALID_ARG;
    }
    ofui_sv_copy_to_buf(ofui_sv_from_cstr(svc->clipboard), out_buf, cap);
    return OFUI_OK;
}

ofui_status_t ofui_svc_timer_set(ofui_services_t *svc,
                                 int32_t timer_id,
                                 uint32_t interval_ms,
                                 ofui_arg_t cb) {
    if (svc == NULL || interval_ms == 0u) {
        return OFUI_ERR_INVALID_ARG;
    }
    /* Replace existing timer with same ID if present */
    for (size_t i = 0u; i < OFUI_MAX_TIMERS; i++) {
        if (svc->timers[i].active && svc->timers[i].id == timer_id) {
            svc->timers[i].interval_ms = interval_ms;
            svc->timers[i].accum_ms = 0u;
            svc->timers[i].cb = cb;
            return OFUI_OK;
        }
    }
    for (size_t i = 0u; i < OFUI_MAX_TIMERS; i++) {
        if (!svc->timers[i].active) {
            svc->timers[i].active = true;
            svc->timers[i].id = timer_id;
            svc->timers[i].interval_ms = interval_ms;
            svc->timers[i].accum_ms = 0u;
            svc->timers[i].cb = cb;
            svc->timers[i].fire_count = 0u;
            return OFUI_OK;
        }
    }
    return OFUI_ERR_STATE;
}

ofui_status_t ofui_svc_timer_kill(ofui_services_t *svc, int32_t timer_id) {
    if (svc == NULL) {
        return OFUI_ERR_INVALID_ARG;
    }
    for (size_t i = 0u; i < OFUI_MAX_TIMERS; i++) {
        if (svc->timers[i].active && svc->timers[i].id == timer_id) {
            svc->timers[i].active = false;
            return OFUI_OK;
        }
    }
    return OFUI_ERR_NOT_FOUND;
}

uint32_t ofui_svc_timer_tick(ofui_services_t *svc, uint32_t elapsed_ms) {
    if (svc == NULL) {
        return 0u;
    }
    uint32_t fired = 0u;
    for (size_t i = 0u; i < OFUI_MAX_TIMERS; i++) {
        if (!svc->timers[i].active) {
            continue;
        }
        svc->timers[i].accum_ms += elapsed_ms;
        while (svc->timers[i].accum_ms >= svc->timers[i].interval_ms) {
            svc->timers[i].accum_ms -= svc->timers[i].interval_ms;
            svc->timers[i].fire_count++;
            fired++;
            (void)ofui_arg_invoke_cb(&svc->timers[i].cb, svc->timers[i].id, NULL);
        }
    }
    return fired;
}

ofui_status_t ofui_svc_play_sound(ofui_services_t *svc, const char *sound_name) {
    if (svc == NULL || sound_name == NULL) {
        return OFUI_ERR_INVALID_ARG;
    }
    ofui_sv_copy_to_buf(ofui_sv_from_cstr(sound_name), svc->last_sound, sizeof(svc->last_sound));
    return OFUI_OK;
}

void ofui_svc_beep(ofui_services_t *svc) {
    if (svc == NULL) {
        return;
    }
    svc->beep_count++;
}

ofui_status_t ofui_svc_drop_register(ofui_services_t *svc, ofui_arg_t cb) {
    if (svc == NULL) {
        return OFUI_ERR_INVALID_ARG;
    }
    svc->has_drop_cb = true;
    svc->drop_cb = cb;
    return OFUI_OK;
}

ofui_status_t ofui_svc_drop_notify(ofui_services_t *svc, const char *file_path) {
    if (svc == NULL || file_path == NULL) {
        return OFUI_ERR_INVALID_ARG;
    }
    ofui_sv_copy_to_buf(ofui_sv_from_cstr(file_path), svc->last_drop_file,
                        sizeof(svc->last_drop_file));
    if (svc->has_drop_cb) {
        (void)ofui_arg_invoke_cb(&svc->drop_cb, 1, NULL);
    }
    return OFUI_OK;
}

ofui_status_t ofui_svc_win_help(ofui_services_t *svc, const char *doc, const char *topic) {
    if (svc == NULL || doc == NULL) {
        return OFUI_ERR_INVALID_ARG;
    }
    ofui_sv_copy_to_buf(ofui_sv_from_cstr(doc), svc->last_help_doc, sizeof(svc->last_help_doc));
    ofui_sv_copy_to_buf(ofui_sv_from_cstr(topic != NULL ? topic : ""), svc->last_help_topic,
                        sizeof(svc->last_help_topic));
    return OFUI_OK;
}

ofui_status_t ofui_svc_profile_write(ofui_services_t *svc,
                                     const char *section,
                                     const char *key,
                                     const char *value) {
    if (svc == NULL || section == NULL || key == NULL || value == NULL) {
        return OFUI_ERR_INVALID_ARG;
    }
    ofui_str_view_t ssv = ofui_sv_from_cstr(section);
    ofui_str_view_t ksv = ofui_sv_from_cstr(key);
    for (size_t i = 0u; i < svc->profile_count; i++) {
        if (ofui_sv_equals_ci(ofui_sv_from_cstr(svc->profile[i].section), ssv) &&
            ofui_sv_equals_ci(ofui_sv_from_cstr(svc->profile[i].key), ksv)) {
            ofui_sv_copy_to_buf(ofui_sv_from_cstr(value), svc->profile[i].value,
                                sizeof(svc->profile[i].value));
            return OFUI_OK;
        }
    }
    if (svc->profile_count >= OFUI_MAX_PROFILE_ENTRIES) {
        return OFUI_ERR_STATE;
    }
    ofui_profile_entry_t *e = &svc->profile[svc->profile_count++];
    ofui_sv_copy_to_buf(ssv, e->section, sizeof(e->section));
    ofui_sv_copy_to_buf(ksv, e->key, sizeof(e->key));
    ofui_sv_copy_to_buf(ofui_sv_from_cstr(value), e->value, sizeof(e->value));
    return OFUI_OK;
}

ofui_status_t ofui_svc_profile_read(const ofui_services_t *svc,
                                    const char *section,
                                    const char *key,
                                    const char *default_val,
                                    char *out_buf,
                                    size_t cap) {
    if (svc == NULL || section == NULL || key == NULL || out_buf == NULL || cap == 0u) {
        return OFUI_ERR_INVALID_ARG;
    }
    ofui_str_view_t ssv = ofui_sv_from_cstr(section);
    ofui_str_view_t ksv = ofui_sv_from_cstr(key);
    for (size_t i = 0u; i < svc->profile_count; i++) {
        if (ofui_sv_equals_ci(ofui_sv_from_cstr(svc->profile[i].section), ssv) &&
            ofui_sv_equals_ci(ofui_sv_from_cstr(svc->profile[i].key), ksv)) {
            ofui_sv_copy_to_buf(ofui_sv_from_cstr(svc->profile[i].value), out_buf, cap);
            return OFUI_OK;
        }
    }
    ofui_sv_copy_to_buf(ofui_sv_from_cstr(default_val != NULL ? default_val : ""), out_buf, cap);
    return OFUI_OK;
}

ofui_status_t ofui_svc_profile_serialize_ini(const ofui_services_t *svc,
                                             char *out_buf,
                                             size_t cap,
                                             size_t *out_len) {
    if (svc == NULL || out_buf == NULL || cap == 0u) {
        return OFUI_ERR_INVALID_ARG;
    }
    size_t pos = 0u;
    out_buf[0] = '\0';
    for (size_t i = 0u; i < svc->profile_count && pos + 1u < cap; i++) {
        int n = snprintf(out_buf + pos, cap - pos, "[%s]\n%s=%s\n", svc->profile[i].section,
                         svc->profile[i].key, svc->profile[i].value);
        size_t adv = (size_t)n < (cap - pos) ? (size_t)n : (cap - pos - 1u);
        pos += adv;
    }
    if (out_len != NULL) {
        *out_len = pos;
    }
    return OFUI_OK;
}

ofui_status_t ofui_svc_profile_parse_ini(ofui_services_t *svc, ofui_str_view_t ini_text) {
    if (svc == NULL) {
        return OFUI_ERR_INVALID_ARG;
    }
    char cur_sec[64] = "Default";
    size_t pos = 0u;
    while (pos < ini_text.len) {
        size_t start = pos;
        while (pos < ini_text.len && ini_text.data[pos] != '\n') {
            pos++;
        }
        ofui_str_view_t line = ofui_sv_trim(ofui_sv_from_parts(ini_text.data + start, pos - start));
        if (pos < ini_text.len) {
            pos++;
        }
        if (line.len == 0u || line.data[0] == ';' || line.data[0] == '#') {
            continue;
        }
        if (line.data[0] == '[' && line.data[line.len - 1u] == ']') {
            ofui_sv_copy_to_buf(ofui_sv_from_parts(line.data + 1u, line.len - 2u), cur_sec,
                                sizeof(cur_sec));
            continue;
        }
        for (size_t k = 0u; k < line.len; k++) {
            if (line.data[k] == '=') {
                char kbuf[64];
                char vbuf[256];
                ofui_sv_copy_to_buf(ofui_sv_trim(ofui_sv_from_parts(line.data, k)), kbuf,
                                    sizeof(kbuf));
                ofui_sv_copy_to_buf(
                    ofui_sv_trim(ofui_sv_from_parts(line.data + k + 1u, line.len - k - 1u)), vbuf,
                    sizeof(vbuf));
                ofui_status_t st = ofui_svc_profile_write(svc, cur_sec, kbuf, vbuf);
                if (st != OFUI_OK) {
                    return st;
                }
                break;
            }
        }
    }
    return OFUI_OK;
}

ofui_services_t *ofui_services_default_get(void) {
    if (g_def_svc == NULL) {
        ofui_diag_t diag;
        (void)ofui_services_create(ofui_ctx_default_get(), &g_def_svc, &diag);
    }
    return g_def_svc;
}

void ofui_services_default_reset(void) {
    ofui_services_destroy(g_def_svc);
    g_def_svc = NULL;
}
