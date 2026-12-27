#import <Cocoa/Cocoa.h>

#include <string.h>

#include "ofui/pal_cocoa.h"

static int find_cocoa_slot(ofui_cocoa_state_t *st, uintptr_t handle) {
    for (int i = 0; i < (int)OFUI_PAL_MAX_WINDOWS; i++) {
        if ((uintptr_t)st->windows[i] == handle && handle != 0u) {
            return i;
        }
    }
    return -1;
}

static ofui_status_t cocoa_init(void *backend_data, ofui_diag_t *diag) {
    ofui_cocoa_state_t *st = (ofui_cocoa_state_t *)backend_data;
    if (st == NULL) {
        ofui_diag_set(diag, OFUI_ERR_INVALID_ARG, 0u, 0u, 0u, "cocoa state is NULL");
        return OFUI_ERR_INVALID_ARG;
    }
    if (st->fail_next_init) {
        st->fail_next_init = false;
        ofui_diag_set(diag, OFUI_ERR_BACKEND, 0u, 0u, 0u, "injected cocoa init failure");
        return OFUI_ERR_BACKEND;
    }
    @autoreleasepool {
        NSApplication *app = [NSApplication sharedApplication];
        NSApplicationActivationPolicy policy = st->offscreen_mode
            ? NSApplicationActivationPolicyProhibited
            : NSApplicationActivationPolicyAccessory;
        [app setActivationPolicy:policy];
    }
    st->initialized = true;
    return OFUI_OK;
}

static void cocoa_shutdown(void *backend_data) {
    ofui_cocoa_state_t *st = (ofui_cocoa_state_t *)backend_data;
    if (st == NULL) {
        return;
    }
    @autoreleasepool {
        for (int i = 0; i < (int)OFUI_PAL_MAX_WINDOWS; i++) {
            if (st->windows[i] != NULL) {
                NSWindow *win = (__bridge_transfer NSWindow *)st->windows[i];
                [win close];
                st->windows[i] = NULL;
            }
        }
    }
    st->window_count = 0u;
    st->initialized = false;
}

static ofui_status_t cocoa_win_create(void *backend_data,
                                      const ofui_win_desc_t *desc,
                                      uintptr_t *out_handle,
                                      ofui_diag_t *diag) {
    ofui_cocoa_state_t *st = (ofui_cocoa_state_t *)backend_data;
    if (st == NULL || desc == NULL || out_handle == NULL) {
        ofui_diag_set(diag, OFUI_ERR_INVALID_ARG, 0u, 0u, 0u, "cocoa_win_create invalid arg");
        return OFUI_ERR_INVALID_ARG;
    }
    if (st->fail_next_win_create) {
        st->fail_next_win_create = false;
        ofui_diag_set(diag, OFUI_ERR_BACKEND, 0u, 0u, 0u, "injected cocoa window create failure");
        return OFUI_ERR_BACKEND;
    }
    int slot = -1;
    for (int i = 0; i < (int)OFUI_PAL_MAX_WINDOWS; i++) {
        if (st->windows[i] == NULL) {
            slot = i;
            break;
        }
    }
    if (slot < 0) {
        ofui_diag_set(diag, OFUI_ERR_STATE, 0u, 0u, 0u, "cocoa window slots exhausted");
        return OFUI_ERR_STATE;
    }

    @autoreleasepool {
        NSWindowStyleMask mask = NSWindowStyleMaskTitled | NSWindowStyleMaskClosable;
        if (desc->minimizable) {
            mask |= NSWindowStyleMaskMiniaturizable;
        }
        if (desc->resizable) {
            mask |= NSWindowStyleMaskResizable;
        }
        CGFloat x = desc->has_pos ? (CGFloat)desc->x : 100.0;
        CGFloat y = desc->has_pos ? (CGFloat)desc->y : 100.0;
        CGFloat w = desc->w > 0 ? (CGFloat)desc->w : 320.0;
        CGFloat h = desc->h > 0 ? (CGFloat)desc->h : 200.0;
        NSRect rect = NSMakeRect(x, y, w, h);
        NSWindow *win = [[NSWindow alloc] initWithContentRect:rect
                                                    styleMask:mask
                                                      backing:NSBackingStoreBuffered
                                                        defer:YES];
        [win setReleasedWhenClosed:NO];
        NSString *title = [NSString stringWithUTF8String:desc->caption];
        [win setTitle:title];
        void *retained = (__bridge_retained void *)win;
        st->windows[slot] = retained;
        st->window_count++;
        *out_handle = (uintptr_t)retained;
    }
    return OFUI_OK;
}

static void cocoa_win_destroy(void *backend_data, uintptr_t handle) {
    ofui_cocoa_state_t *st = (ofui_cocoa_state_t *)backend_data;
    if (st == NULL) {
        return;
    }
    int slot = find_cocoa_slot(st, handle);
    if (slot < 0) {
        return;
    }
    @autoreleasepool {
        NSWindow *win = (__bridge_transfer NSWindow *)st->windows[slot];
        [win close];
        st->windows[slot] = NULL;
    }
    st->window_count--;
}

static ofui_status_t cocoa_win_set_text(void *backend_data, uintptr_t handle, const char *text) {
    ofui_cocoa_state_t *st = (ofui_cocoa_state_t *)backend_data;
    if (st == NULL || text == NULL) {
        return OFUI_ERR_INVALID_ARG;
    }
    int slot = find_cocoa_slot(st, handle);
    if (slot < 0) {
        return OFUI_ERR_NOT_FOUND;
    }
    @autoreleasepool {
        NSWindow *win = (__bridge NSWindow *)st->windows[slot];
        [win setTitle:[NSString stringWithUTF8String:text]];
    }
    return OFUI_OK;
}

static ofui_status_t cocoa_win_show(void *backend_data, uintptr_t handle, bool visible) {
    ofui_cocoa_state_t *st = (ofui_cocoa_state_t *)backend_data;
    if (st == NULL) {
        return OFUI_ERR_INVALID_ARG;
    }
    int slot = find_cocoa_slot(st, handle);
    if (slot < 0) {
        return OFUI_ERR_NOT_FOUND;
    }
    @autoreleasepool {
        NSWindow *win = (__bridge NSWindow *)st->windows[slot];
        if (visible && !st->offscreen_mode) {
            [win orderFront:nil];
        } else {
            [win orderOut:nil];
        }
    }
    return OFUI_OK;
}

static ofui_status_t cocoa_win_enable(void *backend_data, uintptr_t handle, bool enabled) {
    ofui_cocoa_state_t *st = (ofui_cocoa_state_t *)backend_data;
    if (st == NULL) {
        return OFUI_ERR_INVALID_ARG;
    }
    int slot = find_cocoa_slot(st, handle);
    if (slot < 0) {
        return OFUI_ERR_NOT_FOUND;
    }
    @autoreleasepool {
        NSWindow *win = (__bridge NSWindow *)st->windows[slot];
        [win setIgnoresMouseEvents:!enabled];
    }
    return OFUI_OK;
}

static ofui_status_t cocoa_win_update(void *backend_data, uintptr_t handle) {
    ofui_cocoa_state_t *st = (ofui_cocoa_state_t *)backend_data;
    if (st == NULL) {
        return OFUI_ERR_INVALID_ARG;
    }
    int slot = find_cocoa_slot(st, handle);
    if (slot < 0) {
        return OFUI_ERR_NOT_FOUND;
    }
    @autoreleasepool {
        NSWindow *win = (__bridge NSWindow *)st->windows[slot];
        [win displayIfNeeded];
    }
    return OFUI_OK;
}

static void cocoa_poll_events(void *backend_data) {
    ofui_cocoa_state_t *st = (ofui_cocoa_state_t *)backend_data;
    if (st == NULL) {
        return;
    }
    @autoreleasepool {
        NSEvent *ev = [NSApp nextEventMatchingMask:NSEventMaskAny
                                         untilDate:[NSDate distantPast]
                                            inMode:NSDefaultRunLoopMode
                                           dequeue:YES];
        if (ev != nil) {
            [NSApp sendEvent:ev];
        }
    }
}

void ofui_cocoa_post_noop_event(void) {
    @autoreleasepool {
        NSEvent *ev = [NSEvent otherEventWithType:NSEventTypeApplicationDefined
                                         location:NSMakePoint(0, 0)
                                    modifierFlags:0
                                        timestamp:0
                                     windowNumber:0
                                          context:nil
                                          subtype:0
                                            data1:0
                                            data2:0];
        [NSApp postEvent:ev atStart:NO];
    }
}

ofui_pal_t ofui_pal_cocoa_make(ofui_cocoa_state_t *state) {
    ofui_pal_t pal;
    memset(&pal, 0, sizeof(pal));
    pal.name = "cocoa";
    pal.backend_data = state;
    pal.init = cocoa_init;
    pal.shutdown = cocoa_shutdown;
    pal.window_create = cocoa_win_create;
    pal.window_destroy = cocoa_win_destroy;
    pal.window_set_text = cocoa_win_set_text;
    pal.window_show = cocoa_win_show;
    pal.window_enable = cocoa_win_enable;
    pal.window_update = cocoa_win_update;
    pal.poll_events = cocoa_poll_events;
    return pal;
}
