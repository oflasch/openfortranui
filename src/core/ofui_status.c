#include "ofui/status.h"

#include <string.h>

const char *ofui_status_name(ofui_status_t status) {
    switch (status) {
        case OFUI_OK:                return "OK";
        case OFUI_ERR_INVALID_ARG:   return "INVALID_ARG";
        case OFUI_ERR_OUT_OF_MEMORY: return "OUT_OF_MEMORY";
        case OFUI_ERR_PARSE:         return "PARSE";
        case OFUI_ERR_BIND:          return "BIND";
        case OFUI_ERR_LAYOUT:        return "LAYOUT";
        case OFUI_ERR_BACKEND:       return "BACKEND";
        case OFUI_ERR_NOT_FOUND:     return "NOT_FOUND";
        case OFUI_ERR_NOT_SUPPORTED: return "NOT_SUPPORTED";
        case OFUI_ERR_STATE:         return "STATE";
        default:                     return "UNKNOWN";
    }
}

void ofui_diag_clear(ofui_diag_t *diag) {
    if (diag == NULL) {
        return;
    }
    diag->status = OFUI_OK;
    diag->offset = 0u;
    diag->line = 0u;
    diag->col = 0u;
    diag->message[0] = '\0';
}

void ofui_diag_set(ofui_diag_t *diag,
                   ofui_status_t status,
                   size_t offset,
                   uint32_t line,
                   uint32_t col,
                   const char *message) {
    if (diag == NULL) {
        return;
    }
    diag->status = status;
    diag->offset = offset;
    diag->line = line;
    diag->col = col;
    if (message == NULL) {
        diag->message[0] = '\0';
        return;
    }
    size_t len = strlen(message);
    if (len >= OFUI_DIAG_MSG_MAX) {
        len = OFUI_DIAG_MSG_MAX - 1u;
    }
    memcpy(diag->message, message, len);
    diag->message[len] = '\0';
}
