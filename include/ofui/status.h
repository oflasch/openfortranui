#ifndef OFUI_STATUS_H
#define OFUI_STATUS_H

#include <stddef.h>
#include <stdint.h>

typedef enum ofui_status {
    OFUI_OK = 0,
    OFUI_ERR_INVALID_ARG = 1,
    OFUI_ERR_OUT_OF_MEMORY = 2,
    OFUI_ERR_PARSE = 3,
    OFUI_ERR_BIND = 4,
    OFUI_ERR_LAYOUT = 5,
    OFUI_ERR_BACKEND = 6,
    OFUI_ERR_NOT_FOUND = 7,
    OFUI_ERR_NOT_SUPPORTED = 8,
    OFUI_ERR_STATE = 9
} ofui_status_t;

#define OFUI_DIAG_MSG_MAX 256u

typedef struct ofui_diag {
    ofui_status_t status;
    size_t offset;
    uint32_t line;
    uint32_t col;
    char message[OFUI_DIAG_MSG_MAX];
} ofui_diag_t;

const char *ofui_status_name(ofui_status_t status);
void ofui_diag_clear(ofui_diag_t *diag);
void ofui_diag_set(ofui_diag_t *diag,
                   ofui_status_t status,
                   size_t offset,
                   uint32_t line,
                   uint32_t col,
                   const char *message);

#endif /* OFUI_STATUS_H */
