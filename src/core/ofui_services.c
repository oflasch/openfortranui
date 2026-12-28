#include "ofui/services.h"

#include <stdio.h>
#include <string.h>

#include "ofui/registry.h"

static ofui_services_t *g_def_svc = NULL;

static void svc_pal_timer_cb(void *user_data, int32_t timer_id) {
    ofui_services_t *svc = (ofui_services_t *)user_data;
    for (size_t i = 0u; i < OFUI_MAX_TIMERS; i++) {
        if (svc->timers[i].active && svc->timers[i].id == timer_id) {
            svc->timers[i].fire_count++;
            ofui_cb_reason_emit(ofui_kv_default_get(), "TIMER");
            (void)ofui_arg_invoke_cb(&svc->timers[i].cb, timer_id, NULL);
            return;
        }
    }
}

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
    if (svc == NULL) {
        return OFUI_IDCANCEL;
    }
    const ofui_pal_t *pal = ofui_ctx_pal(svc->ctx);
    int32_t ret = svc->scripted_msgbox_ret;
    if (pal->dialog_msgbox != NULL &&
        pal->dialog_msgbox(pal->backend_data, title != NULL ? title : "", body != NULL ? body : "",
                           (int32_t)style, &ret) == OFUI_OK) {
        return ret;
    }
    return svc->scripted_msgbox_ret;
}

ofui_status_t ofui_svc_get_file_name(ofui_services_t *svc,
                                     const char *title,
                                     const char *filter,
                                     bool save_mode,
                                     char *out_path,
                                     size_t cap) {
    if (svc == NULL || out_path == NULL || cap == 0u) {
        return OFUI_ERR_INVALID_ARG;
    }
    const ofui_pal_t *pal = ofui_ctx_pal(svc->ctx);
    if (pal->dialog_file != NULL &&
        pal->dialog_file(pal->backend_data, title, filter, save_mode, false, out_path, cap) ==
            OFUI_OK) {
        return OFUI_OK;
    }
    ofui_sv_copy_to_buf(ofui_sv_from_cstr(svc->scripted_file_path), out_path, cap);
    return OFUI_OK;
}

ofui_status_t ofui_svc_get_directory(ofui_services_t *svc,
                                     const char *title,
                                     char *out_path,
                                     size_t cap) {
    if (svc == NULL || out_path == NULL || cap == 0u) {
        return OFUI_ERR_INVALID_ARG;
    }
    const ofui_pal_t *pal = ofui_ctx_pal(svc->ctx);
    if (pal->dialog_file != NULL &&
        pal->dialog_file(pal->backend_data, title, NULL, false, true, out_path, cap) == OFUI_OK) {
        return OFUI_OK;
    }
    ofui_sv_copy_to_buf(ofui_sv_from_cstr(svc->scripted_file_path), out_path, cap);
    return OFUI_OK;
}

ofui_status_t ofui_svc_get_colour(ofui_services_t *svc,
                                  ofui_color_t initial,
                                  ofui_color_t *out_color) {
    if (svc == NULL || out_color == NULL) {
        return OFUI_ERR_INVALID_ARG;
    }
    const ofui_pal_t *pal = ofui_ctx_pal(svc->ctx);
    uint8_t r = initial.r, g = initial.g, b = initial.b;
    if (pal->dialog_colour != NULL &&
        pal->dialog_colour(pal->backend_data, initial.r, initial.g, initial.b, &r, &g, &b) ==
            OFUI_OK) {
        *out_color = ofui_color_rgb(r, g, b);
        return OFUI_OK;
    }
    *out_color = svc->scripted_color;
    return OFUI_OK;
}

ofui_status_t ofui_svc_get_font(ofui_services_t *svc,
                                const ofui_font_t *initial,
                                ofui_font_t *out_font) {
    if (svc == NULL || out_font == NULL) {
        return OFUI_ERR_INVALID_ARG;
    }
    const ofui_pal_t *pal = ofui_ctx_pal(svc->ctx);
    if (pal->dialog_font != NULL) {
        const char *fam = (initial != NULL) ? initial->family : "Helvetica";
        double sz = (initial != NULL) ? initial->size_pt : 12.0;
        ofui_font_t chosen = svc->scripted_font;
        if (pal->dialog_font(pal->backend_data, fam, sz, chosen.family, sizeof(chosen.family),
                             &chosen.size_pt) == OFUI_OK) {
            *out_font = chosen;
            return OFUI_OK;
        }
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
    const ofui_pal_t *pal = ofui_ctx_pal(svc->ctx);
    if (pal->clipboard_set != NULL) {
        (void)pal->clipboard_set(pal->backend_data, text);
    }
    return OFUI_OK;
}

ofui_status_t ofui_svc_clipboard_get(const ofui_services_t *svc, char *out_buf, size_t cap) {
    if (svc == NULL || out_buf == NULL || cap == 0u) {
        return OFUI_ERR_INVALID_ARG;
    }
    const ofui_pal_t *pal = ofui_ctx_pal(svc->ctx);
    if (pal->clipboard_get != NULL &&
        pal->clipboard_get(pal->backend_data, out_buf, cap) == OFUI_OK) {
        return OFUI_OK;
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
    const ofui_pal_t *pal = ofui_ctx_pal(svc->ctx);
    /* Replace existing timer with same ID if present */
    for (size_t i = 0u; i < OFUI_MAX_TIMERS; i++) {
        if (svc->timers[i].active && svc->timers[i].id == timer_id) {
            svc->timers[i].interval_ms = interval_ms;
            svc->timers[i].accum_ms = 0u;
            svc->timers[i].cb = cb;
            if (pal->timer_start != NULL) {
                (void)pal->timer_start(pal->backend_data, timer_id, interval_ms, svc_pal_timer_cb,
                                       svc);
            }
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
            if (pal->timer_start != NULL) {
                (void)pal->timer_start(pal->backend_data, timer_id, interval_ms, svc_pal_timer_cb,
                                       svc);
            }
            return OFUI_OK;
        }
    }
    return OFUI_ERR_STATE;
}

ofui_status_t ofui_svc_timer_kill(ofui_services_t *svc, int32_t timer_id) {
    if (svc == NULL) {
        return OFUI_ERR_INVALID_ARG;
    }
    const ofui_pal_t *pal = ofui_ctx_pal(svc->ctx);
    for (size_t i = 0u; i < OFUI_MAX_TIMERS; i++) {
        if (svc->timers[i].active && svc->timers[i].id == timer_id) {
            svc->timers[i].active = false;
            if (pal->timer_stop != NULL) {
                (void)pal->timer_stop(pal->backend_data, timer_id);
            }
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
            ofui_cb_reason_emit(ofui_kv_default_get(), "TIMER");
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
    const ofui_pal_t *pal = ofui_ctx_pal(svc->ctx);
    if (pal->audio_beep != NULL) {
        pal->audio_beep(pal->backend_data);
    }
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

/* ---------- Pure C17 RIFF/WAV 16-bit PCM Codec ---------- */

#define OFUI_MAX_WAV_FILES 8u

struct ofui_wav_file {
    bool in_use;
    bool writing;
    FILE *fp;
    int32_t channels;
    int32_t sample_rate;
    uint32_t data_bytes;
};

static struct ofui_wav_file g_wavs[OFUI_MAX_WAV_FILES];

static void wav_put_u16(uint8_t *p, uint16_t v) {
    p[0] = (uint8_t)(v & 0xFFu);
    p[1] = (uint8_t)((v >> 8) & 0xFFu);
}

static void wav_put_u32(uint8_t *p, uint32_t v) {
    p[0] = (uint8_t)(v & 0xFFu);
    p[1] = (uint8_t)((v >> 8) & 0xFFu);
    p[2] = (uint8_t)((v >> 16) & 0xFFu);
    p[3] = (uint8_t)((v >> 24) & 0xFFu);
}

static uint16_t wav_get_u16(const uint8_t *p) {
    return (uint16_t)((uint16_t)p[0] | ((uint16_t)p[1] << 8));
}

static uint32_t wav_get_u32(const uint8_t *p) {
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) |
           ((uint32_t)p[3] << 24);
}

static void wav_write_header(FILE *fp, int32_t channels, int32_t sample_rate, uint32_t data_bytes) {
    uint8_t hdr[44];
    memcpy(hdr + 0, "RIFF", 4u);
    wav_put_u32(hdr + 4, 36u + data_bytes);
    memcpy(hdr + 8, "WAVEfmt ", 8u);
    wav_put_u32(hdr + 16, 16u);
    wav_put_u16(hdr + 20, 1u);
    wav_put_u16(hdr + 22, (uint16_t)channels);
    wav_put_u32(hdr + 24, (uint32_t)sample_rate);
    uint32_t block_align = (uint32_t)channels * 2u;
    wav_put_u32(hdr + 28, (uint32_t)sample_rate * block_align);
    wav_put_u16(hdr + 32, (uint16_t)block_align);
    wav_put_u16(hdr + 34, 16u);
    memcpy(hdr + 36, "data", 4u);
    wav_put_u32(hdr + 40, data_bytes);
    (void)fwrite(hdr, 1u, sizeof(hdr), fp);
}

static int32_t wav_alloc_slot(void) {
    for (size_t i = 0u; i < OFUI_MAX_WAV_FILES; i++) {
        if (!g_wavs[i].in_use) {
            return (int32_t)i + 1;
        }
    }
    return 0;
}

ofui_status_t ofui_wav_open_read(const char *path,
                                 int32_t *out_channels,
                                 int32_t *out_samples,
                                 int32_t *out_sample_rate,
                                 int32_t *out_handle) {
    if (path == NULL || out_channels == NULL || out_samples == NULL || out_sample_rate == NULL ||
        out_handle == NULL) {
        return OFUI_ERR_INVALID_ARG;
    }
    *out_handle = 0;
    int32_t h = wav_alloc_slot();
    if (h == 0) {
        return OFUI_ERR_STATE;
    }
    FILE *fp = fopen(path, "rb");
    if (fp == NULL) {
        return OFUI_ERR_NOT_FOUND;
    }
    uint8_t hdr[44];
    if (fread(hdr, 1u, sizeof(hdr), fp) != sizeof(hdr) || memcmp(hdr, "RIFF", 4u) != 0 ||
        memcmp(hdr + 8, "WAVE", 4u) != 0) {
        fclose(fp);
        return OFUI_ERR_PARSE;
    }
    int32_t ch = (int32_t)wav_get_u16(hdr + 22);
    int32_t sr = (int32_t)wav_get_u32(hdr + 24);
    uint32_t dbytes = wav_get_u32(hdr + 40);
    if (ch < 1 || ch > 2 || sr <= 0) {
        fclose(fp);
        return OFUI_ERR_PARSE;
    }
    struct ofui_wav_file *wf = &g_wavs[(size_t)(h - 1)];
    wf->in_use = true;
    wf->writing = false;
    wf->fp = fp;
    wf->channels = ch;
    wf->sample_rate = sr;
    wf->data_bytes = dbytes;
    *out_channels = ch;
    *out_sample_rate = sr;
    *out_samples = (int32_t)(dbytes / ((uint32_t)ch * 2u));
    *out_handle = h;
    return OFUI_OK;
}

ofui_status_t ofui_wav_open_write(const char *path,
                                  int32_t channels,
                                  int32_t sample_rate,
                                  int32_t *out_handle) {
    if (path == NULL || (channels != 1 && channels != 2) || sample_rate <= 0 ||
        out_handle == NULL) {
        return OFUI_ERR_INVALID_ARG;
    }
    *out_handle = 0;
    int32_t h = wav_alloc_slot();
    if (h == 0) {
        return OFUI_ERR_STATE;
    }
    FILE *fp = fopen(path, "wb");
    if (fp == NULL) {
        return OFUI_ERR_BACKEND;
    }
    wav_write_header(fp, channels, sample_rate, 0u);
    struct ofui_wav_file *wf = &g_wavs[(size_t)(h - 1)];
    wf->in_use = true;
    wf->writing = true;
    wf->fp = fp;
    wf->channels = channels;
    wf->sample_rate = sample_rate;
    wf->data_bytes = 0u;
    *out_handle = h;
    return OFUI_OK;
}

ofui_status_t ofui_wav_read(int32_t handle, int16_t *left, int16_t *right, int32_t count) {
    if (handle < 1 || (size_t)handle > OFUI_MAX_WAV_FILES || left == NULL || count < 0) {
        return OFUI_ERR_INVALID_ARG;
    }
    struct ofui_wav_file *wf = &g_wavs[(size_t)(handle - 1)];
    if (!wf->in_use || wf->writing) {
        return OFUI_ERR_STATE;
    }
    for (int32_t i = 0; i < count; i++) {
        uint8_t s[2] = {0u, 0u};
        (void)fread(s, 1u, 2u, wf->fp);
        int16_t lv = (int16_t)wav_get_u16(s);
        left[i] = lv;
        int16_t rv = lv;
        if (wf->channels == 2) {
            uint8_t s2[2] = {0u, 0u};
            (void)fread(s2, 1u, 2u, wf->fp);
            rv = (int16_t)wav_get_u16(s2);
        }
        if (right != NULL) {
            right[i] = rv;
        }
    }
    return OFUI_OK;
}

ofui_status_t ofui_wav_write(int32_t handle,
                             const int16_t *left,
                             const int16_t *right,
                             int32_t count) {
    if (handle < 1 || (size_t)handle > OFUI_MAX_WAV_FILES || left == NULL || count < 0) {
        return OFUI_ERR_INVALID_ARG;
    }
    struct ofui_wav_file *wf = &g_wavs[(size_t)(handle - 1)];
    if (!wf->in_use || !wf->writing) {
        return OFUI_ERR_STATE;
    }
    for (int32_t i = 0; i < count; i++) {
        uint8_t s[2];
        wav_put_u16(s, (uint16_t)left[i]);
        (void)fwrite(s, 1u, 2u, wf->fp);
        wf->data_bytes += 2u;
        if (wf->channels == 2) {
            int16_t rv = (right != NULL) ? right[i] : left[i];
            wav_put_u16(s, (uint16_t)rv);
            (void)fwrite(s, 1u, 2u, wf->fp);
            wf->data_bytes += 2u;
        }
    }
    return OFUI_OK;
}

ofui_status_t ofui_wav_close(int32_t handle) {
    if (handle < 1 || (size_t)handle > OFUI_MAX_WAV_FILES) {
        return OFUI_ERR_INVALID_ARG;
    }
    struct ofui_wav_file *wf = &g_wavs[(size_t)(handle - 1)];
    if (!wf->in_use) {
        return OFUI_ERR_NOT_FOUND;
    }
    if (wf->writing) {
        (void)fseek(wf->fp, 0, SEEK_SET);
        wav_write_header(wf->fp, wf->channels, wf->sample_rate, wf->data_bytes);
    }
    fclose(wf->fp);
    memset(wf, 0, sizeof(*wf));
    return OFUI_OK;
}

ofui_status_t ofui_wav_write_all(const char *path,
                                 int32_t channels,
                                 int32_t sample_rate,
                                 int32_t count,
                                 const int16_t *left,
                                 const int16_t *right) {
    int32_t h = 0;
    ofui_status_t st = ofui_wav_open_write(path, channels, sample_rate, &h);
    if (st != OFUI_OK) {
        return st;
    }
    st = ofui_wav_write(h, left, right, count);
    (void)ofui_wav_close(h);
    return st;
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
