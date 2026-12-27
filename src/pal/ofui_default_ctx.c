#include "ofui/ctx.h"

#include <stdlib.h>
#include <string.h>

#ifdef __APPLE__
#include "ofui/pal_cocoa.h"
static ofui_cocoa_state_t g_default_cocoa_state;
#endif

static ofui_ctx_t *g_default_ctx = NULL;
static bool g_default_owned = false;

ofui_ctx_t *ofui_ctx_default_get(void) {
    if (g_default_ctx == NULL) {
        ofui_ctx_t *created = NULL;
        ofui_diag_t diag;
        ofui_status_t st = OFUI_ERR_BACKEND;
#ifdef __APPLE__
        const char *env = getenv("OFUI_BACKEND");
        if (env != NULL && strcmp(env, "headless") == 0) {
            st = ofui_ctx_create(NULL, NULL, &created, &diag);
        } else {
            memset(&g_default_cocoa_state, 0, sizeof(g_default_cocoa_state));
            g_default_cocoa_state.offscreen_mode =
                (env != NULL && strcmp(env, "cocoa_offscreen") == 0);
            ofui_pal_t cpal = ofui_pal_cocoa_make(&g_default_cocoa_state);
            st = ofui_ctx_create(NULL, &cpal, &created, &diag);
        }
#else
        st = ofui_ctx_create(NULL, NULL, &created, &diag);
#endif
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
