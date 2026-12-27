#include "ofui/ctx.h"

#include <string.h>

struct ofui_ctx {
    ofui_alloc_t alloc;
    ofui_pal_t pal;
    ofui_headless_state_t owned_headless;
    ofui_diag_t last_diag;
};

static bool pal_is_valid(const ofui_pal_t *pal) {
    return pal->name != NULL && pal->init != NULL && pal->shutdown != NULL;
}

ofui_status_t ofui_ctx_create(const ofui_alloc_t *alloc,
                              const ofui_pal_t *pal,
                              ofui_ctx_t **out_ctx,
                              ofui_diag_t *diag) {
    ofui_diag_clear(diag);
    if (out_ctx == NULL) {
        ofui_diag_set(diag, OFUI_ERR_INVALID_ARG, 0u, 0u, 0u, "out_ctx must not be NULL");
        return OFUI_ERR_INVALID_ARG;
    }
    *out_ctx = NULL;

    if (pal != NULL && !pal_is_valid(pal)) {
        ofui_diag_set(diag, OFUI_ERR_INVALID_ARG, 0u, 0u, 0u, "PAL table has NULL hooks");
        return OFUI_ERR_INVALID_ARG;
    }

    ofui_alloc_t eff_alloc = alloc != NULL ? *alloc : ofui_alloc_default();
    ofui_ctx_t *ctx = (ofui_ctx_t *)ofui_mem_alloc(&eff_alloc, sizeof(ofui_ctx_t));
    if (ctx == NULL) {
        ofui_diag_set(diag, OFUI_ERR_OUT_OF_MEMORY, 0u, 0u, 0u, "failed to allocate context");
        return OFUI_ERR_OUT_OF_MEMORY;
    }

    memset(ctx, 0, sizeof(ofui_ctx_t));
    ctx->alloc = eff_alloc;
    ofui_diag_clear(&ctx->last_diag);

    if (pal != NULL) {
        ctx->pal = *pal;
    } else {
        ctx->pal = ofui_pal_headless_make(&ctx->owned_headless);
    }

    ofui_status_t st = ctx->pal.init(ctx->pal.backend_data, diag);
    if (st != OFUI_OK) {
        ofui_mem_free(&eff_alloc, ctx);
        return st;
    }

    *out_ctx = ctx;
    return OFUI_OK;
}

void ofui_ctx_destroy(ofui_ctx_t *ctx) {
    if (ctx == NULL) {
        return;
    }
    ofui_alloc_t alloc = ctx->alloc;
    ctx->pal.shutdown(ctx->pal.backend_data);
    ofui_mem_free(&alloc, ctx);
}

const ofui_diag_t *ofui_ctx_last_diag(const ofui_ctx_t *ctx) {
    if (ctx == NULL) {
        return NULL;
    }
    return &ctx->last_diag;
}

void ofui_ctx_set_diag(ofui_ctx_t *ctx,
                       ofui_status_t status,
                       size_t offset,
                       uint32_t line,
                       uint32_t col,
                       const char *message) {
    if (ctx == NULL) {
        return;
    }
    ofui_diag_set(&ctx->last_diag, status, offset, line, col, message);
}

const char *ofui_ctx_pal_name(const ofui_ctx_t *ctx) {
    if (ctx == NULL) {
        return NULL;
    }
    return ctx->pal.name;
}

const ofui_alloc_t *ofui_ctx_alloc(const ofui_ctx_t *ctx) {
    if (ctx == NULL) {
        return NULL;
    }
    return &ctx->alloc;
}

const ofui_pal_t *ofui_ctx_pal(const ofui_ctx_t *ctx) {
    if (ctx == NULL) {
        return NULL;
    }
    return &ctx->pal;
}

int32_t ofui_version_number(void) {
    return 100;
}
