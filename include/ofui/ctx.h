#ifndef OFUI_CTX_H
#define OFUI_CTX_H

#include <stdbool.h>
#include <stdint.h>

#include "ofui/alloc.h"
#include "ofui/pal.h"
#include "ofui/status.h"

typedef struct ofui_ctx ofui_ctx_t;

ofui_status_t ofui_ctx_create(const ofui_alloc_t *alloc,
                              const ofui_pal_t *pal,
                              ofui_ctx_t **out_ctx,
                              ofui_diag_t *diag);
void ofui_ctx_destroy(ofui_ctx_t *ctx);

const ofui_diag_t *ofui_ctx_last_diag(const ofui_ctx_t *ctx);
void ofui_ctx_set_diag(ofui_ctx_t *ctx,
                       ofui_status_t status,
                       size_t offset,
                       uint32_t line,
                       uint32_t col,
                       const char *message);
const char *ofui_ctx_pal_name(const ofui_ctx_t *ctx);
const ofui_alloc_t *ofui_ctx_alloc(const ofui_ctx_t *ctx);
const ofui_pal_t *ofui_ctx_pal(const ofui_ctx_t *ctx);

/* Default runtime context bridge for ClearWin+ Fortran API */
ofui_ctx_t *ofui_ctx_default_get(void);
void ofui_ctx_default_set(ofui_ctx_t *ctx, bool owned);
void ofui_ctx_default_reset(void);

int32_t ofui_version_number(void);
int32_t ofui_headless_ready_c(void);

#endif /* OFUI_CTX_H */
