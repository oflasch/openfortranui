#include "ofui/ctx.h"

static ofui_ctx_t *g_default_ctx = NULL;
static bool g_default_owned = false;

ofui_ctx_t *ofui_ctx_default_get(void) {
    if (g_default_ctx == NULL) {
        ofui_ctx_t *created = NULL;
        ofui_diag_t diag;
        ofui_status_t st = ofui_ctx_create(NULL, NULL, &created, &diag);
        if (st == OFUI_OK) {
            g_default_ctx = created;
            g_default_owned = true;
        }
    }
    return g_default_ctx;
}

void ofui_ctx_default_set(ofui_ctx_t *ctx, bool owned) {
    if (g_default_ctx != NULL && g_default_owned) {
        ofui_ctx_destroy(g_default_ctx);
    }
    g_default_ctx = ctx;
    g_default_owned = owned;
}

void ofui_ctx_default_reset(void) {
    ofui_ctx_default_set(NULL, false);
}

int32_t ofui_headless_ready_c(void) {
    ofui_ctx_t *ctx = ofui_ctx_default_get();
    return ctx != NULL ? 1 : 0;
}
