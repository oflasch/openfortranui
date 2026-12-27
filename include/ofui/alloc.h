#ifndef OFUI_ALLOC_H
#define OFUI_ALLOC_H

#include <stddef.h>

typedef void *(*ofui_alloc_fn)(void *user_data, size_t size);
typedef void *(*ofui_realloc_fn)(void *user_data, void *ptr, size_t new_size);
typedef void (*ofui_free_fn)(void *user_data, void *ptr);

typedef struct ofui_alloc {
    ofui_alloc_fn alloc_fn;
    ofui_realloc_fn realloc_fn;
    ofui_free_fn free_fn;
    void *user_data;
} ofui_alloc_t;

ofui_alloc_t ofui_alloc_default(void);
void *ofui_mem_alloc(const ofui_alloc_t *alloc, size_t size);
void *ofui_mem_realloc(const ofui_alloc_t *alloc, void *ptr, size_t new_size);
void ofui_mem_free(const ofui_alloc_t *alloc, void *ptr);

#endif /* OFUI_ALLOC_H */
