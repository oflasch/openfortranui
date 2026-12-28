#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "ofui/gl_print.h"
#include "ofui_test.h"
#ifdef __APPLE__
#include "ofui/pal_cocoa.h"
#endif

typedef struct fail_alloc_state {
    int fail_after;
    int count;
} fail_alloc_state_t;

static void *fail_malloc(void *ud, size_t sz) {
    fail_alloc_state_t *st = (fail_alloc_state_t *)ud;
    if (st->count >= st->fail_after) {
        return NULL;
    }
    st->count++;
    return malloc(sz);
}

static void *fail_realloc(void *ud, void *ptr, size_t sz) {
    fail_alloc_state_t *st = (fail_alloc_state_t *)ud;
    if (st->count >= st->fail_after) {
        return NULL;
    }
    st->count++;
    return realloc(ptr, sz);
}

static void fail_free(void *ud, void *ptr) {
    (void)ud;
    free(ptr);
}

static void sample_gl_paint(int32_t w, int32_t h, void *ud) {
    int *hits = (int *)ud;
    *hits += (w + h);
}

static void test_opengl_region(void) {
    ofui_ctx_t *ctx = NULL;
    ofui_diag_t diag;
    OFUI_ASSERT_EQ_INT(ofui_ctx_create(NULL, NULL, &ctx, &diag), OFUI_OK);

    ofui_gl_region_t *gl = NULL;
    ofui_gl_attrs_t attrs = ofui_gl_attrs_default();
    OFUI_ASSERT_EQ_INT(ofui_gl_region_create(NULL, &attrs, &gl, &diag), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_gl_region_create(ctx, &attrs, NULL, &diag), OFUI_ERR_INVALID_ARG);
    attrs.width = 0;
    OFUI_ASSERT_EQ_INT(ofui_gl_region_create(ctx, &attrs, &gl, &diag), OFUI_ERR_INVALID_ARG);
    attrs.width = 320;
    attrs.height = 0;
    OFUI_ASSERT_EQ_INT(ofui_gl_region_create(ctx, &attrs, &gl, &diag), OFUI_ERR_INVALID_ARG);

    /* OOM path */
    fail_alloc_state_t fst = {1, 0};
    ofui_alloc_t fa = {fail_malloc, fail_realloc, fail_free, &fst};
    ofui_ctx_t *oom_ctx = NULL;
    OFUI_ASSERT_EQ_INT(ofui_ctx_create(&fa, NULL, &oom_ctx, &diag), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_gl_region_create(oom_ctx, NULL, &gl, &diag), OFUI_ERR_OUT_OF_MEMORY);
    ofui_ctx_destroy(oom_ctx);

    /* Normal lifecycle */
    OFUI_ASSERT_EQ_INT(ofui_gl_region_create(ctx, NULL, &gl, &diag), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_gl_make_current(NULL), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_gl_swap_buffers(NULL), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_gl_swap_buffers(gl), OFUI_ERR_STATE);
    OFUI_ASSERT_EQ_INT(ofui_gl_make_current(gl), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_gl_swap_buffers(gl), OFUI_OK);
    OFUI_ASSERT_EQ_INT(gl->swap_count, 1);

    OFUI_ASSERT_EQ_INT(ofui_gl_resize(NULL, 100, 100), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_gl_resize(gl, 0, 100), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_gl_resize(gl, 100, 0), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_gl_resize(gl, 640, 480), OFUI_OK);
    OFUI_ASSERT_EQ_INT(gl->attrs.width, 640);

    OFUI_ASSERT_EQ_INT(ofui_gl_render(NULL), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_gl_render(gl), OFUI_OK);
    int hits = 0;
    ofui_gl_set_paint_cb(NULL, sample_gl_paint, &hits);
    ofui_gl_set_paint_cb(gl, sample_gl_paint, &hits);
    OFUI_ASSERT_EQ_INT(ofui_gl_render(gl), OFUI_OK);
    OFUI_ASSERT_EQ_INT(hits, 640 + 480);
    OFUI_ASSERT_EQ_INT(gl->frame_count, 2);

    ofui_gl_region_destroy(NULL);
    ofui_gl_region_destroy(gl);

    /* Default accessor */
    ofui_gl_default_reset();
    ofui_gl_region_t *dgl = ofui_gl_default_get();
    OFUI_ASSERT(dgl != NULL);
    OFUI_ASSERT(ofui_gl_default_get() == dgl);
    ofui_gl_default_reset();

    ofui_ctx_destroy(ctx);
}

static void test_printer(void) {
    ofui_ctx_t *ctx = NULL;
    ofui_canvas_t *cv = NULL;
    ofui_diag_t diag;
    OFUI_ASSERT_EQ_INT(ofui_ctx_create(NULL, NULL, &ctx, &diag), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_canvas_create(ctx, 100, 80, &cv, &diag), OFUI_OK);

    ofui_printer_t *pr = NULL;
    ofui_page_setup_t setup = ofui_page_setup_default();
    OFUI_ASSERT_EQ_INT(ofui_printer_open(NULL, "Job", &setup, &pr, &diag), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_printer_open(ctx, "Job", &setup, NULL, &diag), OFUI_ERR_INVALID_ARG);

    /* OOM */
    fail_alloc_state_t fst = {1, 0};
    ofui_alloc_t fa = {fail_malloc, fail_realloc, fail_free, &fst};
    ofui_ctx_t *oom_ctx = NULL;
    OFUI_ASSERT_EQ_INT(ofui_ctx_create(&fa, NULL, &oom_ctx, &diag), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_printer_open(oom_ctx, NULL, NULL, &pr, &diag), OFUI_ERR_OUT_OF_MEMORY);
    ofui_ctx_destroy(oom_ctx);

    OFUI_ASSERT_EQ_INT(ofui_printer_open(ctx, "Report", &setup, &pr, &diag), OFUI_OK);
    OFUI_ASSERT_EQ_STR(pr->job_name, "Report");
    OFUI_ASSERT_EQ_INT(pr->page_count, 1);

    OFUI_ASSERT_EQ_INT(ofui_printer_new_page(NULL), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_printer_new_page(pr), OFUI_OK);
    OFUI_ASSERT_EQ_INT(pr->page_count, 2);

    OFUI_ASSERT_EQ_INT(ofui_printer_print_canvas(NULL, cv), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_printer_print_canvas(pr, NULL), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_printer_print_canvas(pr, cv), OFUI_OK);

    OFUI_ASSERT_EQ_INT(ofui_printer_print_window(NULL, 1), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_printer_print_window(pr, 1), OFUI_OK);
    OFUI_ASSERT_EQ_INT(pr->drawn_ops, 2);

    OFUI_ASSERT_EQ_INT(ofui_printer_close(NULL), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_printer_close(pr), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_printer_close(pr), OFUI_ERR_STATE);
    OFUI_ASSERT_EQ_INT(ofui_printer_new_page(pr), OFUI_ERR_STATE);
    OFUI_ASSERT_EQ_INT(ofui_printer_print_canvas(pr, cv), OFUI_ERR_STATE);
    OFUI_ASSERT_EQ_INT(ofui_printer_print_window(pr, 1), OFUI_ERR_STATE);

    ofui_printer_destroy(NULL);
    ofui_printer_destroy(pr);

    /* NULL job_name & NULL setup */
    OFUI_ASSERT_EQ_INT(ofui_printer_open(ctx, NULL, NULL, &pr, &diag), OFUI_OK);
    OFUI_ASSERT_EQ_STR(pr->job_name, "");
    ofui_printer_destroy(pr);

    /* Default printer accessor */
    ofui_printer_default_reset();
    ofui_printer_t *dpr = ofui_printer_default_get();
    OFUI_ASSERT(dpr != NULL);
    OFUI_ASSERT(ofui_printer_default_get() == dpr);
    ofui_printer_default_reset();

    ofui_canvas_destroy(cv);
    ofui_ctx_destroy(ctx);
}

static void test_metafile_and_exports(void) {
    ofui_ctx_t *ctx = NULL;
    ofui_canvas_t *cv = NULL;
    ofui_diag_t diag;
    OFUI_ASSERT_EQ_INT(ofui_ctx_create(NULL, NULL, &ctx, &diag), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_canvas_create(ctx, 200, 150, &cv, &diag), OFUI_OK);

    ofui_metafile_t *mf = NULL;
    OFUI_ASSERT_EQ_INT(ofui_metafile_open(NULL, 200, 150, &mf, &diag), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_metafile_open(ctx, 200, 150, NULL, &diag), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_metafile_open(ctx, 0, 150, &mf, &diag), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_metafile_open(ctx, 200, 0, &mf, &diag), OFUI_ERR_INVALID_ARG);

    /* OOM on struct alloc & on ops growth */
    fail_alloc_state_t fst = {1, 0};
    ofui_alloc_t fa = {fail_malloc, fail_realloc, fail_free, &fst};
    ofui_ctx_t *oom_ctx = NULL;
    OFUI_ASSERT_EQ_INT(ofui_ctx_create(&fa, NULL, &oom_ctx, &diag), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_metafile_open(oom_ctx, 100, 100, &mf, &diag), OFUI_ERR_OUT_OF_MEMORY);
    ofui_ctx_destroy(oom_ctx);

    fail_alloc_state_t fst2 = {2, 0};
    ofui_alloc_t fa2 = {fail_malloc, fail_realloc, fail_free, &fst2};
    OFUI_ASSERT_EQ_INT(ofui_ctx_create(&fa2, NULL, &oom_ctx, &diag), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_metafile_open(oom_ctx, 100, 100, &mf, &diag), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_metafile_add_line(mf, 0, 0, 10, 10, ofui_color_rgb(255u, 0u, 0u)),
                       OFUI_ERR_OUT_OF_MEMORY);
    ofui_metafile_destroy(mf);
    ofui_ctx_destroy(oom_ctx);

    /* Record all primitive types + grow capacity beyond initial 8 */
    OFUI_ASSERT_EQ_INT(ofui_metafile_open(ctx, 200, 150, &mf, &diag), OFUI_OK);
    ofui_color_t red = ofui_color_rgb(200u, 20u, 20u);
    ofui_color_t blue = ofui_color_rgb(20u, 20u, 200u);
    OFUI_ASSERT_EQ_INT(ofui_metafile_add_line(NULL, 0, 0, 10, 10, red), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_metafile_add_rect(NULL, 0, 0, 10, 10, red, false), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_metafile_add_ellipse(NULL, 10, 10, 5, 5, red), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_metafile_add_text(NULL, 10, 10, "hi", red), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_metafile_add_text(mf, 10, 10, NULL, red), OFUI_ERR_INVALID_ARG);

    for (int i = 0; i < 6; i++) {
        OFUI_ASSERT_EQ_INT(ofui_metafile_add_line(mf, i * 10, 10, i * 10 + 20, 40, red), OFUI_OK);
    }
    OFUI_ASSERT_EQ_INT(ofui_metafile_add_rect(mf, 10, 10, 40, 30, blue, false), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_metafile_add_rect(mf, 60, 10, 30, 20, blue, true), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_metafile_add_ellipse(mf, 100, 80, 20, 15, red), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_metafile_add_text(mf, 20, 120, "Vector", blue), OFUI_OK);
    OFUI_ASSERT_EQ_SIZE(mf->count, 10u);

    OFUI_ASSERT_EQ_INT(ofui_metafile_close(NULL), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_metafile_close(mf), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_metafile_add_line(mf, 0, 0, 1, 1, red), OFUI_ERR_STATE);
    OFUI_ASSERT_EQ_INT(ofui_metafile_add_rect(mf, 0, 0, 1, 1, red, false), OFUI_ERR_STATE);
    OFUI_ASSERT_EQ_INT(ofui_metafile_add_ellipse(mf, 0, 0, 1, 1, red), OFUI_ERR_STATE);
    OFUI_ASSERT_EQ_INT(ofui_metafile_add_text(mf, 0, 0, "x", red), OFUI_ERR_STATE);

    /* Play back onto canvas */
    OFUI_ASSERT_EQ_INT(ofui_metafile_play(NULL, cv), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_metafile_play(mf, NULL), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_metafile_play(mf, cv), OFUI_OK);
    OFUI_ASSERT(cv->cmd_count >= 10u);

    /* SVG & PDF exports */
    char svg_buf[256], pdf_buf[256];
    const char *svg_path = ofui_test_tmp_path(svg_buf, sizeof(svg_buf), "ofui_phase12_test.svg");
    const char *pdf_path = ofui_test_tmp_path(pdf_buf, sizeof(pdf_buf), "ofui_phase12_test.pdf");
    OFUI_ASSERT_EQ_INT(ofui_metafile_export_svg(NULL, svg_path), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_metafile_export_svg(mf, NULL), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_metafile_export_svg(mf, "/nonexistent_dir_ofui/a.svg"), OFUI_ERR_BACKEND);
    OFUI_ASSERT_EQ_INT(ofui_metafile_export_svg(mf, svg_path), OFUI_OK);

    OFUI_ASSERT_EQ_INT(ofui_metafile_export_pdf(NULL, pdf_path), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_metafile_export_pdf(mf, NULL), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_metafile_export_pdf(mf, "/nonexistent_dir_ofui/a.pdf"), OFUI_ERR_BACKEND);
    OFUI_ASSERT_EQ_INT(ofui_metafile_export_pdf(mf, pdf_path), OFUI_OK);

    /* Verify headers of generated SVG & PDF files */
    FILE *f = fopen(svg_path, "rb");
    OFUI_ASSERT(f != NULL);
    char hdr[16] = {0};
    OFUI_ASSERT(fread(hdr, 1u, 4u, f) == 4u);
    fclose(f);
    OFUI_ASSERT(strncmp(hdr, "<svg", 4u) == 0);
    (void)remove(svg_path);

    f = fopen(pdf_path, "rb");
    OFUI_ASSERT(f != NULL);
    memset(hdr, 0, sizeof(hdr));
    OFUI_ASSERT(fread(hdr, 1u, 5u, f) == 5u);
    fclose(f);
    OFUI_ASSERT(strncmp(hdr, "%PDF-", 5u) == 0);
    (void)remove(pdf_path);

#ifdef __APPLE__
    OFUI_ASSERT(!ofui_cocoa_gl_probe(0, 100));
    OFUI_ASSERT(ofui_cocoa_gl_probe(64, 64));
    OFUI_ASSERT(!ofui_cocoa_pdf_probe(NULL));
    OFUI_ASSERT(ofui_cocoa_pdf_probe(mf));
#endif

    ofui_metafile_destroy(NULL);
    ofui_metafile_destroy(mf);

    /* Default metafile accessor */
    ofui_metafile_default_reset();
    ofui_metafile_t *dmf = ofui_metafile_default_get();
    OFUI_ASSERT(dmf != NULL);
    OFUI_ASSERT(ofui_metafile_default_get() == dmf);
    ofui_metafile_default_reset();

    ofui_canvas_destroy(cv);
    ofui_ctx_destroy(ctx);
}

int main(void) {
    OFUI_RUN_TEST(test_opengl_region);
    OFUI_RUN_TEST(test_printer);
    OFUI_RUN_TEST(test_metafile_and_exports);
    OFUI_TEST_SUMMARY();
}
