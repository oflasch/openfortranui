#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef __APPLE__
#include <OpenGL/gl.h>
#include "ofui/pal_cocoa.h"
#endif

#include "ofui/controls.h"
#include "ofui/ctx.h"
#include "ofui/gl_print.h"
#include "ofui/graphics.h"
#include "ofui/plot.h"
#include "ofui/registry.h"
#include "ofui/runtime.h"
#include "ofui/tex.h"
#include "ofui_qa_capture.h"
#include "ofui_visual_qa.h"

static int32_t dummy_cb(void) {
    return 1;
}

static void gl_scene_paint(int32_t width, int32_t height, void *user_data) {
    (void)user_data;
#ifdef __APPLE__
    glViewport(0, 0, width, height);
    glClearColor(0.08f, 0.12f, 0.24f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    glBegin(GL_TRIANGLES);
    glColor3f(0.95f, 0.30f, 0.25f);
    glVertex2f(0.0f, 0.72f);
    glColor3f(0.25f, 0.85f, 0.45f);
    glVertex2f(-0.72f, -0.58f);
    glColor3f(0.25f, 0.55f, 0.98f);
    glVertex2f(0.72f, -0.58f);
    glEnd();
    glFlush();
#else
    (void)width;
    (void)height;
#endif
}

typedef struct scene_writer {
    FILE *fp;
    int count;
    const char *out_dir;
    const char *platform_dir;
} scene_writer_t;

static void write_scene_json(scene_writer_t *sw,
                             const char *name,
                             const char *native_rel,
                             const char *const *core_rels,
                             size_t core_count,
                             int32_t win_w,
                             int32_t win_h,
                             bool has_statusbar,
                             const ofui_form_t *form,
                             ofui_qa_get_frame_fn get_frame) {
    ofui_qa_report_t rep;
    memset(&rep, 0, sizeof(rep));
    (void)ofui_qa_audit_form(form, win_w, win_h, has_statusbar, get_frame, 1, &rep);

    if (sw->count > 0) {
        fprintf(sw->fp, ",\n");
    }
    sw->count++;

    fprintf(sw->fp, "    {\n");
    fprintf(sw->fp, "      \"name\": \"%s\",\n", name);
    fprintf(sw->fp, "      \"native_png\": \"%s\",\n", native_rel);
    fprintf(sw->fp, "      \"core_pngs\": [");
    for (size_t i = 0u; i < core_count; i++) {
        fprintf(sw->fp, "%s\"%s\"", i > 0u ? ", " : "", core_rels[i]);
    }
    fprintf(sw->fp, "],\n");
    fprintf(sw->fp, "      \"win_w\": %d,\n", win_w);
    fprintf(sw->fp, "      \"win_h\": %d,\n", win_h);
    fprintf(sw->fp, "      \"has_statusbar\": %s,\n", has_statusbar ? "true" : "false");
    fprintf(sw->fp, "      \"audit_issues\": %zu,\n", rep.issue_count);
    fprintf(sw->fp, "      \"issue_messages\": [");
    for (size_t i = 0u; i < rep.issue_count; i++) {
        fprintf(sw->fp, "%s\"%s\"", i > 0u ? ", " : "", rep.issues[i].message);
    }
    fprintf(sw->fp, "],\n");
    fprintf(sw->fp, "      \"controls\": [\n");
    for (size_t i = 0u; i < form->control_count; i++) {
        const ofui_ctrl_t *c = &form->controls[i];
        int32_t nx = c->rect.x, ny = c->rect.y, nw = c->rect.w, nh = c->rect.h;
        bool has_native = false;
        if (get_frame != NULL && c->native_handle != 0u &&
            get_frame(c->native_handle, &nx, &ny, &nw, &nh) == OFUI_OK) {
            has_native = true;
        }
        bool is_ws_only = (c->kind == OFUI_CTRL_STATIC);
        if (is_ws_only) {
            const char *txt = c->text_value[0] != '\0' ? c->text_value : c->label;
            for (const char *p = txt; *p != '\0'; p++) {
                if (*p != ' ' && *p != '\t' && *p != '\r' && *p != '\n') {
                    is_ws_only = false;
                    break;
                }
            }
        }
        fprintf(sw->fp,
                "        {\"id\": %d, \"kind\": %d, \"visible\": %s, \"is_spacer\": %s, "
                "\"has_owned_canvas\": %s, \"has_native\": %s, "
                "\"solved\": [%d, %d, %d, %d], \"native\": [%d, %d, %d, %d]}%s\n",
                c->id, (int)c->kind, c->visible ? "true" : "false",
                is_ws_only ? "true" : "false",
                c->owned_canvas != NULL ? "true" : "false", has_native ? "true" : "false",
                c->rect.x, c->rect.y, c->rect.w, c->rect.h, nx, ny, nw, nh,
                (i + 1u < form->control_count) ? "," : "");
    }
    fprintf(sw->fp, "      ]\n");
    fprintf(sw->fp, "    }");
}

static int save_canvas_png(const char *out_dir, const char *rel, const ofui_canvas_t *cv) {
    if (cv == NULL || cv->rgba == NULL || cv->width <= 0 || cv->height <= 0) {
        return 1;
    }
    char path[512];
    snprintf(path, sizeof(path), "%s/%s", out_dir, rel);
    return ofui_qa_write_png_rgba(path, cv->rgba, cv->width, cv->height) == OFUI_OK ? 0 : 1;
}

static int capture_and_record(scene_writer_t *sw,
                              const char *name,
                              bool has_statusbar,
                              const char *const *core_rels,
                              size_t core_count,
#ifdef __APPLE__
                              const ofui_cocoa_state_t *cst,
#else
                              const void *cst,
#endif
                              uintptr_t win_handle,
                              int32_t fallback_w,
                              int32_t fallback_h) {
    char native_rel[160];
    snprintf(native_rel, sizeof(native_rel), "%s/%s.png", sw->platform_dir, name);
    char native_path[512];
    snprintf(native_path, sizeof(native_path), "%s/%s", sw->out_dir, native_rel);

    ofui_form_t *form = ofui_form_get_active();
    if (form == NULL) {
        return 1;
    }

    uint8_t *rgba = NULL;
    int32_t w = fallback_w;
    int32_t h = fallback_h;
    ofui_qa_get_frame_fn get_frame = NULL;
    ofui_status_t st = OFUI_ERR_NOT_SUPPORTED;
#ifdef __APPLE__
    if (cst != NULL) {
        st = ofui_qa_cocoa_capture_window(cst, win_handle, &rgba, &w, &h);
        get_frame = ofui_qa_cocoa_get_ctrl_frame;
    }
#else
    (void)cst;
    (void)win_handle;
#endif
    if (st != OFUI_OK) {
        st = ofui_qa_headless_capture_form(form, w, h, &rgba);
    }
    if (st != OFUI_OK || rgba == NULL) {
        return 1;
    }
    ofui_status_t wst = ofui_qa_write_png_rgba(native_path, rgba, w, h);
    free(rgba);
    if (wst != OFUI_OK) {
        return 1;
    }
    write_scene_json(sw, name, native_rel, core_rels, core_count, w, h, has_statusbar, form,
                     get_frame);
    return 0;
}

static void draw_2d_gallery(ofui_canvas_t *c) {
    const double pi = 3.14159265358979323846;
    int32_t w = c->width;
    int32_t h = c->height;
    ofui_canvas_clear(c, ofui_color_rgb(255u, 255u, 255u));
    ofui_canvas_set_pen(c, ofui_color_rgb(30u, 60u, 120u), 2, false);
    ofui_canvas_draw_rect(c, 8, 8, w - 16, h - 16);

    /* Panel 1: LaTeX + cubic Bezier */
    ofui_canvas_set_brush(c, ofui_color_rgb(236u, 244u, 255u), false);
    ofui_canvas_fill_rect(c, 18, 16, 160, h - 64);
    ofui_canvas_set_pen(c, ofui_color_rgb(160u, 190u, 230u), 1, false);
    ofui_canvas_draw_rect(c, 18, 16, 160, h - 64);
    ofui_canvas_set_pen(c, ofui_color_rgb(30u, 60u, 120u), 1, false);
    ofui_canvas_draw_text(c, 26, 22, "LATEX + BEZIER");
    (void)ofui_tex_render(c, 28, 42, "\\frac{-b \\pm \\sqrt{b^2-4ac}}{2a}",
                          ofui_color_rgb(20u, 20u, 20u));
    int32_t bx[4] = {28, 72, 126, 168};
    int32_t by[4] = {h - 58, h - 110, h - 50, h - 88};
    ofui_canvas_set_pen(c, ofui_color_rgb(180u, 40u, 140u), 2, false);
    ofui_canvas_draw_bezier(c, bx[0], by[0], bx[1], by[1], bx[2], by[2], bx[3], by[3]);
    ofui_canvas_set_pen(c, ofui_color_rgb(130u, 150u, 180u), 1, true);
    ofui_canvas_draw_polyline(c, bx, by, 4u);

    /* Panel 2: Filled star polygon + flood-filled ellipse + styled lines */
    ofui_canvas_set_pen(c, ofui_color_rgb(200u, 208u, 220u), 1, false);
    ofui_canvas_draw_rect(c, 188, 16, 156, h - 64);
    ofui_canvas_set_pen(c, ofui_color_rgb(30u, 60u, 120u), 1, false);
    ofui_canvas_draw_text(c, 196, 22, "POLYGON & STYLES");
    int32_t sx[10], sy[10];
    for (int k = 0; k < 10; k++) {
        double ang = -0.5 * pi + (double)k * pi / 5.0;
        double rad = (k % 2 == 0) ? 36.0 : 15.0;
        sx[k] = 234 + (int32_t)lround(rad * cos(ang));
        sy[k] = 82 + (int32_t)lround(rad * sin(ang));
    }
    ofui_canvas_set_brush(c, ofui_color_rgb(245u, 196u, 65u), false);
    ofui_canvas_fill_polygon(c, sx, sy, 10u);
    ofui_canvas_set_pen(c, ofui_color_rgb(150u, 95u, 15u), 1, false);
    ofui_canvas_draw_polyline(c, sx, sy, 10u);
    ofui_canvas_draw_line(c, sx[9], sy[9], sx[0], sy[0]);

    ofui_canvas_set_pen(c, ofui_color_rgb(180u, 40u, 40u), 1, false);
    ofui_canvas_draw_ellipse(c, 308, 82, 26, 30);
    ofui_canvas_flood_fill_surface(c, 308, 82, ofui_color_rgb(255u, 255u, 255u),
                                   ofui_color_rgb(255u, 210u, 210u));

    ofui_canvas_set_pen(c, ofui_color_rgb(30u, 90u, 170u), 3, false);
    ofui_canvas_draw_line(c, 198, h - 90, 334, h - 90);
    ofui_canvas_set_pen(c, ofui_color_rgb(20u, 130u, 70u), 2, true);
    ofui_canvas_draw_line(c, 198, h - 74, 334, h - 74);
    ofui_canvas_set_pen(c, ofui_color_rgb(180u, 50u, 50u), 2, true);
    ofui_canvas_draw_line(c, 198, h - 58, 334, h - 58);

    /* Panel 3: Parametric 3:2 Lissajous figure */
    ofui_canvas_set_brush(c, ofui_color_rgb(250u, 252u, 255u), false);
    ofui_canvas_fill_rect(c, 354, 16, w - 372, h - 64);
    ofui_canvas_set_pen(c, ofui_color_rgb(200u, 208u, 220u), 1, false);
    ofui_canvas_draw_rect(c, 354, 16, w - 372, h - 64);
    ofui_canvas_set_pen(c, ofui_color_rgb(30u, 60u, 120u), 1, false);
    ofui_canvas_draw_text(c, 364, 22, "LISSAJOUS 3:2");
    int32_t lx[90], ly[90];
    for (int k = 0; k < 90; k++) {
        double t = 2.0 * pi * (double)k / 89.0;
        lx[k] = (354 + w - 18) / 2 + (int32_t)lround(52.0 * sin(3.0 * t + 0.4));
        ly[k] = (40 + h - 52) / 2 + (int32_t)lround(52.0 * sin(2.0 * t));
    }
    ofui_canvas_set_pen(c, ofui_color_rgb(20u, 120u, 150u), 2, false);
    ofui_canvas_draw_polyline(c, lx, ly, 90u);

    /* Bottom RGB spectrum ramp */
    int32_t gx1 = 18;
    int32_t gx2 = w - 18;
    for (int32_t gx = gx1; gx <= gx2; gx++) {
        double t = (double)(gx - gx1) / (double)(gx2 - gx1);
        uint8_t rc = (uint8_t)lround(255.0 * fmax(0.0, fmin(1.0, 1.5 - fabs(4.0 * t - 3.0))));
        uint8_t gc = (uint8_t)lround(255.0 * fmax(0.0, fmin(1.0, 1.5 - fabs(4.0 * t - 2.0))));
        uint8_t bc = (uint8_t)lround(255.0 * fmax(0.0, fmin(1.0, 1.5 - fabs(4.0 * t - 1.0))));
        ofui_canvas_set_pen(c, ofui_color_rgb(rc, gc, bc), 1, false);
        ofui_canvas_draw_line(c, gx, h - 40, gx, h - 32);
    }
    ofui_canvas_set_pen(c, ofui_color_rgb(40u, 40u, 40u), 1, false);
    ofui_canvas_draw_text(c, 22, h - 28, "CLEARWIN+ 2D GRAPHICS GALLERY");
}

int main(int argc, char **argv) {
    const char *out_dir = (argc >= 2 && argv[1][0] != '\0') ? argv[1] : "visual_gallery";
    const char *platform_dir =
#ifdef __APPLE__
        "macos";
#else
        "headless";
#endif

    char manifest_path[512];
    snprintf(manifest_path, sizeof(manifest_path), "%s/manifest.json", out_dir);
    FILE *mfp = fopen(manifest_path, "wb");
    if (mfp == NULL) {
        fprintf(stderr, "ofui_visual_capture: cannot open %s\n", manifest_path);
        return 1;
    }

    fprintf(mfp, "{\n  \"platform\": \"%s\",\n  \"scenes\": [\n", platform_dir);
    scene_writer_t sw = {mfp, 0, out_dir, platform_dir};

    ofui_diag_t diag;
    int err = 0;

    /* Helper macro-free setup per scene */
    for (int scene_idx = 1; scene_idx <= 6 && err == 0; scene_idx++) {
        ofui_plot_default_opts_reset();
        ofui_canvas_default_reset();
        ofui_gl_default_reset();
        ofui_kv_default_reset();
        (void)ofui_kv_set_int(ofui_kv_default_get(), ofui_sv_from_cstr("PROGRESS_VALUE"), 50);

#ifdef __APPLE__
        ofui_cocoa_state_t cst;
        memset(&cst, 0, sizeof(cst));
        cst.offscreen_mode = true;
        ofui_pal_t pal = ofui_pal_cocoa_make(&cst);
#else
        ofui_headless_state_t hst;
        memset(&hst, 0, sizeof(hst));
        ofui_pal_t pal = ofui_pal_headless_make(&hst);
        const void *cst = NULL;
#endif
        ofui_ctx_t *ctx = NULL;
        ofui_runtime_t *rt = NULL;
        if (ofui_ctx_create(NULL, &pal, &ctx, &diag) != OFUI_OK ||
            ofui_runtime_create(ctx, &rt, &diag) != OFUI_OK) {
            err = 1;
            break;
        }
        ofui_runtime_bind_default(rt);

        if (scene_idx == 1) {
            /* Scene 01: Full clearwin_tour layout + %eq + %pl */
            char plot_title[32] = "Damped Oscillator";
            double freq = 2.0, damping = 0.35;
            int32_t n_samples = 120, show_grid = 1, link_mode = 2;
            double y_wave[200];
            for (int k = 0; k < n_samples; k++) {
                double t = (double)k / (double)(n_samples - 1);
                y_wave[k] = exp(-damping * t) * cos(6.283185307179586 * freq * t);
            }
            ofui_arg_list_t args;
            memset(&args, 0, sizeof(args));
            int idx = 0;
            for (int i = 0; i < 11; i++) {
                args.items[idx++] = (ofui_arg_t){OFUI_ARG_CALLBACK, 0u, {0u, 0u}, 0u, NULL,
                                                 {OFUI_CB_NOARG, dummy_cb, NULL, 0}};
            }
            args.items[idx++] = (ofui_arg_t){OFUI_ARG_CHAR, 0u, {0u, 0u}, 32u, plot_title, {0}};
            args.items[idx++] = (ofui_arg_t){OFUI_ARG_REAL64, 0u, {0u, 0u}, 8u, &freq, {0}};
            args.items[idx++] = (ofui_arg_t){OFUI_ARG_REAL64, 0u, {0u, 0u}, 8u, &damping, {0}};
            args.items[idx++] = (ofui_arg_t){OFUI_ARG_INT32, 0u, {0u, 0u}, 4u, &n_samples, {0}};
            args.items[idx++] = (ofui_arg_t){OFUI_ARG_LOGICAL, 0u, {0u, 0u}, 4u, &show_grid, {0}};
            args.items[idx++] = (ofui_arg_t){OFUI_ARG_INT32, 0u, {0u, 0u}, 4u, &link_mode, {0}};
            args.items[idx++] = (ofui_arg_t){OFUI_ARG_INT32, 0u, {0u, 0u}, 4u, &link_mode, {0}};
            args.items[idx++] = (ofui_arg_t){OFUI_ARG_INT32, 0u, {0u, 0u}, 4u, &link_mode, {0}};
            args.items[idx++] = (ofui_arg_t){OFUI_ARG_REAL64, 1u, {200u, 0u}, 8u, y_wave, {0}};
            args.items[idx++] = (ofui_arg_t){OFUI_ARG_INT32, 0u, {0u, 0u}, 4u, &n_samples, {0}};
            args.items[idx++] = (ofui_arg_t){OFUI_ARG_CALLBACK, 0u, {0u, 0u}, 0u, NULL,
                                             {OFUI_CB_NOARG, dummy_cb, NULL, 0}};
            args.count = (size_t)idx;

            const char *fmt =
                "%ca[OpenFortranUI - ClearWin+ Fortran 95 Tour]%sz[600,660]%lw"
                "%mn[&File[&Plot Wave,&Export SVG & WAV,-,E&xit],&Tools[&2D Canvas,&Edit Notes,&Reset Defaults,&About]]"
                "%mb[Plot,Canvas,Notes,Export]%sb"
                "%cn%bf%tc[blue]OpenFortranUI ClearWin+ Interactive Tour%`bf%`tc%nl%nl"
                "%ob[Damped Oscillator Parameters]"
                "Title:     %24rs%nl"
                "Freq (Hz): %fl[0.25,5.0]%.2rf   Damping: %fl[0.0,3.0]%.2rf%nl"
                "Samples:   %il[24,200]%rd     %`rb[Show Gridlines]%nl"
                "Style:     %rb[Lines]  %rb[Curves]  %rb[Columns]%nl"
                "Progress:  %br"
                "%cb%nl"
                "%ob[Live Scientific Plot (%pl) & LaTeX Equation (%eq)]"
                "%eq[\\int_0^\\infty e^{-\\gamma t}\\cos(\\omega t)\\,dt = \\frac{\\gamma}{\\gamma^2+\\omega^2}]%nl"
                "%pl[520,230,title=\"Damped Oscillator (f=2.00 Hz | g=0.35 | N=120)\","
                "x_axis=\"Sample (0..1 s)\",y_axis=Amplitude,x_sigfigs=4,y_sigfigs=3,frame,gridlines]"
                "%cb%nl"
                "%cn%bt[Reset Defaults]  %bt[About,ABOUT]  %bt[Quit,EXIT]";
            int32_t wid = 0;
            if (ofui_runtime_open_window(rt, ofui_sv_from_cstr(fmt), &args, &wid, &diag) !=
                OFUI_OK) {
                err = 1;
            } else {
                const char *cores[2] = {"core/scene_01_plot.png", "core/scene_01_eq.png"};
                err |= save_canvas_png(out_dir, cores[0], ofui_canvas_default_get());
                ofui_form_t *f = ofui_form_get_active();
                const ofui_canvas_t *eq_cv = NULL;
                for (size_t i = 0u; f != NULL && i < f->control_count; i++) {
                    if (f->controls[i].owned_canvas != NULL) {
                        eq_cv = f->controls[i].owned_canvas;
                        break;
                    }
                }
                err |= save_canvas_png(out_dir, cores[1], eq_cv);
                uintptr_t wh = (uintptr_t)ofui_runtime_get_window_handle(rt, wid);
                err |= capture_and_record(&sw, "scene_01_clearwin_tour", true, cores, 2u,
                                          &cst, wh, 600, 660);
            }
        } else if (scene_idx == 2) {
            /* Scene 02: Parametric Fermat Spiral (%pl[360,260,x_array]) */
            double x[120], y[120];
            int32_t n = 120;
            for (int i = 0; i < n; i++) {
                double th = 0.25 * (double)i;
                double r = sqrt(th);
                x[i] = r * cos(th);
                y[i] = r * sin(th);
            }
            ofui_arg_list_t args;
            memset(&args, 0, sizeof(args));
            args.items[0] = (ofui_arg_t){OFUI_ARG_REAL64, 1u, {120u, 0u}, 8u, x, {0}};
            args.items[1] = (ofui_arg_t){OFUI_ARG_REAL64, 1u, {120u, 0u}, 8u, y, {0}};
            args.items[2] = (ofui_arg_t){OFUI_ARG_INT32, 0u, {0u, 0u}, 4u, &n, {0}};
            args.count = 3u;
            const char *fmt =
                "%ca[Fermat Spiral]%lw%cn%bfFermat Spiral%`bf%nl"
                "%pl[360,260,x_array,title=\"Fermat Spiral\",x_axis=X,y_axis=Y,frame,gridlines,colour=blue,width=2,smoothing=4]%nl"
                "%cn%bt[Close,EXIT]";
            int32_t wid = 0;
            if (ofui_runtime_open_window(rt, ofui_sv_from_cstr(fmt), &args, &wid, &diag) !=
                OFUI_OK) {
                err = 1;
            } else {
                const char *cores[1] = {"core/scene_02_fermat_spiral.png"};
                err |= save_canvas_png(out_dir, cores[0], ofui_canvas_default_get());
                uintptr_t wh = (uintptr_t)ofui_runtime_get_window_handle(rt, wid);
                err |= capture_and_record(&sw, "scene_02_fermat_spiral", false, cores, 1u,
                                          &cst, wh, 400, 340);
            }
        } else if (scene_idx == 3) {
            /* Scene 03: Multi-formula LaTeX Gallery (%eq) */
            const char *fmt =
                "%ca[LaTeX Math Gallery]%lw%cn%bfLaTeX Math Typesetting%`bf%nl"
                "%ob[Quadratic Formula]%eq[x = \\frac{-b \\pm \\sqrt{b^2 - 4ac}}{2a}]%cb%nl"
                "%ob[Laplace Integral]%eq[\\int_0^\\infty e^{-\\gamma t}\\cos(\\omega t)\\,dt = \\frac{\\gamma}{\\gamma^2 + \\omega^2}]%cb%nl"
                "%ob[Basel & Accents]%eq[\\sum_{n\\ge 1}^{\\infty} \\frac{1}{n^2} = \\frac{\\pi^2}{6},\\; \\sqrt{\\hat{x} + \\bar{y} + \\vec{v}}]%cb%nl"
                "%cn%bt[Close,EXIT]";
            int32_t wid = 0;
            if (ofui_runtime_open_window(rt, ofui_sv_from_cstr(fmt), NULL, &wid, &diag) !=
                OFUI_OK) {
                err = 1;
            } else {
                const char *cores[1] = {"core/scene_03_latex_eq1.png"};
                ofui_form_t *f = ofui_form_get_active();
                const ofui_canvas_t *eq_cv = NULL;
                for (size_t i = 0u; f != NULL && i < f->control_count; i++) {
                    if (f->controls[i].owned_canvas != NULL) {
                        eq_cv = f->controls[i].owned_canvas;
                        break;
                    }
                }
                err |= save_canvas_png(out_dir, cores[0], eq_cv);
                uintptr_t wh = (uintptr_t)ofui_runtime_get_window_handle(rt, wid);
                err |= capture_and_record(&sw, "scene_03_latex_gallery", false, cores, 1u,
                                          &cst, wh, 460, 380);
            }
        } else if (scene_idx == 4) {
            /* Scene 04: 2D Graphics Gallery (%gr[520,230]) */
            const char *fmt =
                "%ca[ClearWin+ 2D Graphics Gallery]%lw"
                "%gr[520,230]%nl"
                "%cn%bt[Close,EXIT]";
            int32_t wid = 0;
            if (ofui_runtime_open_window(rt, ofui_sv_from_cstr(fmt), NULL, &wid, &diag) !=
                OFUI_OK) {
                err = 1;
            } else {
                draw_2d_gallery(ofui_canvas_default_get());
                ofui_canvas_notify_changed();
                const char *cores[1] = {"core/scene_04_graphics_2d.png"};
                err |= save_canvas_png(out_dir, cores[0], ofui_canvas_default_get());
                uintptr_t wh = (uintptr_t)ofui_runtime_get_window_handle(rt, wid);
                err |= capture_and_record(&sw, "scene_04_graphics_2d", false, cores, 1u,
                                          &cst, wh, 560, 300);
            }
        } else if (scene_idx == 5) {
            /* Scene 05: Pivot Resize (%pv / %nd / %nr) base + enlarged */
            const char *fmt =
                "%ca[Pivot Resize Anchor]%sz[500,240]%ww[resizable]%lw"
                "%ap[12,12]%eb%ap[200,80]%pv"
                "%ap[12,150]%nr%bt[Bottom Left]"
                "%ap[390,20]%nd%bt[Top Right]";
            int32_t wid = 0;
            if (ofui_runtime_open_window(rt, ofui_sv_from_cstr(fmt), NULL, &wid, &diag) !=
                OFUI_OK) {
                err = 1;
            } else {
                uintptr_t wh = (uintptr_t)ofui_runtime_get_window_handle(rt, wid);
                err |= capture_and_record(&sw, "scene_05_pivot_base", false, NULL, 0u,
                                          &cst, wh, 500, 240);
                (void)ofui_runtime_resize_window(rt, wid, 620, 320);
                err |= capture_and_record(&sw, "scene_05_pivot_resized", false, NULL, 0u,
                                          &cst, wh, 620, 320);
            }
        } else if (scene_idx == 6) {
            /* Scene 06: Live OpenGL 3D (%og) offscreen FBO */
            ofui_gl_set_paint_cb(ofui_gl_default_get(), gl_scene_paint, NULL);
            const char *fmt =
                "%ca[OpenGL 3D]%lw%cn%bfLive macOS CGL OpenGL Viewport%`bf%nl"
                "%og%nl"
                "%cn%bt[Close,EXIT]";
            int32_t wid = 0;
            if (ofui_runtime_open_window(rt, ofui_sv_from_cstr(fmt), NULL, &wid, &diag) !=
                OFUI_OK) {
                err = 1;
            } else {
                const char *cores[1] = {"core/scene_06_opengl_3d.png"};
                ofui_gl_region_t *gl = ofui_gl_default_get();
                char gl_path[512];
                snprintf(gl_path, sizeof(gl_path), "%s/%s", out_dir, cores[0]);
                err |= (ofui_qa_write_png_rgba(gl_path, gl->rgba, gl->attrs.width,
                                               gl->attrs.height) == OFUI_OK)
                           ? 0
                           : 1;
                uintptr_t wh = (uintptr_t)ofui_runtime_get_window_handle(rt, wid);
                err |= capture_and_record(&sw, "scene_06_opengl_3d", false, cores, 1u,
                                          &cst, wh, 380, 320);
            }
            ofui_gl_set_paint_cb(ofui_gl_default_get(), NULL, NULL);
        }

        ofui_runtime_default_reset();
        ofui_runtime_destroy(rt);
        ofui_ctx_destroy(ctx);
    }

    fprintf(mfp, "\n  ]\n}\n");
    fclose(mfp);
    return err;
}
