#include "ofui_test.h"

#include "ofui/alloc.h"
#include "ofui/ctx.h"
#include "ofui/graphics.h"
#ifdef __APPLE__
#include "ofui/pal_cocoa.h"
#endif

typedef struct oom_st {
    int calls;
    int fail_on;
} oom_st_t;

static void *o_alloc(void *ud, size_t sz) {
    oom_st_t *s = (oom_st_t *)ud;
    s->calls++;
    return s->calls == s->fail_on ? NULL : malloc(sz);
}

static void *o_realloc(void *ud, void *p, size_t sz) {
    (void)ud;
    return realloc(p, sz);
}

static void o_free(void *ud, void *p) {
    (void)ud;
    free(p);
}

static void test_2d_primitives_and_transforms(void) {
    ofui_diag_t diag;
    ofui_ctx_t *ctx = NULL;
    OFUI_ASSERT_EQ_INT(ofui_ctx_create(NULL, NULL, &ctx, &diag), OFUI_OK);

    ofui_canvas_t *c = NULL;
    OFUI_ASSERT_EQ_INT(ofui_canvas_create(NULL, 64, 64, &c, &diag), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_canvas_create(ctx, 64, 64, NULL, &diag), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_canvas_create(ctx, 0, 64, &c, &diag), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_canvas_create(ctx, 64, 0, &c, &diag), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_canvas_create(ctx, 65, 64, &c, &diag), OFUI_OK); /* odd width tests BMP padding */

    /* World transform */
    OFUI_ASSERT_EQ_INT(ofui_canvas_set_world(NULL, 0, 0, 1, 1), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_canvas_set_world(c, 1, 0, 1, 1), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_canvas_set_world(c, 0, 2, 1, 2), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_canvas_set_world(c, -1.0, -1.0, 1.0, 1.0), OFUI_OK);
    int32_t dx = 0, dy = 0;
    ofui_canvas_world_to_dev(c, 0.0, 0.0, &dx, &dy);
    OFUI_ASSERT_EQ_INT(dx, 32);
    OFUI_ASSERT_EQ_INT(dy, 32);
    ofui_canvas_world_to_dev(NULL, 0.0, 0.0, &dx, &dy);
    ofui_canvas_world_to_dev(c, 0.0, 0.0, NULL, &dy);
    ofui_canvas_world_to_dev(c, 0.0, 0.0, &dx, NULL);

    /* Pixels, clipping, XOR mode */
    OFUI_ASSERT_EQ_INT(ofui_canvas_set_pixel(c, 5, 5, ofui_color_rgb(10, 20, 30)), OFUI_OK);
    ofui_color_t px;
    OFUI_ASSERT_EQ_INT(ofui_canvas_get_pixel(c, 5, 5, &px), OFUI_OK);
    OFUI_ASSERT_EQ_INT(px.r, 10);
    OFUI_ASSERT_EQ_INT(px.g, 20);
    OFUI_ASSERT_EQ_INT(px.b, 30);

    ofui_canvas_set_xor(c, true);
    OFUI_ASSERT_EQ_INT(ofui_canvas_set_pixel(c, 5, 5, ofui_color_rgb(10, 20, 30)), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_canvas_get_pixel(c, 5, 5, &px), OFUI_OK);
    OFUI_ASSERT_EQ_INT(px.r, 0);
    ofui_canvas_set_xor(c, false);

    /* Clip outside & canvas outside */
    ofui_canvas_set_clip(c, (ofui_rect_t){2, 2, 60, 60});
    OFUI_ASSERT_EQ_INT(ofui_canvas_set_pixel(c, 0, 5, ofui_color_rgb(255, 0, 0)), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_canvas_set_pixel(c, 63, 5, ofui_color_rgb(255, 0, 0)), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_canvas_set_pixel(c, 5, 0, ofui_color_rgb(255, 0, 0)), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_canvas_set_pixel(c, 5, 63, ofui_color_rgb(255, 0, 0)), OFUI_OK);
    ofui_canvas_set_clip(c, (ofui_rect_t){-10, -10, 100, 100});
    OFUI_ASSERT_EQ_INT(ofui_canvas_set_pixel(c, -1, 5, ofui_color_rgb(255, 0, 0)), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_canvas_set_pixel(c, 70, 5, ofui_color_rgb(255, 0, 0)), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_canvas_set_pixel(c, 5, -1, ofui_color_rgb(255, 0, 0)), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_canvas_set_pixel(c, 5, 70, ofui_color_rgb(255, 0, 0)), OFUI_OK);
    ofui_canvas_set_clip(c, (ofui_rect_t){0, 0, 65, 64});

    /* Lines (solid & dashed, all directions, width 0->1 and width 3) */
    ofui_canvas_set_pen(c, ofui_color_rgb(255, 0, 0), 0, true);
    OFUI_ASSERT_EQ_INT(ofui_canvas_draw_line(c, 2, 2, 30, 10), OFUI_OK);
    ofui_canvas_set_pen(c, ofui_color_rgb(0, 128, 0), 3, false);
    OFUI_ASSERT_EQ_INT(ofui_canvas_draw_line(c, 30, 30, 10, 5), OFUI_OK);

    /* Polyline, Rect, Fill Rect (solid & hatched), Ellipse, Fill Ellipse, Arc, Polygon, Bezier, Text */
    int32_t pxs[4] = {10, 40, 50, 20};
    int32_t pys[4] = {10, 15, 45, 50};
    OFUI_ASSERT_EQ_INT(ofui_canvas_draw_polyline(c, pxs, pys, 4u), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_canvas_draw_rect(c, 4, 4, 20, 16), OFUI_OK);
    ofui_canvas_set_brush(c, ofui_color_rgb(0, 0, 255), true);
    OFUI_ASSERT_EQ_INT(ofui_canvas_fill_rect(c, 6, 6, 12, 12), OFUI_OK);
    ofui_canvas_set_brush(c, ofui_color_rgb(0, 255, 0), false);
    OFUI_ASSERT_EQ_INT(ofui_canvas_fill_ellipse(c, 32, 32, 10, 8), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_canvas_draw_ellipse(c, 32, 32, 12, 10), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_canvas_draw_arc(c, 32, 32, 14, 14, 0.0, 90.0), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_canvas_draw_polygon(c, pxs, pys, 4u), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_canvas_fill_polygon(c, pxs, pys, 4u), OFUI_OK);
    /* Concave/bowtie polygon with ys[1] < ys[0] to hit min_y update and node swap */
    int32_t bpx[4] = {50, 10, 50, 10};
    int32_t bpy[4] = {20, 10, 50, 15};
    OFUI_ASSERT_EQ_INT(ofui_canvas_fill_polygon(c, bpx, bpy, 4u), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_canvas_draw_bezier(c, 2, 60, 20, 10, 40, 10, 60, 60), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_canvas_draw_text(c, 4, 4, "A B"), OFUI_OK);

    /* NULL / invalid arg checks */
    ofui_canvas_set_pen(NULL, ofui_color_rgb(0, 0, 0), 1, false);
    ofui_canvas_set_brush(NULL, ofui_color_rgb(0, 0, 0), false);
    ofui_canvas_set_xor(NULL, false);
    ofui_canvas_set_clip(NULL, (ofui_rect_t){0, 0, 1, 1});
    OFUI_ASSERT_EQ_INT(ofui_canvas_clear(NULL, ofui_color_rgb(0, 0, 0)), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_canvas_set_pixel(NULL, 0, 0, ofui_color_rgb(0, 0, 0)),
                       OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_canvas_get_pixel(NULL, 0, 0, &px), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_canvas_get_pixel(c, 0, 0, NULL), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_canvas_get_pixel(c, -1, 0, &px), OFUI_ERR_NOT_FOUND);
    OFUI_ASSERT_EQ_INT(ofui_canvas_get_pixel(c, 99, 0, &px), OFUI_ERR_NOT_FOUND);
    OFUI_ASSERT_EQ_INT(ofui_canvas_get_pixel(c, 0, -1, &px), OFUI_ERR_NOT_FOUND);
    OFUI_ASSERT_EQ_INT(ofui_canvas_get_pixel(c, 0, 99, &px), OFUI_ERR_NOT_FOUND);
    OFUI_ASSERT_EQ_INT(ofui_canvas_draw_line(NULL, 0, 0, 1, 1), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_canvas_draw_polyline(NULL, pxs, pys, 2u), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_canvas_draw_polyline(c, NULL, pys, 2u), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_canvas_draw_polyline(c, pxs, NULL, 2u), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_canvas_draw_polyline(c, pxs, pys, 1u), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_canvas_draw_rect(NULL, 0, 0, 5, 5), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_canvas_draw_rect(c, 0, 0, 0, 5), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_canvas_draw_rect(c, 0, 0, 5, 0), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_canvas_fill_rect(NULL, 0, 0, 5, 5), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_canvas_fill_rect(c, 0, 0, 0, 5), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_canvas_fill_rect(c, 0, 0, 5, 0), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_canvas_fill_ellipse(NULL, 5, 5, 2, 2), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_canvas_fill_ellipse(c, 5, 5, 0, 2), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_canvas_fill_ellipse(c, 5, 5, 2, 0), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_canvas_draw_arc(NULL, 5, 5, 2, 2, 0, 90), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_canvas_draw_arc(c, 5, 5, 0, 2, 0, 90), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_canvas_draw_arc(c, 5, 5, 2, 0, 0, 90), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_canvas_draw_polygon(NULL, pxs, pys, 3u), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_canvas_draw_polygon(c, NULL, pys, 3u), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_canvas_draw_polygon(c, pxs, NULL, 3u), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_canvas_draw_polygon(c, pxs, pys, 2u), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_canvas_draw_polygon(c, pxs, pys, 65u), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_canvas_fill_polygon(NULL, pxs, pys, 3u), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_canvas_fill_polygon(c, NULL, pys, 3u), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_canvas_fill_polygon(c, pxs, NULL, 3u), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_canvas_fill_polygon(c, pxs, pys, 2u), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_canvas_fill_polygon(c, pxs, pys, 65u), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_canvas_draw_bezier(NULL, 0, 0, 1, 1, 2, 2, 3, 3), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_canvas_draw_text(NULL, 0, 0, "a"), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_canvas_draw_text(c, 0, 0, NULL), OFUI_ERR_INVALID_ARG);

#ifdef __APPLE__
    OFUI_ASSERT(ofui_cocoa_cgbitmap_probe(c));
    OFUI_ASSERT(!ofui_cocoa_cgbitmap_probe(NULL));
#endif

    /* Bitmaps & BMP export/import round-trip (padded odd width 65 + unpadded width 4) */
    ofui_bitmap_t *bmp = NULL, *reloaded = NULL;
    OFUI_ASSERT_EQ_INT(ofui_bitmap_capture(c, &bmp, &diag), OFUI_OK);
    char tmp_bmp_buf[256], bad_bmp_buf[256], missing_bmp[256];
    const char *tmp_bmp = ofui_test_tmp_path(tmp_bmp_buf, sizeof(tmp_bmp_buf), "ofui_test_phase10.bmp");
    OFUI_ASSERT_EQ_INT(ofui_bitmap_export_bmp(bmp, tmp_bmp), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_bitmap_import_bmp(ctx, tmp_bmp, &reloaded, &diag), OFUI_OK);
    OFUI_ASSERT_EQ_INT(reloaded->width, 65);
    OFUI_ASSERT_EQ_INT(reloaded->height, 64);
    OFUI_ASSERT_EQ_INT(ofui_canvas_draw_bitmap(c, reloaded, 0, 0), OFUI_OK);
    ofui_bitmap_destroy(bmp);
    ofui_bitmap_destroy(reloaded);
    remove(tmp_bmp);

    /* Unpadded width (4) BMP */
    OFUI_ASSERT_EQ_INT(ofui_bitmap_create(ctx, 4, 4, &bmp, &diag), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_bitmap_export_bmp(bmp, tmp_bmp), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_bitmap_import_bmp(ctx, tmp_bmp, &reloaded, &diag), OFUI_OK);
    ofui_bitmap_destroy(bmp);
    ofui_bitmap_destroy(reloaded);
    remove(tmp_bmp);

    /* Bad BMP files & invalid bitmap args */
    const char *bad_bmp = ofui_test_tmp_path(bad_bmp_buf, sizeof(bad_bmp_buf), "ofui_test_bad.bmp");
    FILE *bf = fopen(bad_bmp, "wb");
    fwrite("NOTABMP", 1u, 7u, bf);
    fclose(bf);
    OFUI_ASSERT_EQ_INT(ofui_bitmap_import_bmp(ctx, bad_bmp, &reloaded, &diag), OFUI_ERR_PARSE);
    uint8_t bad_hdr[54];
    memset(bad_hdr, 0, sizeof(bad_hdr));
    bad_hdr[0] = 'X';
    bf = fopen(bad_bmp, "wb");
    fwrite(bad_hdr, 1u, sizeof(bad_hdr), bf);
    fclose(bf);
    OFUI_ASSERT_EQ_INT(ofui_bitmap_import_bmp(ctx, bad_bmp, &reloaded, &diag), OFUI_ERR_PARSE);
    bad_hdr[0] = 'B';
    bad_hdr[1] = 'X';
    bf = fopen(bad_bmp, "wb");
    fwrite(bad_hdr, 1u, sizeof(bad_hdr), bf);
    fclose(bf);
    OFUI_ASSERT_EQ_INT(ofui_bitmap_import_bmp(ctx, bad_bmp, &reloaded, &diag), OFUI_ERR_PARSE);
    bad_hdr[1] = 'M'; /* bpp = 0 != 24 */
    bf = fopen(bad_bmp, "wb");
    fwrite(bad_hdr, 1u, sizeof(bad_hdr), bf);
    fclose(bf);
    OFUI_ASSERT_EQ_INT(ofui_bitmap_import_bmp(ctx, bad_bmp, &reloaded, &diag), OFUI_ERR_PARSE);
    /* bpp = 24 but width = 0 -> bitmap_create fails */
    bad_hdr[28] = 24u;
    bf = fopen(bad_bmp, "wb");
    fwrite(bad_hdr, 1u, sizeof(bad_hdr), bf);
    fclose(bf);
    OFUI_ASSERT_EQ_INT(ofui_bitmap_import_bmp(ctx, bad_bmp, &reloaded, &diag), OFUI_ERR_INVALID_ARG);
    remove(bad_bmp);

    OFUI_ASSERT_EQ_INT(
        ofui_bitmap_import_bmp(
            ctx, ofui_test_tmp_path(missing_bmp, sizeof(missing_bmp), "ofui_does_not_exist.bmp"),
            &reloaded, &diag),
        OFUI_ERR_NOT_FOUND);
    OFUI_ASSERT_EQ_INT(ofui_bitmap_import_bmp(NULL, "a", &reloaded, &diag), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_bitmap_import_bmp(ctx, NULL, &reloaded, &diag), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_bitmap_import_bmp(ctx, "a", NULL, &diag), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_bitmap_export_bmp(NULL, "a"), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_bitmap_create(NULL, 4, 4, &bmp, &diag), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_bitmap_create(ctx, 4, 4, NULL, &diag), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_bitmap_create(ctx, 0, 4, &bmp, &diag), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_bitmap_create(ctx, 4, 0, &bmp, &diag), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_bitmap_create(ctx, 4, 4, &bmp, &diag), OFUI_OK);
    OFUI_ASSERT_EQ_INT(ofui_bitmap_export_bmp(bmp, NULL), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_bitmap_export_bmp(bmp, "no_such_dir_ofui_p10/x.bmp"), OFUI_ERR_BACKEND);
    ofui_bitmap_destroy(bmp);
    ofui_bitmap_destroy(NULL);
    OFUI_ASSERT_EQ_INT(ofui_bitmap_capture(NULL, &bmp, &diag), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_bitmap_capture(c, NULL, &diag), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_canvas_draw_bitmap(NULL, NULL, 0, 0), OFUI_ERR_INVALID_ARG);
    OFUI_ASSERT_EQ_INT(ofui_canvas_draw_bitmap(c, NULL, 0, 0), OFUI_ERR_INVALID_ARG);

    /* Default canvas singleton */
    ofui_canvas_default_reset();
    OFUI_ASSERT(ofui_canvas_default_get() != NULL);
    OFUI_ASSERT(ofui_canvas_default_get() != NULL);
    ofui_canvas_default_reset();

    ofui_canvas_destroy(c);
    ofui_canvas_destroy(NULL);
    ofui_ctx_destroy(ctx);

    /* OOM on canvas_create (struct and pixel buf) & bitmap_create / capture */
    for (int k = 2; k <= 3; k++) {
        oom_st_t o = {0, k};
        ofui_alloc_t a = {o_alloc, o_realloc, o_free, &o};
        OFUI_ASSERT_EQ_INT(ofui_ctx_create(&a, NULL, &ctx, &diag), OFUI_OK);
        OFUI_ASSERT_EQ_INT(ofui_canvas_create(ctx, 8, 8, &c, &diag), OFUI_ERR_OUT_OF_MEMORY);
        ofui_ctx_destroy(ctx);
    }
    for (int k = 2; k <= 3; k++) {
        oom_st_t o = {0, k};
        ofui_alloc_t a = {o_alloc, o_realloc, o_free, &o};
        OFUI_ASSERT_EQ_INT(ofui_ctx_create(&a, NULL, &ctx, &diag), OFUI_OK);
        OFUI_ASSERT_EQ_INT(ofui_bitmap_create(ctx, 8, 8, &bmp, &diag), OFUI_ERR_OUT_OF_MEMORY);
        ofui_ctx_destroy(ctx);
    }
    {
        oom_st_t o = {0, 4};
        ofui_alloc_t a = {o_alloc, o_realloc, o_free, &o};
        OFUI_ASSERT_EQ_INT(ofui_ctx_create(&a, NULL, &ctx, &diag), OFUI_OK);
        OFUI_ASSERT_EQ_INT(ofui_canvas_create(ctx, 4, 4, &c, &diag), OFUI_OK);
        OFUI_ASSERT_EQ_INT(ofui_bitmap_capture(c, &bmp, &diag), OFUI_ERR_OUT_OF_MEMORY);
        ofui_canvas_destroy(c);
        ofui_ctx_destroy(ctx);
    }
}

int main(void) {
    OFUI_RUN_TEST(test_2d_primitives_and_transforms);
    OFUI_TEST_SUMMARY();
}
