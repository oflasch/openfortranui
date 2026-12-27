#include "ofui/alloc.h"

#include <stdlib.h>

static void *std_alloc(void *user_data, size_t size) {
    (void)user_data;
    return malloc(size);
}

static void *std_realloc(void *user_data, void *ptr, size_t new_size) {
    (void)user_data;
    return realloc(ptr, new_size);
}

static void std_free(void *user_data, void *ptr) {
    (void)user_data;
    free(ptr);
}

ofui_alloc_t ofui_alloc_default(void) {
    ofui_alloc_t a = {std_alloc, std_realloc, std_free, NULL};
    return a;
}

void *ofui_mem_alloc(const ofui_alloc_t *alloc, size_t size) {
    if (size == 0u) {
        return NULL;
    }
    ofui_alloc_t eff = alloc != NULL ? *alloc : ofui_alloc_default();
    return eff.alloc_fn(eff.user_data, size);
}

void *ofui_mem_realloc(const ofui_alloc_t *alloc, void *ptr, size_t new_size) {
    ofui_alloc_t eff = alloc != NULL ? *alloc : ofui_alloc_default();
    if (new_size == 0u) {
        eff.free_fn(eff.user_data, ptr);
        return NULL;
    }
    return eff.realloc_fn(eff.user_data, ptr, new_size);
}

void ofui_mem_free(const ofui_alloc_t *alloc, void *ptr) {
    if (ptr == NULL) {
        return;
    }
    ofui_alloc_t eff = alloc != NULL ? *alloc : ofui_alloc_default();
    eff.free_fn(eff.user_data, ptr);
}
