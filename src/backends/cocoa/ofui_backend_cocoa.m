#import <Cocoa/Cocoa.h>
#import <ImageIO/ImageIO.h>
#import <OpenGL/OpenGL.h>
#import <OpenGL/gl.h>
#import <objc/runtime.h>

#include <stdlib.h>
#include <string.h>

#include "ofui/chrome.h"
#include "ofui/containers.h"
#include "ofui/controls.h"
#include "ofui/controls_ext.h"
#include "ofui/gl_print.h"
#include "ofui/graphics.h"
#include "ofui/pal_cocoa.h"
#include "ofui/services.h"

@interface OFUIFlippedView : NSView
@end

@implementation OFUIFlippedView
- (BOOL)isFlipped {
    return YES;
}
@end

@interface OFUICanvasView : NSView
@property (nonatomic, assign) const uint8_t *rgba;
@property (nonatomic, assign) int32_t imgW;
@property (nonatomic, assign) int32_t imgH;
@property (nonatomic, assign) ofui_mouse_event_fn onMouse;
@property (nonatomic, assign) void *userData;
- (void)dispatchMouseKind:(int32_t)kind x:(int32_t)x y:(int32_t)y flags:(int32_t)flags;
@end

@implementation OFUICanvasView
- (BOOL)isFlipped {
    return YES;
}

- (void)drawRect:(NSRect)dirtyRect {
    (void)dirtyRect;
    if (self.rgba == NULL || self.imgW <= 0 || self.imgH <= 0) {
        return;
    }
    CGContextRef cg = [[NSGraphicsContext currentContext] CGContext];
    if (cg == NULL) {
        return;
    }
    size_t nbytes = (size_t)self.imgW * (size_t)self.imgH * 4u;
    CGColorSpaceRef cs = CGColorSpaceCreateDeviceRGB();
    CGDataProviderRef dp = CGDataProviderCreateWithData(NULL, self.rgba, nbytes, NULL);
    CGImageRef img = CGImageCreate((size_t)self.imgW, (size_t)self.imgH, 8u, 32u,
                                   (size_t)self.imgW * 4u, cs,
                                   kCGBitmapByteOrderDefault | kCGImageAlphaLast,
                                   dp, NULL, false, kCGRenderingIntentDefault);
    if (img != NULL) {
        CGContextSaveGState(cg);
        CGContextTranslateCTM(cg, 0.0, self.bounds.size.height);
        CGContextScaleCTM(cg, 1.0, -1.0);
        CGContextDrawImage(cg, self.bounds, img);
        CGContextRestoreGState(cg);
        CGImageRelease(img);
    }
    CGDataProviderRelease(dp);
    CGColorSpaceRelease(cs);
}

- (void)dispatchMouseKind:(int32_t)kind x:(int32_t)x y:(int32_t)y flags:(int32_t)flags {
    if (self.onMouse != NULL) {
        self.onMouse(self.userData, kind, x, y, flags);
    }
}

- (void)mouseDown:(NSEvent *)ev {
    NSPoint p = [self convertPoint:[ev locationInWindow] fromView:nil];
    int32_t k = ([ev clickCount] >= 2) ? 4 : 1;
    [self dispatchMouseKind:k x:(int32_t)p.x y:(int32_t)p.y flags:1];
}

- (void)mouseUp:(NSEvent *)ev {
    NSPoint p = [self convertPoint:[ev locationInWindow] fromView:nil];
    [self dispatchMouseKind:2 x:(int32_t)p.x y:(int32_t)p.y flags:0];
}

- (void)rightMouseDown:(NSEvent *)ev {
    NSPoint p = [self convertPoint:[ev locationInWindow] fromView:nil];
    [self dispatchMouseKind:3 x:(int32_t)p.x y:(int32_t)p.y flags:2];
}

- (void)mouseDragged:(NSEvent *)ev {
    NSPoint p = [self convertPoint:[ev locationInWindow] fromView:nil];
    [self dispatchMouseKind:0 x:(int32_t)p.x y:(int32_t)p.y flags:1];
}
@end

@interface OFUIWindowDelegate : NSObject <NSWindowDelegate>
@property (nonatomic, assign) ofui_win_callbacks_t callbacks;
@property (nonatomic, assign) ofui_cocoa_state_t *cocoaState;
@property (nonatomic, assign) int cocoaSlot;
@end

@implementation OFUIWindowDelegate
- (BOOL)windowShouldClose:(NSWindow *)sender {
    (void)sender;
    if (self.callbacks.on_should_close != NULL) {
        return self.callbacks.on_should_close(self.callbacks.user_data) ? YES : NO;
    }
    return YES;
}

- (void)windowWillClose:(NSNotification *)notification {
    (void)notification;
    if (self.cocoaState != NULL && self.cocoaSlot >= 0 &&
        self.cocoaState->windows[self.cocoaSlot] != NULL) {
        NSWindow *win = (__bridge_transfer NSWindow *)self.cocoaState->windows[self.cocoaSlot];
        [win setDelegate:nil];
        self.cocoaState->windows[self.cocoaSlot] = NULL;
        self.cocoaState->window_count--;
        if (self.cocoaState->delegates[self.cocoaSlot] != NULL) {
            OFUIWindowDelegate *selfRef =
                (__bridge_transfer OFUIWindowDelegate *)self.cocoaState->delegates[self.cocoaSlot];
            (void)selfRef;
            self.cocoaState->delegates[self.cocoaSlot] = NULL;
        }
    }
    if (self.callbacks.on_will_close != NULL) {
        self.callbacks.on_will_close(self.callbacks.user_data);
    }
}

- (void)windowDidResize:(NSNotification *)notification {
    NSWindow *win = (NSWindow *)[notification object];
    if (self.callbacks.on_resize != NULL) {
        NSRect content = [[win contentView] frame];
        self.callbacks.on_resize(self.callbacks.user_data, (int32_t)content.size.width,
                                 (int32_t)content.size.height);
    }
}

- (void)windowDidMove:(NSNotification *)notification {
    NSWindow *win = (NSWindow *)[notification object];
    if (self.callbacks.on_move != NULL) {
        NSRect frame = [win frame];
        self.callbacks.on_move(self.callbacks.user_data, (int32_t)frame.origin.x,
                               (int32_t)frame.origin.y);
    }
}
@end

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
            : NSApplicationActivationPolicyRegular;
        [app setActivationPolicy:policy];
        st->offscreen_mode ? (void)app : [app finishLaunching];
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
                [win setDelegate:nil];
                [win close];
                st->windows[i] = NULL;
            }
            if (st->delegates[i] != NULL) {
                OFUIWindowDelegate *del = (__bridge_transfer OFUIWindowDelegate *)st->delegates[i];
                (void)del;
                st->delegates[i] = NULL;
            }
            if (st->toolbar_proxies[i] != NULL) {
                id tp = (__bridge_transfer id)st->toolbar_proxies[i];
                (void)tp;
                st->toolbar_proxies[i] = NULL;
            }
            for (size_t p = 0u; p < st->status_pane_counts[i]; p++) {
                if (st->status_panes[i][p] != NULL) {
                    NSView *sp = (__bridge_transfer NSView *)st->status_panes[i][p];
                    (void)sp;
                    st->status_panes[i][p] = NULL;
                }
            }
            st->status_pane_counts[i] = 0u;
        }
        if (st->active_menu != NULL) {
            NSMenu *m = (__bridge_transfer NSMenu *)st->active_menu;
            (void)m;
            st->active_menu = NULL;
        }
        if (st->active_menu_proxy != NULL) {
            id p = (__bridge_transfer id)st->active_menu_proxy;
            (void)p;
            st->active_menu_proxy = NULL;
        }
        for (size_t i = 0u; i < OFUI_COCOA_MAX_TIMERS; i++) {
            if (st->timers[i] != NULL) {
                NSTimer *t = (__bridge_transfer NSTimer *)st->timers[i];
                [t invalidate];
                st->timers[i] = NULL;
            }
            if (st->timer_proxies[i] != NULL) {
                id tp = (__bridge_transfer id)st->timer_proxies[i];
                (void)tp;
                st->timer_proxies[i] = NULL;
            }
            st->timer_ids[i] = 0;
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
        OFUIFlippedView *flipped = [[OFUIFlippedView alloc] initWithFrame:NSMakeRect(0, 0, w, h)];
        [win setContentView:flipped];
        OFUIWindowDelegate *del = [[OFUIWindowDelegate alloc] init];
        del.cocoaState = st;
        del.cocoaSlot = slot;
        [win setDelegate:del];
        NSString *title = [NSString stringWithUTF8String:desc->caption];
        [win setTitle:title];
        void *retained = (__bridge_retained void *)win;
        st->windows[slot] = retained;
        st->delegates[slot] = (__bridge_retained void *)del;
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
        [win setDelegate:nil];
        [win close];
        st->windows[slot] = NULL;
        if (st->delegates[slot] != NULL) {
            OFUIWindowDelegate *del = (__bridge_transfer OFUIWindowDelegate *)st->delegates[slot];
            (void)del;
            st->delegates[slot] = NULL;
        }
        if (st->toolbar_proxies[slot] != NULL) {
            id tp = (__bridge_transfer id)st->toolbar_proxies[slot];
            (void)tp;
            st->toolbar_proxies[slot] = NULL;
        }
        for (size_t p = 0u; p < st->status_pane_counts[slot]; p++) {
            if (st->status_panes[slot][p] != NULL) {
                NSView *sp = (__bridge_transfer NSView *)st->status_panes[slot][p];
                (void)sp;
                st->status_panes[slot][p] = NULL;
            }
        }
        st->status_pane_counts[slot] = 0u;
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
            [win makeKeyAndOrderFront:nil];
            [NSApp activateIgnoringOtherApps:YES];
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

static ofui_status_t cocoa_win_move(void *backend_data,
                                    uintptr_t handle,
                                    int32_t x,
                                    int32_t y) {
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
        [win setFrameOrigin:NSMakePoint((CGFloat)x, (CGFloat)y)];
    }
    return OFUI_OK;
}

static ofui_status_t cocoa_win_resize(void *backend_data,
                                      uintptr_t handle,
                                      int32_t w,
                                      int32_t h) {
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
        [win setContentSize:NSMakeSize((CGFloat)(w > 0 ? w : 1), (CGFloat)(h > 0 ? h : 1))];
    }
    return OFUI_OK;
}

static ofui_status_t cocoa_win_get_rect(void *backend_data,
                                        uintptr_t handle,
                                        int32_t *out_x,
                                        int32_t *out_y,
                                        int32_t *out_w,
                                        int32_t *out_h) {
    ofui_cocoa_state_t *st = (ofui_cocoa_state_t *)backend_data;
    if (st == NULL || out_x == NULL || out_y == NULL || out_w == NULL || out_h == NULL) {
        return OFUI_ERR_INVALID_ARG;
    }
    int slot = find_cocoa_slot(st, handle);
    if (slot < 0) {
        return OFUI_ERR_NOT_FOUND;
    }
    @autoreleasepool {
        NSWindow *win = (__bridge NSWindow *)st->windows[slot];
        NSRect frame = [win frame];
        NSRect content = [[win contentView] frame];
        *out_x = (int32_t)frame.origin.x;
        *out_y = (int32_t)frame.origin.y;
        *out_w = (int32_t)content.size.width;
        *out_h = (int32_t)content.size.height;
    }
    return OFUI_OK;
}

static ofui_status_t cocoa_win_set_callbacks(void *backend_data,
                                             uintptr_t handle,
                                             const ofui_win_callbacks_t *cbs) {
    ofui_cocoa_state_t *st = (ofui_cocoa_state_t *)backend_data;
    if (st == NULL) {
        return OFUI_ERR_INVALID_ARG;
    }
    int slot = find_cocoa_slot(st, handle);
    if (slot < 0) {
        return OFUI_ERR_NOT_FOUND;
    }
    @autoreleasepool {
        OFUIWindowDelegate *del = (__bridge OFUIWindowDelegate *)st->delegates[slot];
        if (cbs != NULL) {
            del.callbacks = *cbs;
        } else {
            ofui_win_callbacks_t empty;
            memset(&empty, 0, sizeof(empty));
            del.callbacks = empty;
        }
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

static void cocoa_run_modal(void *backend_data,
                            ofui_modal_continue_fn should_continue,
                            void *user_data) {
    ofui_cocoa_state_t *st = (ofui_cocoa_state_t *)backend_data;
    if (st == NULL || should_continue == NULL) {
        return;
    }
    if (st->offscreen_mode) {
        if (should_continue(user_data)) {
            cocoa_poll_events(backend_data);
        }
        return;
    }
    while (should_continue(user_data)) {
        @autoreleasepool {
            NSEvent *ev = [NSApp nextEventMatchingMask:NSEventMaskAny
                                             untilDate:[NSDate distantFuture]
                                                inMode:NSDefaultRunLoopMode
                                               dequeue:YES];
            if (ev != nil) {
                [NSApp sendEvent:ev];
                [NSApp updateWindows];
            }
        }
    }
}

static void cocoa_stop_modal(void *backend_data) {
    if (backend_data == NULL) {
        return;
    }
    ofui_cocoa_post_noop_event();
}

bool ofui_cocoa_simulate_close(uintptr_t handle) {
    if (handle == 0u) {
        return false;
    }
    @autoreleasepool {
        NSWindow *win = (__bridge NSWindow *)(void *)handle;
        id<NSWindowDelegate> del = [win delegate];
        BOOL allow = [del windowShouldClose:win];
        if (allow) {
            [win close];
        }
        return allow ? true : false;
    }
}

static ofui_status_t cocoa_ctrl_create(void *backend_data,
                                       uintptr_t win_handle,
                                       int32_t kind,
                                       int32_t x,
                                       int32_t y,
                                       int32_t w,
                                       int32_t h,
                                       const char *text,
                                       const char *tooltip,
                                       bool password,
                                       uintptr_t *out_ctrl_handle) {
    ofui_cocoa_state_t *st = (ofui_cocoa_state_t *)backend_data;
    if (st == NULL || out_ctrl_handle == NULL || text == NULL) {
        return OFUI_ERR_INVALID_ARG;
    }
    int slot = find_cocoa_slot(st, win_handle);
    if (slot < 0) {
        return OFUI_ERR_NOT_FOUND;
    }
    @autoreleasepool {
        NSWindow *win = (__bridge NSWindow *)st->windows[slot];
        NSRect frame = NSMakeRect((CGFloat)x, (CGFloat)y, (CGFloat)(w > 0 ? w : 60),
                                  (CGFloat)(h > 0 ? h : 24));
        NSString *nsText = [NSString stringWithUTF8String:text];
        NSView *view = nil;
        if (kind == OFUI_CTRL_BUTTON || kind == OFUI_CTRL_BITMAP_BUTTON) {
            NSButton *btn = [[NSButton alloc] initWithFrame:frame];
            [btn setButtonType:NSButtonTypeMomentaryPushIn];
            [btn setBezelStyle:NSBezelStyleRounded];
            [btn setTitle:nsText];
            view = btn;
        } else if (kind == OFUI_CTRL_CHECKBOX) {
            NSButton *chk = [[NSButton alloc] initWithFrame:frame];
            [chk setButtonType:NSButtonTypeSwitch];
            [chk setTitle:nsText];
            view = chk;
        } else if (kind == OFUI_CTRL_RADIO) {
            NSButton *rad = [[NSButton alloc] initWithFrame:frame];
            [rad setButtonType:NSButtonTypeRadio];
            [rad setTitle:nsText];
            view = rad;
        } else if (kind == OFUI_CTRL_ICON) {
            NSImageView *iv = [[NSImageView alloc] initWithFrame:frame];
            view = iv;
        } else if (kind == OFUI_EXT_MULTILINE || kind == OFUI_EXT_RICH_EDIT ||
                   kind == OFUI_EXT_LISTBOX) {
            NSScrollView *sv = [[NSScrollView alloc] initWithFrame:frame];
            [sv setHasVerticalScroller:YES];
            [sv setBorderType:NSBezelBorder];
            NSTextView *tv = [[NSTextView alloc] initWithFrame:frame];
            [tv setAllowsUndo:YES];
            [sv setDocumentView:tv];
            view = sv;
        } else if (kind == OFUI_EXT_COMBOBOX) {
            NSComboBox *cb = [[NSComboBox alloc] initWithFrame:frame];
            view = cb;
        } else if (kind == OFUI_EXT_SLIDER || kind == OFUI_EXT_SCROLLBAR) {
            NSSlider *sl = [[NSSlider alloc] initWithFrame:frame];
            [sl setMinValue:0.0];
            [sl setMaxValue:100.0];
            view = sl;
        } else if (kind == OFUI_EXT_SPINNER) {
            NSStepper *stView = [[NSStepper alloc] initWithFrame:frame];
            view = stView;
        } else if (kind == OFUI_EXT_PROGRESS) {
            NSProgressIndicator *pi = [[NSProgressIndicator alloc] initWithFrame:frame];
            [pi setIndeterminate:NO];
            [pi setMinValue:0.0];
            [pi setMaxValue:1.0];
            view = pi;
        } else if (kind == OFUI_EXT_DATETIME) {
            NSDatePicker *dp = [[NSDatePicker alloc] initWithFrame:frame];
            view = dp;
        } else if (kind == OFUI_EXT_SEPARATOR) {
            NSBox *sep = [[NSBox alloc] initWithFrame:frame];
            [sep setBoxType:NSBoxSeparator];
            view = sep;
        } else if (kind == OFUI_CONT_TABS) {
            NSTabView *tabs = [[NSTabView alloc] initWithFrame:frame];
            view = tabs;
        } else if (kind == OFUI_CONT_SPLITTER) {
            NSSplitView *split = [[NSSplitView alloc] initWithFrame:frame];
            view = split;
        } else if (kind == OFUI_CONT_LISTVIEW || kind == OFUI_CONT_GRID) {
            NSScrollView *sv = [[NSScrollView alloc] initWithFrame:frame];
            NSTableView *tbl = [[NSTableView alloc] initWithFrame:frame];
            [sv setDocumentView:tbl];
            view = sv;
        } else if (kind == OFUI_CONT_TREEVIEW) {
            NSScrollView *sv = [[NSScrollView alloc] initWithFrame:frame];
            NSOutlineView *ov = [[NSOutlineView alloc] initWithFrame:frame];
            [sv setDocumentView:ov];
            view = sv;
        } else if (kind == OFUI_CTRL_CANVAS || kind == OFUI_CTRL_OPENGL) {
            OFUICanvasView *cv = [[OFUICanvasView alloc] initWithFrame:frame];
            view = cv;
        } else if (password) {
            NSSecureTextField *sf = [[NSSecureTextField alloc] initWithFrame:frame];
            [sf setStringValue:nsText];
            view = sf;
        } else {
            NSTextField *tf = [[NSTextField alloc] initWithFrame:frame];
            [tf setStringValue:nsText];
            if (kind == OFUI_CTRL_STATIC) {
                [tf setEditable:NO];
                [tf setBezeled:NO];
                [tf setDrawsBackground:NO];
            }
            view = tf;
        }
        if (tooltip != NULL && tooltip[0] != '\0') {
            [view setToolTip:[NSString stringWithUTF8String:tooltip]];
        }
        [[win contentView] addSubview:view];
        *out_ctrl_handle = (uintptr_t)(__bridge_retained void *)view;
    }
    return OFUI_OK;
}

@interface OFUIControlProxy : NSObject <NSTextFieldDelegate, NSTextViewDelegate, NSTabViewDelegate, NSComboBoxDelegate>
@property (nonatomic, assign) int32_t ctrlId;
@property (nonatomic, assign) BOOL isToggle;
@property (nonatomic, assign) ofui_ctrl_callbacks_t callbacks;
- (void)onButtonAction:(id)sender;
- (void)onValueAction:(id)sender;
@end

@implementation OFUIControlProxy
- (void)onButtonAction:(id)sender {
    NSButton *btn = (NSButton *)sender;
    if (self.isToggle) {
        if (self.callbacks.on_toggle != NULL) {
            self.callbacks.on_toggle(self.callbacks.user_data, self.ctrlId,
                                     [btn state] == NSControlStateValueOn);
        }
    } else if (self.callbacks.on_click != NULL) {
        self.callbacks.on_click(self.callbacks.user_data, self.ctrlId);
    }
}

- (void)onValueAction:(id)sender {
    if (self.callbacks.on_value_change != NULL) {
        self.callbacks.on_value_change(self.callbacks.user_data, self.ctrlId,
                                       [(NSControl *)sender doubleValue]);
    }
}

- (void)controlTextDidBeginEditing:(NSNotification *)obj {
    (void)obj;
    if (self.callbacks.on_focus != NULL) {
        self.callbacks.on_focus(self.callbacks.user_data, self.ctrlId, true);
    }
}

- (void)controlTextDidChange:(NSNotification *)obj {
    NSTextField *tf = (NSTextField *)[obj object];
    if (self.callbacks.on_text_change != NULL) {
        self.callbacks.on_text_change(self.callbacks.user_data, self.ctrlId,
                                      [[tf stringValue] UTF8String]);
    }
}

- (void)controlTextDidEndEditing:(NSNotification *)obj {
    (void)obj;
    if (self.callbacks.on_focus != NULL) {
        self.callbacks.on_focus(self.callbacks.user_data, self.ctrlId, false);
    }
}

- (void)textDidChange:(NSNotification *)notification {
    NSTextView *tv = (NSTextView *)[notification object];
    if (self.callbacks.on_text_change != NULL) {
        self.callbacks.on_text_change(self.callbacks.user_data, self.ctrlId,
                                      [[tv string] UTF8String]);
    }
}

- (void)comboBoxSelectionDidChange:(NSNotification *)notification {
    NSComboBox *cb = (NSComboBox *)[notification object];
    if (self.callbacks.on_select != NULL) {
        self.callbacks.on_select(self.callbacks.user_data, self.ctrlId,
                                 (int32_t)[cb indexOfSelectedItem] + 1, 1);
    }
}

- (void)tabView:(NSTabView *)tabView didSelectTabViewItem:(NSTabViewItem *)tabViewItem {
    if (self.callbacks.on_select != NULL) {
        NSInteger idx = [tabView indexOfTabViewItem:tabViewItem];
        self.callbacks.on_select(self.callbacks.user_data, self.ctrlId, (int32_t)idx + 1, 1);
    }
}
@end

@interface OFUITableProxy : NSObject <NSTableViewDataSource, NSTableViewDelegate>
@property (nonatomic, assign) int32_t ctrlId;
@property (nonatomic, assign) ofui_ctrl_callbacks_t callbacks;
@property (nonatomic, strong) NSMutableArray<NSMutableArray<NSString *> *> *rows;
@end

@implementation OFUITableProxy
- (NSInteger)numberOfRowsInTableView:(NSTableView *)tableView {
    (void)tableView;
    return (NSInteger)[self.rows count];
}

- (id)tableView:(NSTableView *)tableView objectValueForTableColumn:(NSTableColumn *)col row:(NSInteger)row {
    NSInteger c = [[tableView tableColumns] indexOfObject:col];
    if (row >= 0 && (NSUInteger)row < [self.rows count] && c >= 0 &&
        (NSUInteger)c < [self.rows[(NSUInteger)row] count]) {
        return self.rows[(NSUInteger)row][(NSUInteger)c];
    }
    return @"";
}

- (void)tableView:(NSTableView *)tableView setObjectValue:(id)obj forTableColumn:(NSTableColumn *)col row:(NSInteger)row {
    NSInteger c = [[tableView tableColumns] indexOfObject:col];
    if (row >= 0 && (NSUInteger)row < [self.rows count] && c >= 0 &&
        (NSUInteger)c < [self.rows[(NSUInteger)row] count] && [obj isKindOfClass:[NSString class]]) {
        self.rows[(NSUInteger)row][(NSUInteger)c] = (NSString *)obj;
        if (self.callbacks.on_select != NULL) {
            self.callbacks.on_select(self.callbacks.user_data, self.ctrlId, (int32_t)row + 1,
                                     (int32_t)c + 1);
        }
    }
}

- (void)tableViewSelectionDidChange:(NSNotification *)notification {
    NSTableView *tv = (NSTableView *)[notification object];
    if (self.callbacks.on_select != NULL) {
        self.callbacks.on_select(self.callbacks.user_data, self.ctrlId,
                                 (int32_t)[tv selectedRow] + 1, 1);
    }
}
@end

@interface OFUIOutlineProxy : NSObject <NSOutlineViewDataSource, NSOutlineViewDelegate>
@property (nonatomic, assign) int32_t ctrlId;
@property (nonatomic, assign) ofui_ctrl_callbacks_t callbacks;
@property (nonatomic, strong) NSMutableArray<NSNumber *> *nodeIds;
@property (nonatomic, strong) NSMutableArray<NSNumber *> *parentIds;
@property (nonatomic, strong) NSMutableArray<NSString *> *labels;
- (NSArray<NSNumber *> *)childrenOf:(int32_t)pid;
@end

@implementation OFUIOutlineProxy
- (NSArray<NSNumber *> *)childrenOf:(int32_t)pid {
    NSMutableArray<NSNumber *> *out = [NSMutableArray array];
    for (NSUInteger i = 0u; i < [self.nodeIds count]; i++) {
        if ([self.parentIds[i] intValue] == pid) {
            [out addObject:self.nodeIds[i]];
        }
    }
    return out;
}

- (NSInteger)outlineView:(NSOutlineView *)ov numberOfChildrenOfItem:(id)item {
    (void)ov;
    int32_t pid = item != nil ? [(NSNumber *)item intValue] : 0;
    return (NSInteger)[[self childrenOf:pid] count];
}

- (id)outlineView:(NSOutlineView *)ov child:(NSInteger)index ofItem:(id)item {
    (void)ov;
    int32_t pid = item != nil ? [(NSNumber *)item intValue] : 0;
    return [self childrenOf:pid][(NSUInteger)index];
}

- (BOOL)outlineView:(NSOutlineView *)ov isItemExpandable:(id)item {
    (void)ov;
    int32_t pid = item != nil ? [(NSNumber *)item intValue] : 0;
    return [[self childrenOf:pid] count] > 0u;
}

- (id)outlineView:(NSOutlineView *)ov objectValueForTableColumn:(NSTableColumn *)col byItem:(id)item {
    (void)ov; (void)col;
    int32_t nid = [(NSNumber *)item intValue];
    for (NSUInteger i = 0u; i < [self.nodeIds count]; i++) {
        if ([self.nodeIds[i] intValue] == nid) {
            return self.labels[i];
        }
    }
    return @"";
}

- (void)outlineViewSelectionDidChange:(NSNotification *)notification {
    NSOutlineView *ov = (NSOutlineView *)[notification object];
    NSInteger r = [ov selectedRow];
    id item = (r >= 0) ? [ov itemAtRow:r] : nil;
    if (self.callbacks.on_select != NULL) {
        self.callbacks.on_select(self.callbacks.user_data, self.ctrlId,
                                 item != nil ? [(NSNumber *)item intValue] : 0, 1);
    }
}
@end

static const char kOfuiDataProxyAssocKey = 0;

static const char kOfuiProxyAssocKey = 0;

static ofui_status_t cocoa_ctrl_set_text(void *backend_data,
                                         uintptr_t ctrl_handle,
                                         const char *text) {
    if (backend_data == NULL || ctrl_handle == 0u || text == NULL) {
        return OFUI_ERR_INVALID_ARG;
    }
    @autoreleasepool {
        NSView *view = (__bridge NSView *)(void *)ctrl_handle;
        NSString *nsText = [NSString stringWithUTF8String:text];
        if ([view isKindOfClass:[NSTextField class]]) {
            [(NSTextField *)view setStringValue:nsText];
        } else if ([view isKindOfClass:[NSButton class]]) {
            [(NSButton *)view setTitle:nsText];
        } else if ([view isKindOfClass:[NSScrollView class]]) {
            NSView *doc = [(NSScrollView *)view documentView];
            if ([doc isKindOfClass:[NSTextView class]]) {
                [(NSTextView *)doc setString:nsText];
            }
        }
    }
    return OFUI_OK;
}

static ofui_status_t cocoa_ctrl_set_checked(void *backend_data,
                                            uintptr_t ctrl_handle,
                                            bool checked) {
    if (backend_data == NULL || ctrl_handle == 0u) {
        return OFUI_ERR_INVALID_ARG;
    }
    @autoreleasepool {
        NSView *view = (__bridge NSView *)(void *)ctrl_handle;
        if ([view isKindOfClass:[NSButton class]]) {
            [(NSButton *)view setState:(checked ? NSControlStateValueOn : NSControlStateValueOff)];
        }
    }
    return OFUI_OK;
}

static ofui_status_t cocoa_ctrl_set_enabled(void *backend_data,
                                            uintptr_t ctrl_handle,
                                            bool enabled) {
    if (backend_data == NULL || ctrl_handle == 0u) {
        return OFUI_ERR_INVALID_ARG;
    }
    @autoreleasepool {
        NSView *view = (__bridge NSView *)(void *)ctrl_handle;
        if ([view isKindOfClass:[NSControl class]]) {
            [(NSControl *)view setEnabled:(enabled ? YES : NO)];
        }
    }
    return OFUI_OK;
}

static ofui_status_t cocoa_ctrl_set_focus(void *backend_data,
                                          uintptr_t win_handle,
                                          uintptr_t ctrl_handle) {
    ofui_cocoa_state_t *st = (ofui_cocoa_state_t *)backend_data;
    if (st == NULL || ctrl_handle == 0u) {
        return OFUI_ERR_INVALID_ARG;
    }
    int slot = find_cocoa_slot(st, win_handle);
    if (slot < 0) {
        return OFUI_ERR_NOT_FOUND;
    }
    @autoreleasepool {
        NSWindow *win = (__bridge NSWindow *)st->windows[slot];
        NSView *view = (__bridge NSView *)(void *)ctrl_handle;
        [win makeFirstResponder:view];
    }
    return OFUI_OK;
}

static ofui_status_t cocoa_ctrl_set_style(void *backend_data,
                                          uintptr_t ctrl_handle,
                                          const ofui_ctrl_style_t *style) {
    if (backend_data == NULL || ctrl_handle == 0u || style == NULL) {
        return OFUI_ERR_INVALID_ARG;
    }
    @autoreleasepool {
        NSView *view = (__bridge NSView *)(void *)ctrl_handle;
        CGFloat pt = (CGFloat)(style->font_size_pt * style->font_scale);
        if (pt < 6.0) {
            pt = 11.0;
        }
        NSFont *font = nil;
        if (style->font_family[0] != '\0' && strcmp(style->font_family, "System") != 0) {
            font = [NSFont fontWithName:[NSString stringWithUTF8String:style->font_family] size:pt];
        }
        if (font == nil) {
            font = style->bold ? [NSFont boldSystemFontOfSize:pt] : [NSFont systemFontOfSize:pt];
        } else if (style->bold) {
            font = [[NSFontManager sharedFontManager] convertFont:font toHaveTrait:NSBoldFontMask];
        }
        if (style->italic) {
            font = [[NSFontManager sharedFontManager] convertFont:font toHaveTrait:NSItalicFontMask];
        }
        if ([view isKindOfClass:[NSControl class]]) {
            [(NSControl *)view setFont:font];
        }
        if ([view isKindOfClass:[NSTextField class]]) {
            NSTextField *tf = (NSTextField *)view;
            [tf setTextColor:[NSColor colorWithSRGBRed:(CGFloat)style->fg_r / 255.0
                                                 green:(CGFloat)style->fg_g / 255.0
                                                  blue:(CGFloat)style->fg_b / 255.0
                                                 alpha:1.0]];
            if (style->has_bg) {
                [tf setDrawsBackground:YES];
                [tf setBackgroundColor:[NSColor colorWithSRGBRed:(CGFloat)style->bg_r / 255.0
                                                           green:(CGFloat)style->bg_g / 255.0
                                                            blue:(CGFloat)style->bg_b / 255.0
                                                           alpha:1.0]];
            }
        }
    }
    return OFUI_OK;
}

static ofui_status_t cocoa_ctrl_set_callbacks(void *backend_data,
                                              uintptr_t ctrl_handle,
                                              int32_t ctrl_id,
                                              const ofui_ctrl_callbacks_t *cbs) {
    if (backend_data == NULL || ctrl_handle == 0u || cbs == NULL) {
        return OFUI_ERR_INVALID_ARG;
    }
    @autoreleasepool {
        NSView *view = (__bridge NSView *)(void *)ctrl_handle;
        OFUIControlProxy *proxy = [[OFUIControlProxy alloc] init];
        proxy.ctrlId = ctrl_id;
        proxy.callbacks = *cbs;
        objc_setAssociatedObject(view, &kOfuiProxyAssocKey, proxy,
                                 OBJC_ASSOCIATION_RETAIN_NONATOMIC);
        if ([view isKindOfClass:[NSButton class]]) {
            NSButton *btn = (NSButton *)view;
            proxy.isToggle = (cbs->on_toggle != NULL);
            [btn setTarget:proxy];
            [btn setAction:@selector(onButtonAction:)];
        } else if ([view isKindOfClass:[NSSlider class]] || [view isKindOfClass:[NSStepper class]]) {
            NSControl *ctl = (NSControl *)view;
            [ctl setTarget:proxy];
            [ctl setAction:@selector(onValueAction:)];
        } else if ([view isKindOfClass:[NSComboBox class]]) {
            [(NSComboBox *)view setDelegate:proxy];
        } else if ([view isKindOfClass:[NSTextField class]]) {
            [(NSTextField *)view setDelegate:proxy];
        } else if ([view isKindOfClass:[NSTabView class]]) {
            [(NSTabView *)view setDelegate:proxy];
        } else if ([view isKindOfClass:[NSScrollView class]]) {
            NSView *doc = [(NSScrollView *)view documentView];
            if ([doc isKindOfClass:[NSTextView class]]) {
                [(NSTextView *)doc setDelegate:proxy];
            }
        }
    }
    return OFUI_OK;
}

static ofui_status_t cocoa_ctrl_create_box(void *backend_data,
                                           uintptr_t win_handle,
                                           int32_t x,
                                           int32_t y,
                                           int32_t w,
                                           int32_t h,
                                           const char *title,
                                           int32_t box_style,
                                           uintptr_t *out_handle) {
    ofui_cocoa_state_t *st = (ofui_cocoa_state_t *)backend_data;
    if (st == NULL || out_handle == NULL) {
        return OFUI_ERR_INVALID_ARG;
    }
    int slot = find_cocoa_slot(st, win_handle);
    if (slot < 0) {
        return OFUI_ERR_NOT_FOUND;
    }
    @autoreleasepool {
        NSWindow *win = (__bridge NSWindow *)st->windows[slot];
        NSRect frame = NSMakeRect((CGFloat)x, (CGFloat)y, (CGFloat)(w > 0 ? w : 40),
                                  (CGFloat)(h > 0 ? h : 20));
        NSBox *box = [[NSBox alloc] initWithFrame:frame];
        if (title != NULL && title[0] != '\0') {
            [box setTitle:[NSString stringWithUTF8String:title]];
            [box setTitlePosition:NSAtTop];
        } else {
            [box setTitlePosition:NSNoTitle];
        }
        [box setBoxType:(box_style == OFUI_BOX_ETCHED ? NSBoxSeparator : NSBoxPrimary)];
        [[win contentView] addSubview:box positioned:NSWindowBelow relativeTo:nil];
        *out_handle = (uintptr_t)(__bridge_retained void *)box;
    }
    return OFUI_OK;
}

void ofui_cocoa_simulate_ctrl_event(uintptr_t ctrl_handle, int32_t ev_kind, const char *text) {
    if (ctrl_handle == 0u) {
        return;
    }
    @autoreleasepool {
        NSView *view = (__bridge NSView *)(void *)ctrl_handle;
        OFUIControlProxy *proxy = objc_getAssociatedObject(view, &kOfuiProxyAssocKey);
        if (proxy == nil) {
            return;
        }
        if (ev_kind == 0 && [view isKindOfClass:[NSButton class]]) {
            NSButton *btn = (NSButton *)view;
            if (proxy.isToggle) {
                [btn setState:([btn state] == NSControlStateValueOn ? NSControlStateValueOff
                                                                    : NSControlStateValueOn)];
            }
            [proxy onButtonAction:btn];
        } else if (ev_kind == 1 && [view isKindOfClass:[NSTextField class]]) {
            NSTextField *tf = (NSTextField *)view;
            if (text != NULL) {
                [tf setStringValue:[NSString stringWithUTF8String:text]];
            }
            NSNotification *n = [NSNotification notificationWithName:NSControlTextDidChangeNotification
                                                              object:tf];
            [proxy controlTextDidBeginEditing:n];
            [proxy controlTextDidChange:n];
            [proxy controlTextDidEndEditing:n];
        }
    }
}

@interface OFUIMenuProxy : NSObject
@property (nonatomic, assign) ofui_menu_click_fn onClick;
@property (nonatomic, assign) void *userData;
- (void)onMenuAction:(id)sender;
@end

@implementation OFUIMenuProxy
- (void)onMenuAction:(id)sender {
    NSMenuItem *item = (NSMenuItem *)sender;
    if (self.onClick != NULL) {
        self.onClick(self.userData, (int32_t)[item tag]);
    }
}
@end

static ofui_status_t cocoa_ctrl_set_double(void *backend_data,
                                           uintptr_t ctrl_handle,
                                           double val) {
    if (backend_data == NULL || ctrl_handle == 0u) {
        return OFUI_ERR_INVALID_ARG;
    }
    @autoreleasepool {
        NSView *view = (__bridge NSView *)(void *)ctrl_handle;
        if ([view isKindOfClass:[NSProgressIndicator class]]) {
            [(NSProgressIndicator *)view setDoubleValue:val];
        } else if ([view isKindOfClass:[NSControl class]]) {
            [(NSControl *)view setDoubleValue:val];
        }
    }
    return OFUI_OK;
}

static ofui_status_t cocoa_ctrl_add_item(void *backend_data,
                                         uintptr_t ctrl_handle,
                                         const char *item) {
    if (backend_data == NULL || ctrl_handle == 0u || item == NULL) {
        return OFUI_ERR_INVALID_ARG;
    }
    @autoreleasepool {
        NSView *view = (__bridge NSView *)(void *)ctrl_handle;
        NSString *ns = [NSString stringWithUTF8String:item];
        if ([view isKindOfClass:[NSComboBox class]]) {
            [(NSComboBox *)view addItemWithObjectValue:ns];
        } else if ([view isKindOfClass:[NSTabView class]]) {
            NSTabViewItem *ti = [[NSTabViewItem alloc] initWithIdentifier:ns];
            [ti setLabel:ns];
            [(NSTabView *)view addTabViewItem:ti];
        }
    }
    return OFUI_OK;
}

static ofui_status_t cocoa_ctrl_set_selection(void *backend_data,
                                              uintptr_t ctrl_handle,
                                              int32_t index_1based) {
    if (backend_data == NULL || ctrl_handle == 0u || index_1based < 1) {
        return OFUI_ERR_INVALID_ARG;
    }
    @autoreleasepool {
        NSView *view = (__bridge NSView *)(void *)ctrl_handle;
        NSInteger idx = (NSInteger)(index_1based - 1);
        if ([view isKindOfClass:[NSComboBox class]]) {
            NSComboBox *cb = (NSComboBox *)view;
            if (idx < [cb numberOfItems]) {
                [cb selectItemAtIndex:idx];
            }
        } else if ([view isKindOfClass:[NSTabView class]]) {
            NSTabView *tv = (NSTabView *)view;
            if (idx < [tv numberOfTabViewItems]) {
                [tv selectTabViewItemAtIndex:idx];
            }
        }
    }
    return OFUI_OK;
}

static ofui_status_t cocoa_menu_attach(void *backend_data,
                                       uintptr_t win_handle,
                                       const void *menu_bar_ptr,
                                       ofui_menu_click_fn on_click,
                                       void *user_data) {
    (void)win_handle;
    ofui_cocoa_state_t *st = (ofui_cocoa_state_t *)backend_data;
    const ofui_menu_bar_t *menu = (const ofui_menu_bar_t *)menu_bar_ptr;
    if (st == NULL || menu == NULL) {
        return OFUI_ERR_INVALID_ARG;
    }
    @autoreleasepool {
        if (st->active_menu != NULL) {
            NSMenu *oldM = (__bridge_transfer NSMenu *)st->active_menu;
            (void)oldM;
            st->active_menu = NULL;
        }
        if (st->active_menu_proxy != NULL) {
            OFUIMenuProxy *oldP = (__bridge_transfer OFUIMenuProxy *)st->active_menu_proxy;
            (void)oldP;
            st->active_menu_proxy = NULL;
        }
        OFUIMenuProxy *proxy = [[OFUIMenuProxy alloc] init];
        proxy.onClick = on_click;
        proxy.userData = user_data;

        NSMenu *root = [[NSMenu alloc] initWithTitle:@"MainMenu"];
        NSMenu *submenus[OFUI_MAX_MENU_ITEMS];
        for (size_t i = 0u; i < OFUI_MAX_MENU_ITEMS; i++) {
            submenus[i] = nil;
        }
        for (size_t i = 0u; i < menu->count; i++) {
            const ofui_menu_item_t *it = &menu->items[i];
            NSMenu *parent = (it->parent_index >= 0 && (size_t)it->parent_index < i &&
                              submenus[it->parent_index] != nil)
                                 ? submenus[it->parent_index]
                                 : root;
            if (it->is_separator) {
                [parent addItem:[NSMenuItem separatorItem]];
                continue;
            }
            NSString *title = [NSString stringWithUTF8String:it->clean_label];
            NSMenuItem *nsItem = [[NSMenuItem alloc] initWithTitle:title
                                                            action:@selector(onMenuAction:)
                                                     keyEquivalent:@""];
            [nsItem setTag:(NSInteger)it->id];
            [nsItem setTarget:proxy];
            [nsItem setEnabled:it->enabled ? YES : NO];
            [nsItem setState:it->checked ? NSControlStateValueOn : NSControlStateValueOff];
            if (it->parent_index < 0) {
                NSMenu *sub = [[NSMenu alloc] initWithTitle:title];
                [nsItem setSubmenu:sub];
                submenus[i] = sub;
            }
            [parent addItem:nsItem];
        }
        if (!st->offscreen_mode) {
            [NSApp setMainMenu:root];
        }
        st->active_menu = (__bridge_retained void *)root;
        st->active_menu_proxy = (__bridge_retained void *)proxy;
    }
    return OFUI_OK;
}

void ofui_cocoa_simulate_menu_click(ofui_cocoa_state_t *st, int32_t item_id) {
    if (st == NULL || st->active_menu_proxy == NULL) {
        return;
    }
    @autoreleasepool {
        OFUIMenuProxy *proxy = (__bridge OFUIMenuProxy *)st->active_menu_proxy;
        NSMenuItem *fake = [[NSMenuItem alloc] initWithTitle:@"" action:nil keyEquivalent:@""];
        [fake setTag:(NSInteger)item_id];
        [proxy onMenuAction:fake];
    }
}

static ofui_status_t cocoa_canvas_attach(void *backend_data,
                                         uintptr_t ctrl_handle,
                                         const uint8_t *rgba,
                                         int32_t width,
                                         int32_t height,
                                         ofui_mouse_event_fn on_mouse,
                                         void *user_data) {
    if (backend_data == NULL || ctrl_handle == 0u || rgba == NULL || width <= 0 || height <= 0) {
        return OFUI_ERR_INVALID_ARG;
    }
    @autoreleasepool {
        NSView *view = (__bridge NSView *)(void *)ctrl_handle;
        if ([view isKindOfClass:[OFUICanvasView class]]) {
            OFUICanvasView *cv = (OFUICanvasView *)view;
            cv.rgba = rgba;
            cv.imgW = width;
            cv.imgH = height;
            cv.onMouse = on_mouse;
            cv.userData = user_data;
            [cv setNeedsDisplay:YES];
        }
    }
    return OFUI_OK;
}

static ofui_status_t cocoa_canvas_invalidate(void *backend_data, uintptr_t ctrl_handle) {
    if (backend_data == NULL || ctrl_handle == 0u) {
        return OFUI_ERR_INVALID_ARG;
    }
    @autoreleasepool {
        NSView *view = (__bridge NSView *)(void *)ctrl_handle;
        [view setNeedsDisplay:YES];
    }
    return OFUI_OK;
}

static ofui_status_t cocoa_image_load_file(void *backend_data,
                                           const char *path,
                                           int32_t frame_index,
                                           uint8_t **out_rgba,
                                           int32_t *out_w,
                                           int32_t *out_h,
                                           int32_t *out_frames) {
    if (backend_data == NULL || path == NULL || out_rgba == NULL || out_w == NULL ||
        out_h == NULL) {
        return OFUI_ERR_INVALID_ARG;
    }
    *out_rgba = NULL;
    @autoreleasepool {
        NSString *nsPath = [NSString stringWithUTF8String:path];
        NSURL *url = [NSURL fileURLWithPath:nsPath];
        CGImageSourceRef src = CGImageSourceCreateWithURL((__bridge CFURLRef)url, NULL);
        if (src == NULL) {
            return OFUI_ERR_NOT_FOUND;
        }
        size_t cnt = CGImageSourceGetCount(src);
        if (out_frames != NULL) {
            *out_frames = (int32_t)cnt;
        }
        size_t idx = (frame_index > 0 && (size_t)frame_index < cnt) ? (size_t)frame_index : 0u;
        CGImageRef img = CGImageSourceCreateImageAtIndex(src, idx, NULL);
        CFRelease(src);
        if (img == NULL) {
            return OFUI_ERR_PARSE;
        }
        size_t w = CGImageGetWidth(img);
        size_t h = CGImageGetHeight(img);
        uint8_t *buf = (uint8_t *)calloc(w * h, 4u);
        CGColorSpaceRef cs = CGColorSpaceCreateDeviceRGB();
        CGContextRef ctx = CGBitmapContextCreate(buf, w, h, 8u, w * 4u, cs,
                                                 kCGBitmapByteOrderDefault | kCGImageAlphaPremultipliedLast);
        CGContextDrawImage(ctx, CGRectMake(0, 0, (CGFloat)w, (CGFloat)h), img);
        CGContextRelease(ctx);
        CGColorSpaceRelease(cs);
        CGImageRelease(img);
        *out_rgba = buf;
        *out_w = (int32_t)w;
        *out_h = (int32_t)h;
    }
    return OFUI_OK;
}

static ofui_status_t cocoa_image_save_file(void *backend_data,
                                           const char *path,
                                           const uint8_t *rgba,
                                           int32_t width,
                                           int32_t height,
                                           const char *format) {
    if (backend_data == NULL || path == NULL || rgba == NULL || width <= 0 || height <= 0) {
        return OFUI_ERR_INVALID_ARG;
    }
    @autoreleasepool {
        CFStringRef uti = (format != NULL && strcmp(format, "gif") == 0)
                              ? CFSTR("com.compuserve.gif")
                              : CFSTR("public.png");
        NSString *nsPath = [NSString stringWithUTF8String:path];
        NSURL *url = [NSURL fileURLWithPath:nsPath];
        CGImageDestinationRef dst =
            CGImageDestinationCreateWithURL((__bridge CFURLRef)url, uti, 1u, NULL);
        if (dst == NULL) {
            return OFUI_ERR_BACKEND;
        }
        CGColorSpaceRef cs = CGColorSpaceCreateDeviceRGB();
        CGDataProviderRef dp =
            CGDataProviderCreateWithData(NULL, rgba, (size_t)width * (size_t)height * 4u, NULL);
        CGImageRef img = CGImageCreate((size_t)width, (size_t)height, 8u, 32u,
                                       (size_t)width * 4u, cs,
                                       kCGBitmapByteOrderDefault | kCGImageAlphaLast,
                                       dp, NULL, false, kCGRenderingIntentDefault);
        CGImageDestinationAddImage(dst, img, NULL);
        bool ok = CGImageDestinationFinalize(dst);
        CGImageRelease(img);
        CGDataProviderRelease(dp);
        CGColorSpaceRelease(cs);
        CFRelease(dst);
        return ok ? OFUI_OK : OFUI_ERR_BACKEND;
    }
}

void ofui_cocoa_simulate_canvas_draw(uintptr_t ctrl_handle) {
    if (ctrl_handle == 0u) {
        return;
    }
    @autoreleasepool {
        NSView *view = (__bridge NSView *)(void *)ctrl_handle;
        if (![view isKindOfClass:[OFUICanvasView class]]) {
            return;
        }
        OFUICanvasView *cv = (OFUICanvasView *)view;
        /* Call drawRect without a graphics context first (NULL-context guard), then with CGBitmapContext */
        [cv drawRect:cv.bounds];
        size_t w = (size_t)(cv.bounds.size.width > 1 ? cv.bounds.size.width : 16);
        size_t h = (size_t)(cv.bounds.size.height > 1 ? cv.bounds.size.height : 16);
        uint8_t *tmp = (uint8_t *)calloc(w * h, 4u);
        CGColorSpaceRef cs = CGColorSpaceCreateDeviceRGB();
        CGContextRef cg = CGBitmapContextCreate(tmp, w, h, 8u, w * 4u, cs,
                                                kCGBitmapByteOrderDefault | kCGImageAlphaPremultipliedLast);
        NSGraphicsContext *nsg = [NSGraphicsContext graphicsContextWithCGContext:cg flipped:YES];
        [NSGraphicsContext saveGraphicsState];
        [NSGraphicsContext setCurrentContext:nsg];
        [cv drawRect:cv.bounds];
        [NSGraphicsContext restoreGraphicsState];
        CGContextRelease(cg);
        CGColorSpaceRelease(cs);
        free(tmp);
    }
}

void ofui_cocoa_simulate_canvas_mouse(uintptr_t ctrl_handle,
                                      int32_t kind,
                                      int32_t x,
                                      int32_t y,
                                      int32_t flags) {
    if (ctrl_handle == 0u) {
        return;
    }
    @autoreleasepool {
        NSView *view = (__bridge NSView *)(void *)ctrl_handle;
        if (![view isKindOfClass:[OFUICanvasView class]]) {
            return;
        }
        OFUICanvasView *cv = (OFUICanvasView *)view;
        NSPoint loc = NSMakePoint((CGFloat)x, (CGFloat)y);
        if (kind == 1 || kind == 4) {
            NSEvent *ev = [NSEvent mouseEventWithType:NSEventTypeLeftMouseDown
                                             location:loc
                                        modifierFlags:0
                                            timestamp:0
                                         windowNumber:0
                                              context:nil
                                          eventNumber:0
                                           clickCount:(kind == 4 ? 2 : 1)
                                             pressure:1.0f];
            [cv mouseDown:ev];
        } else if (kind == 2) {
            NSEvent *ev = [NSEvent mouseEventWithType:NSEventTypeLeftMouseUp
                                             location:loc
                                        modifierFlags:0
                                            timestamp:0
                                         windowNumber:0
                                              context:nil
                                          eventNumber:0
                                           clickCount:1
                                             pressure:0.0f];
            [cv mouseUp:ev];
        } else if (kind == 3) {
            NSEvent *ev = [NSEvent mouseEventWithType:NSEventTypeRightMouseDown
                                             location:loc
                                        modifierFlags:0
                                            timestamp:0
                                         windowNumber:0
                                              context:nil
                                          eventNumber:0
                                           clickCount:1
                                             pressure:1.0f];
            [cv rightMouseDown:ev];
        } else if (kind == 0) {
            NSEvent *ev = [NSEvent mouseEventWithType:NSEventTypeLeftMouseDragged
                                             location:loc
                                        modifierFlags:0
                                            timestamp:0
                                         windowNumber:0
                                              context:nil
                                          eventNumber:0
                                           clickCount:1
                                             pressure:1.0f];
            [cv mouseDragged:ev];
        } else {
            [cv dispatchMouseKind:kind x:x y:y flags:flags];
        }
    }
}

@interface OFUITimerProxy : NSObject
@property (nonatomic, assign) int32_t timerId;
@property (nonatomic, assign) ofui_timer_fire_fn onFire;
@property (nonatomic, assign) void *userData;
- (void)onTimerTick:(NSTimer *)timer;
@end

@implementation OFUITimerProxy
- (void)onTimerTick:(NSTimer *)timer {
    (void)timer;
    if (self.onFire != NULL) {
        self.onFire(self.userData, self.timerId);
    }
}
@end

static ofui_status_t cocoa_dialog_msgbox(void *backend_data,
                                         const char *title,
                                         const char *body,
                                         int32_t style,
                                         int32_t *out_ret) {
    ofui_cocoa_state_t *st = (ofui_cocoa_state_t *)backend_data;
    if (st == NULL || title == NULL || body == NULL || out_ret == NULL) {
        return OFUI_ERR_INVALID_ARG;
    }
    @autoreleasepool {
        NSAlert *alert = [[NSAlert alloc] init];
        [alert setMessageText:[NSString stringWithUTF8String:title]];
        [alert setInformativeText:[NSString stringWithUTF8String:body]];
        if (style == OFUI_MB_YESNO || style == OFUI_MB_YESNOCANCEL) {
            [alert addButtonWithTitle:@"Yes"];
            [alert addButtonWithTitle:@"No"];
        } else {
            [alert addButtonWithTitle:@"OK"];
        }
        if (style == OFUI_MB_OKCANCEL || style == OFUI_MB_YESNOCANCEL) {
            [alert addButtonWithTitle:@"Cancel"];
        }
        NSModalResponse r = st->offscreen_mode ? NSAlertThirdButtonReturn : [alert runModal];
        bool yn = (style == OFUI_MB_YESNO || style == OFUI_MB_YESNOCANCEL);
        *out_ret = (r == NSAlertFirstButtonReturn) ? (yn ? OFUI_IDYES : OFUI_IDOK) : ((r == NSAlertSecondButtonReturn && yn) ? OFUI_IDNO : OFUI_IDCANCEL);
    }
    return st->offscreen_mode ? OFUI_ERR_NOT_SUPPORTED : OFUI_OK;
}

static ofui_status_t cocoa_dialog_file(void *backend_data,
                                       const char *title,
                                       const char *filter,
                                       bool save_mode,
                                       bool dir_only,
                                       char *out_path,
                                       size_t cap) {
    (void)filter;
    ofui_cocoa_state_t *st = (ofui_cocoa_state_t *)backend_data;
    if (st == NULL || out_path == NULL || cap == 0u) {
        return OFUI_ERR_INVALID_ARG;
    }
    bool ok = false;
    @autoreleasepool {
        NSSavePanel *panel = save_mode ? [NSSavePanel savePanel] : [NSOpenPanel openPanel];
        if (title != NULL && title[0] != '\0') {
            [panel setTitle:[NSString stringWithUTF8String:title]];
        }
        if (!save_mode && dir_only) {
            NSOpenPanel *op = (NSOpenPanel *)panel;
            [op setCanChooseFiles:NO];
            [op setCanChooseDirectories:YES];
        }
        NSModalResponse resp = st->offscreen_mode ? NSModalResponseCancel : [panel runModal];
        ok = (resp == NSModalResponseOK);
        NSString *p = ok ? [[panel URL] path] : nil;
        ofui_sv_copy_to_buf(ofui_sv_from_cstr(p != nil ? [p UTF8String] : ""), out_path, cap);
    }
    return ok ? OFUI_OK : OFUI_ERR_NOT_SUPPORTED;
}

static ofui_status_t cocoa_dialog_colour(void *backend_data,
                                         uint8_t r,
                                         uint8_t g,
                                         uint8_t b,
                                         uint8_t *out_r,
                                         uint8_t *out_g,
                                         uint8_t *out_b) {
    ofui_cocoa_state_t *st = (ofui_cocoa_state_t *)backend_data;
    if (st == NULL || out_r == NULL || out_g == NULL || out_b == NULL) {
        return OFUI_ERR_INVALID_ARG;
    }
    @autoreleasepool {
        NSColorPanel *cp = [NSColorPanel sharedColorPanel];
        NSColor *initCol = [NSColor colorWithSRGBRed:(CGFloat)r / 255.0
                                               green:(CGFloat)g / 255.0
                                                blue:(CGFloat)b / 255.0
                                               alpha:1.0];
        [cp setColor:initCol];
        (void)(st->offscreen_mode ? nil : (([cp orderFront:nil]), cp));
        NSColor *chosen = [[cp color] colorUsingColorSpace:[NSColorSpace sRGBColorSpace]];
        *out_r = (uint8_t)([chosen redComponent] * 255.0);
        *out_g = (uint8_t)([chosen greenComponent] * 255.0);
        *out_b = (uint8_t)([chosen blueComponent] * 255.0);
    }
    return st->offscreen_mode ? OFUI_ERR_NOT_SUPPORTED : OFUI_OK;
}

static ofui_status_t cocoa_dialog_font(void *backend_data,
                                       const char *family,
                                       double size_pt,
                                       char *out_family,
                                       size_t cap,
                                       double *out_size_pt) {
    ofui_cocoa_state_t *st = (ofui_cocoa_state_t *)backend_data;
    if (st == NULL || out_family == NULL || cap == 0u || out_size_pt == NULL) {
        return OFUI_ERR_INVALID_ARG;
    }
    @autoreleasepool {
        NSFontManager *fm = [NSFontManager sharedFontManager];
        NSFont *f = [NSFont fontWithName:(family != NULL ? [NSString stringWithUTF8String:family] : @"Helvetica")
                                    size:(CGFloat)(size_pt > 0.0 ? size_pt : 12.0)];
        if (f == nil) {
            f = [NSFont systemFontOfSize:12.0];
        }
        [fm setSelectedFont:f isMultiple:NO];
        (void)(st->offscreen_mode ? nil : (([fm orderFrontFontPanel:nil]), fm));
        NSFont *sel = [fm selectedFont];
        ofui_sv_copy_to_buf(ofui_sv_from_cstr([[sel familyName] UTF8String]), out_family, cap);
        *out_size_pt = (double)[sel pointSize];
    }
    return st->offscreen_mode ? OFUI_ERR_NOT_SUPPORTED : OFUI_OK;
}

static ofui_status_t cocoa_clipboard_set(void *backend_data, const char *text) {
    if (backend_data == NULL || text == NULL) {
        return OFUI_ERR_INVALID_ARG;
    }
    @autoreleasepool {
        NSPasteboard *pb = [NSPasteboard generalPasteboard];
        [pb clearContents];
        [pb setString:[NSString stringWithUTF8String:text] forType:NSPasteboardTypeString];
    }
    return OFUI_OK;
}

static ofui_status_t cocoa_clipboard_get(void *backend_data, char *out_buf, size_t cap) {
    if (backend_data == NULL || out_buf == NULL || cap == 0u) {
        return OFUI_ERR_INVALID_ARG;
    }
    bool found = false;
    @autoreleasepool {
        NSPasteboard *pb = [NSPasteboard generalPasteboard];
        NSString *s = [pb stringForType:NSPasteboardTypeString];
        found = (s != nil);
        ofui_sv_copy_to_buf(ofui_sv_from_cstr(found ? [s UTF8String] : ""), out_buf, cap);
    }
    return found ? OFUI_OK : OFUI_ERR_NOT_SUPPORTED;
}

static void cocoa_audio_beep(void *backend_data) {
    ofui_cocoa_state_t *st = (ofui_cocoa_state_t *)backend_data;
    if (st != NULL) {
        (void)(st->offscreen_mode ? 0 : (NSBeep(), 1));
    }
}

static ofui_status_t cocoa_timer_stop(void *backend_data, int32_t timer_id) {
    ofui_cocoa_state_t *st = (ofui_cocoa_state_t *)backend_data;
    if (st == NULL) {
        return OFUI_ERR_INVALID_ARG;
    }
    @autoreleasepool {
        for (size_t i = 0u; i < OFUI_COCOA_MAX_TIMERS; i++) {
            if (st->timers[i] != NULL && st->timer_ids[i] == timer_id) {
                NSTimer *t = (__bridge_transfer NSTimer *)st->timers[i];
                [t invalidate];
                st->timers[i] = NULL;
                id tp = (__bridge_transfer id)st->timer_proxies[i];
                (void)tp;
                st->timer_proxies[i] = NULL;
                st->timer_ids[i] = 0;
                return OFUI_OK;
            }
        }
    }
    return OFUI_ERR_NOT_FOUND;
}

static ofui_status_t cocoa_timer_start(void *backend_data,
                                       int32_t timer_id,
                                       uint32_t interval_ms,
                                       ofui_timer_fire_fn on_fire,
                                       void *user_data) {
    ofui_cocoa_state_t *st = (ofui_cocoa_state_t *)backend_data;
    if (st == NULL || interval_ms == 0u) {
        return OFUI_ERR_INVALID_ARG;
    }
    (void)cocoa_timer_stop(st, timer_id);
    @autoreleasepool {
        for (size_t i = 0u; i < OFUI_COCOA_MAX_TIMERS; i++) {
            if (st->timers[i] == NULL) {
                OFUITimerProxy *proxy = [[OFUITimerProxy alloc] init];
                proxy.timerId = timer_id;
                proxy.onFire = on_fire;
                proxy.userData = user_data;
                NSTimer *t = [NSTimer scheduledTimerWithTimeInterval:(double)interval_ms / 1000.0
                                                              target:proxy
                                                            selector:@selector(onTimerTick:)
                                                            userInfo:nil
                                                             repeats:YES];
                st->timer_ids[i] = timer_id;
                st->timers[i] = (__bridge_retained void *)t;
                st->timer_proxies[i] = (__bridge_retained void *)proxy;
                return OFUI_OK;
            }
        }
    }
    return OFUI_ERR_STATE;
}

void ofui_cocoa_simulate_timer_fire(ofui_cocoa_state_t *st, int32_t timer_id) {
    if (st == NULL) {
        return;
    }
    @autoreleasepool {
        for (size_t i = 0u; i < OFUI_COCOA_MAX_TIMERS; i++) {
            if (st->timer_proxies[i] != NULL && st->timer_ids[i] == timer_id) {
                OFUITimerProxy *proxy = (__bridge OFUITimerProxy *)st->timer_proxies[i];
                [proxy onTimerTick:nil];
                return;
            }
        }
    }
}

static ofui_status_t cocoa_find_files(void *backend_data,
                                      const char *dir_path,
                                      const char *pattern,
                                      ofui_find_file_fn on_found,
                                      void *user_data) {
    if (backend_data == NULL || dir_path == NULL || pattern == NULL || on_found == NULL) {
        return OFUI_ERR_INVALID_ARG;
    }
    @autoreleasepool {
        NSString *nsDir = [NSString stringWithUTF8String:dir_path];
        NSString *nsPat = [NSString stringWithUTF8String:pattern];
        NSFileManager *fm = [NSFileManager defaultManager];
        NSArray<NSString *> *items = [fm contentsOfDirectoryAtPath:nsDir error:nil];
        if (items == nil) {
            return OFUI_ERR_NOT_FOUND;
        }
        NSPredicate *pred = [NSPredicate predicateWithFormat:@"SELF LIKE[c] %@", nsPat];
        for (NSString *name in items) {
            if ([pred evaluateWithObject:name]) {
                if (!on_found(user_data, dir_path, [name UTF8String])) {
                    break;
                }
            }
        }
    }
    return OFUI_OK;
}

static ofui_status_t cocoa_open_url(void *backend_data, const char *url) {
    ofui_cocoa_state_t *st = (ofui_cocoa_state_t *)backend_data;
    if (st == NULL || url == NULL || url[0] == '\0') {
        return OFUI_ERR_INVALID_ARG;
    }
    @autoreleasepool {
        NSURL *nsUrl = [NSURL URLWithString:[NSString stringWithUTF8String:url]];
        if (nsUrl != nil) {
            (void)(st->offscreen_mode ? YES : [[NSWorkspace sharedWorkspace] openURL:nsUrl]);
        }
    }
    return OFUI_OK;
}

static ofui_status_t cocoa_toolbar_attach(void *backend_data,
                                          uintptr_t win_handle,
                                          const void *toolbar_ptr,
                                          ofui_menu_click_fn on_click,
                                          void *user_data) {
    ofui_cocoa_state_t *st = (ofui_cocoa_state_t *)backend_data;
    const ofui_toolbar_t *tb = (const ofui_toolbar_t *)toolbar_ptr;
    if (st == NULL || tb == NULL) {
        return OFUI_ERR_INVALID_ARG;
    }
    int slot = find_cocoa_slot(st, win_handle);
    if (slot < 0) {
        return OFUI_ERR_NOT_FOUND;
    }
    @autoreleasepool {
        if (st->toolbar_proxies[slot] != NULL) {
            id old = (__bridge_transfer id)st->toolbar_proxies[slot];
            (void)old;
            st->toolbar_proxies[slot] = NULL;
        }
        NSWindow *win = (__bridge NSWindow *)st->windows[slot];
        OFUIMenuProxy *proxy = [[OFUIMenuProxy alloc] init];
        proxy.onClick = on_click;
        proxy.userData = user_data;
        CGFloat x = 6.0;
        for (size_t i = 0u; i < tb->count; i++) {
            const ofui_toolbar_btn_t *b = &tb->buttons[i];
            if (b->is_separator) {
                x += 8.0;
                continue;
            }
            NSButton *btn = [[NSButton alloc] initWithFrame:NSMakeRect(x, 4.0, 74.0, 24.0)];
            [btn setBezelStyle:NSBezelStyleRounded];
            [btn setTitle:[NSString stringWithUTF8String:b->label]];
            [btn setTag:(NSInteger)b->id];
            [btn setTarget:proxy];
            [btn setAction:@selector(onMenuAction:)];
            [btn setEnabled:b->enabled ? YES : NO];
            [[win contentView] addSubview:btn];
            x += 78.0;
        }
        NSBox *sep = [[NSBox alloc] initWithFrame:NSMakeRect(0.0, 31.0, [[win contentView] bounds].size.width, 1.0)];
        [sep setBoxType:NSBoxSeparator];
        [[win contentView] addSubview:sep];
        st->toolbar_proxies[slot] = (__bridge_retained void *)proxy;
    }
    return OFUI_OK;
}

void ofui_cocoa_simulate_toolbar_click(ofui_cocoa_state_t *st, uintptr_t win_handle, int32_t btn_id) {
    if (st == NULL) {
        return;
    }
    int slot = find_cocoa_slot(st, win_handle);
    if (slot < 0 || st->toolbar_proxies[slot] == NULL) {
        return;
    }
    @autoreleasepool {
        OFUIMenuProxy *proxy = (__bridge OFUIMenuProxy *)st->toolbar_proxies[slot];
        NSButton *fake = [[NSButton alloc] initWithFrame:NSMakeRect(0, 0, 10, 10)];
        [fake setTag:(NSInteger)btn_id];
        [proxy onMenuAction:fake];
    }
}

static ofui_status_t cocoa_statusbar_attach(void *backend_data,
                                            uintptr_t win_handle,
                                            size_t pane_count) {
    ofui_cocoa_state_t *st = (ofui_cocoa_state_t *)backend_data;
    if (st == NULL || pane_count == 0u) {
        return OFUI_ERR_INVALID_ARG;
    }
    int slot = find_cocoa_slot(st, win_handle);
    if (slot < 0) {
        return OFUI_ERR_NOT_FOUND;
    }
    size_t n = pane_count > 8u ? 8u : pane_count;
    @autoreleasepool {
        for (size_t p = 0u; p < st->status_pane_counts[slot]; p++) {
            NSView *old = (__bridge_transfer NSView *)st->status_panes[slot][p];
            [old removeFromSuperview];
            st->status_panes[slot][p] = NULL;
        }
        st->status_pane_counts[slot] = 0u;
        NSWindow *win = (__bridge NSWindow *)st->windows[slot];
        NSRect bounds = [[win contentView] bounds];
        CGFloat pw = bounds.size.width / (CGFloat)n;
        CGFloat sy = bounds.size.height - 22.0;
        for (size_t i = 0u; i < n; i++) {
            NSTextField *pane = [[NSTextField alloc] initWithFrame:NSMakeRect((CGFloat)i * pw, sy, pw, 22.0)];
            [pane setEditable:NO];
            [pane setBezeled:NO];
            [pane setBordered:YES];
            [pane setDrawsBackground:YES];
            [pane setBackgroundColor:[NSColor windowBackgroundColor]];
            [pane setTextColor:[NSColor secondaryLabelColor]];
            [pane setFont:[NSFont systemFontOfSize:11.0]];
            [pane setStringValue:(i == 0u ? @" Ready" : @"")];
            [[win contentView] addSubview:pane];
            st->status_panes[slot][i] = (__bridge_retained void *)pane;
        }
        st->status_pane_counts[slot] = n;
    }
    return OFUI_OK;
}

static ofui_status_t cocoa_statusbar_set_text(void *backend_data,
                                              uintptr_t win_handle,
                                              size_t pane_idx,
                                              const char *text) {
    ofui_cocoa_state_t *st = (ofui_cocoa_state_t *)backend_data;
    if (st == NULL || text == NULL) {
        return OFUI_ERR_INVALID_ARG;
    }
    int slot = find_cocoa_slot(st, win_handle);
    if (slot < 0 || pane_idx >= st->status_pane_counts[slot]) {
        return OFUI_ERR_NOT_FOUND;
    }
    @autoreleasepool {
        NSTextField *pane = (__bridge NSTextField *)st->status_panes[slot][pane_idx];
        [pane setStringValue:[NSString stringWithUTF8String:text]];
    }
    return OFUI_OK;
}

static ofui_status_t cocoa_menu_popup(void *backend_data,
                                      uintptr_t win_handle,
                                      const void *menu_bar_ptr,
                                      int32_t x,
                                      int32_t y,
                                      ofui_menu_click_fn on_click,
                                      void *user_data) {
    ofui_cocoa_state_t *st = (ofui_cocoa_state_t *)backend_data;
    const ofui_menu_bar_t *menu = (const ofui_menu_bar_t *)menu_bar_ptr;
    if (st == NULL || menu == NULL) {
        return OFUI_ERR_INVALID_ARG;
    }
    int slot = find_cocoa_slot(st, win_handle);
    if (slot < 0) {
        return OFUI_ERR_NOT_FOUND;
    }
    @autoreleasepool {
        NSWindow *win = (__bridge NSWindow *)st->windows[slot];
        OFUIMenuProxy *proxy = [[OFUIMenuProxy alloc] init];
        proxy.onClick = on_click;
        proxy.userData = user_data;
        NSMenu *pop = [[NSMenu alloc] initWithTitle:@"Popup"];
        for (size_t i = 0u; i < menu->count; i++) {
            const ofui_menu_item_t *it = &menu->items[i];
            if (it->is_separator) {
                [pop addItem:[NSMenuItem separatorItem]];
            } else {
                NSMenuItem *ni = [[NSMenuItem alloc]
                    initWithTitle:[NSString stringWithUTF8String:it->clean_label]
                           action:@selector(onMenuAction:)
                    keyEquivalent:@""];
                [ni setTag:(NSInteger)it->id];
                [ni setTarget:proxy];
                [pop addItem:ni];
            }
        }
        NSPoint pt = NSMakePoint((CGFloat)x, (CGFloat)y);
        (void)(st->offscreen_mode ? YES : [pop popUpMenuPositioningItem:nil atLocation:pt inView:[win contentView]]);
    }
    return OFUI_OK;
}

static ofui_status_t cocoa_table_set_data(void *backend_data,
                                          uintptr_t ctrl_handle,
                                          const char *const *headers,
                                          size_t col_count,
                                          const char *const *cells,
                                          size_t row_count) {
    if (backend_data == NULL || ctrl_handle == 0u || col_count == 0u) {
        return OFUI_ERR_INVALID_ARG;
    }
    @autoreleasepool {
        NSView *view = (__bridge NSView *)(void *)ctrl_handle;
        if (![view isKindOfClass:[NSScrollView class]]) {
            return OFUI_OK;
        }
        NSView *doc = [(NSScrollView *)view documentView];
        if (![doc isKindOfClass:[NSTableView class]] || [doc isKindOfClass:[NSOutlineView class]]) {
            return OFUI_OK;
        }
        NSTableView *tv = (NSTableView *)doc;
        while ([[tv tableColumns] count] > 0u) {
            [tv removeTableColumn:[[tv tableColumns] lastObject]];
        }
        for (size_t c = 0u; c < col_count; c++) {
            NSString *cid = [NSString stringWithFormat:@"c%zu", c];
            NSTableColumn *tc = [[NSTableColumn alloc] initWithIdentifier:cid];
            if (headers != NULL && headers[c] != NULL) {
                [[tc headerCell] setStringValue:[NSString stringWithUTF8String:headers[c]]];
            }
            [tv addTableColumn:tc];
        }
        OFUITableProxy *tp = [[OFUITableProxy alloc] init];
        OFUIControlProxy *cp = objc_getAssociatedObject(view, &kOfuiProxyAssocKey);
        if (cp != nil) {
            tp.ctrlId = cp.ctrlId;
            tp.callbacks = cp.callbacks;
        }
        tp.rows = [NSMutableArray arrayWithCapacity:row_count];
        for (size_t r = 0u; r < row_count; r++) {
            NSMutableArray<NSString *> *rowArr = [NSMutableArray arrayWithCapacity:col_count];
            for (size_t c = 0u; c < col_count; c++) {
                const char *val = (cells != NULL && cells[r * col_count + c] != NULL)
                                      ? cells[r * col_count + c]
                                      : "";
                [rowArr addObject:[NSString stringWithUTF8String:val]];
            }
            [tp.rows addObject:rowArr];
        }
        objc_setAssociatedObject(view, &kOfuiDataProxyAssocKey, tp,
                                 OBJC_ASSOCIATION_RETAIN_NONATOMIC);
        [tv setDataSource:tp];
        [tv setDelegate:tp];
        [tv reloadData];
    }
    return OFUI_OK;
}

static ofui_status_t cocoa_tree_set_data(void *backend_data,
                                         uintptr_t ctrl_handle,
                                         const void *tree_ptr) {
    const ofui_treeview_t *tree = (const ofui_treeview_t *)tree_ptr;
    if (backend_data == NULL || ctrl_handle == 0u || tree == NULL) {
        return OFUI_ERR_INVALID_ARG;
    }
    @autoreleasepool {
        NSView *view = (__bridge NSView *)(void *)ctrl_handle;
        if (![view isKindOfClass:[NSScrollView class]]) {
            return OFUI_OK;
        }
        NSView *doc = [(NSScrollView *)view documentView];
        if (![doc isKindOfClass:[NSOutlineView class]]) {
            return OFUI_OK;
        }
        NSOutlineView *ov = (NSOutlineView *)doc;
        if ([[ov tableColumns] count] == 0u) {
            NSTableColumn *tc = [[NSTableColumn alloc] initWithIdentifier:@"tree"];
            [ov addTableColumn:tc];
            [ov setOutlineTableColumn:tc];
        }
        OFUIOutlineProxy *op = [[OFUIOutlineProxy alloc] init];
        OFUIControlProxy *cp = objc_getAssociatedObject(view, &kOfuiProxyAssocKey);
        if (cp != nil) {
            op.ctrlId = cp.ctrlId;
            op.callbacks = cp.callbacks;
        }
        op.nodeIds = [NSMutableArray arrayWithCapacity:tree->count];
        op.parentIds = [NSMutableArray arrayWithCapacity:tree->count];
        op.labels = [NSMutableArray arrayWithCapacity:tree->count];
        for (size_t i = 0u; i < tree->count; i++) {
            [op.nodeIds addObject:@(tree->nodes[i].id)];
            [op.parentIds addObject:@(tree->nodes[i].parent_id)];
            [op.labels addObject:[NSString stringWithUTF8String:tree->nodes[i].label]];
        }
        objc_setAssociatedObject(view, &kOfuiDataProxyAssocKey, op,
                                 OBJC_ASSOCIATION_RETAIN_NONATOMIC);
        [ov setDataSource:op];
        [ov setDelegate:op];
        [ov reloadData];
    }
    return OFUI_OK;
}

void ofui_cocoa_simulate_r8_widget_event(uintptr_t ctrl_handle,
                                         int32_t ev_kind,
                                         double val,
                                         const char *text) {
    if (ctrl_handle == 0u) {
        return;
    }
    @autoreleasepool {
        NSView *view = (__bridge NSView *)(void *)ctrl_handle;
        OFUIControlProxy *cp = objc_getAssociatedObject(view, &kOfuiProxyAssocKey);
        if (ev_kind == 0 && [view isKindOfClass:[NSControl class]] && cp != nil) {
            [(NSControl *)view setDoubleValue:val];
            [cp onValueAction:view];
        } else if (ev_kind == 1 && [view isKindOfClass:[NSComboBox class]] && cp != nil) {
            NSNotification *n = [NSNotification notificationWithName:NSComboBoxSelectionDidChangeNotification
                                                              object:view];
            [cp comboBoxSelectionDidChange:n];
        } else if (ev_kind == 2 && [view isKindOfClass:[NSTabView class]] && cp != nil) {
            NSTabView *tv = (NSTabView *)view;
            if ([tv numberOfTabViewItems] > 0) {
                [cp tabView:tv didSelectTabViewItem:[tv tabViewItemAtIndex:0]];
            }
        } else if (ev_kind == 3 && [view isKindOfClass:[NSScrollView class]] && cp != nil) {
            NSView *doc = [(NSScrollView *)view documentView];
            if ([doc isKindOfClass:[NSTextView class]]) {
                NSTextView *tv = (NSTextView *)doc;
                [tv setString:[NSString stringWithUTF8String:(text != NULL ? text : "")]];
                NSNotification *n = [NSNotification notificationWithName:NSTextDidChangeNotification
                                                                  object:tv];
                [cp textDidChange:n];
            }
        } else if (ev_kind == 4 && [view isKindOfClass:[NSScrollView class]]) {
            OFUITableProxy *tp = objc_getAssociatedObject(view, &kOfuiDataProxyAssocKey);
            NSView *doc = [(NSScrollView *)view documentView];
            if ([tp isKindOfClass:[OFUITableProxy class]] && [doc isKindOfClass:[NSTableView class]]) {
                NSTableView *tv = (NSTableView *)doc;
                (void)[tp numberOfRowsInTableView:tv];
                NSTableColumn *col0 = [[tv tableColumns] firstObject];
                (void)[tp tableView:tv objectValueForTableColumn:col0 row:0];
                (void)[tp tableView:tv objectValueForTableColumn:col0 row:999];
                [tp tableView:tv setObjectValue:[NSString stringWithUTF8String:(text != NULL ? text : "v")]
                                 forTableColumn:col0 row:0];
                [tv selectRowIndexes:[NSIndexSet indexSetWithIndex:0u] byExtendingSelection:NO];
                NSNotification *n = [NSNotification notificationWithName:NSTableViewSelectionDidChangeNotification
                                                                  object:tv];
                [tp tableViewSelectionDidChange:n];
            }
        } else if (ev_kind == 5 && [view isKindOfClass:[NSScrollView class]]) {
            OFUIOutlineProxy *op = objc_getAssociatedObject(view, &kOfuiDataProxyAssocKey);
            NSView *doc = [(NSScrollView *)view documentView];
            if ([op isKindOfClass:[OFUIOutlineProxy class]] && [doc isKindOfClass:[NSOutlineView class]]) {
                NSOutlineView *ov = (NSOutlineView *)doc;
                (void)[op outlineView:ov numberOfChildrenOfItem:nil];
                id child0 = [op outlineView:ov child:0 ofItem:nil];
                (void)[op outlineView:ov isItemExpandable:child0];
                (void)[op outlineView:ov objectValueForTableColumn:nil byItem:child0];
                (void)[op outlineView:ov objectValueForTableColumn:nil byItem:@(9999)];
                [ov selectRowIndexes:[NSIndexSet indexSetWithIndex:0u] byExtendingSelection:NO];
                NSNotification *n = [NSNotification notificationWithName:NSOutlineViewSelectionDidChangeNotification
                                                                  object:ov];
                [op outlineViewSelectionDidChange:n];
            }
        }
    }
}

static ofui_status_t cocoa_canvas_draw_text(void *backend_data,
                                            uint8_t *rgba,
                                            int32_t width,
                                            int32_t height,
                                            int32_t x,
                                            int32_t y,
                                            const char *text,
                                            uint8_t r,
                                            uint8_t g,
                                            uint8_t b,
                                            int32_t scale) {
    if (backend_data == NULL || rgba == NULL || text == NULL || width <= 0 || height <= 0) {
        return OFUI_ERR_INVALID_ARG;
    }
    int32_t sc = scale > 1 ? scale : 1;
    @autoreleasepool {
        CGColorSpaceRef cs = CGColorSpaceCreateDeviceRGB();
        CGContextRef cg = CGBitmapContextCreate(rgba, (size_t)width, (size_t)height, 8u,
                                                (size_t)width * 4u, cs,
                                                kCGBitmapByteOrderDefault | kCGImageAlphaPremultipliedLast);
        if (cg != NULL) {
            CGContextSetShouldAntialias(cg, true);
            CGContextSetAllowsFontSmoothing(cg, true);
            NSGraphicsContext *nsg = [NSGraphicsContext graphicsContextWithCGContext:cg flipped:YES];
            [NSGraphicsContext saveGraphicsState];
            [NSGraphicsContext setCurrentContext:nsg];
            CGContextTranslateCTM(cg, 0.0, (CGFloat)height);
            CGContextScaleCTM(cg, 1.0, -1.0);
            NSColor *col = [NSColor colorWithSRGBRed:(CGFloat)r / 255.0
                                               green:(CGFloat)g / 255.0
                                                blue:(CGFloat)b / 255.0
                                               alpha:1.0];
            NSDictionary *attrs = @{
                NSFontAttributeName : [NSFont systemFontOfSize:11.0 * (CGFloat)sc],
                NSForegroundColorAttributeName : col
            };
            NSString *ns = [NSString stringWithUTF8String:text];
            [ns drawAtPoint:NSMakePoint((CGFloat)x, (CGFloat)y) withAttributes:attrs];
            [NSGraphicsContext restoreGraphicsState];
            CGContextRelease(cg);
        }
        CGColorSpaceRelease(cs);
    }
    return OFUI_OK;
}

static ofui_status_t cocoa_gl_render_offscreen(void *backend_data,
                                               int32_t width,
                                               int32_t height,
                                               ofui_pal_gl_paint_fn paint_cb,
                                               void *user_data,
                                               uint8_t *out_rgba) {
    if (backend_data == NULL || out_rgba == NULL || width <= 0 || height <= 0) {
        return OFUI_ERR_INVALID_ARG;
    }
    CGLPixelFormatAttribute attrs[] = {
        kCGLPFAColorSize, (CGLPixelFormatAttribute)24,
        kCGLPFADepthSize, (CGLPixelFormatAttribute)24,
        (CGLPixelFormatAttribute)0
    };
    CGLPixelFormatObj pix = NULL;
    GLint npix = 0;
    CGLChoosePixelFormat(attrs, &pix, &npix);
    CGLContextObj glctx = NULL;
    CGLCreateContext(pix, NULL, &glctx);
    CGLSetCurrentContext(glctx);

    GLuint fbo = 0u, color_rb = 0u, depth_rb = 0u;
    glGenFramebuffersEXT(1, &fbo);
    glBindFramebufferEXT(GL_FRAMEBUFFER_EXT, fbo);
    glGenRenderbuffersEXT(1, &color_rb);
    glBindRenderbufferEXT(GL_RENDERBUFFER_EXT, color_rb);
    glRenderbufferStorageEXT(GL_RENDERBUFFER_EXT, GL_RGBA8, (GLsizei)width, (GLsizei)height);
    glFramebufferRenderbufferEXT(GL_FRAMEBUFFER_EXT, GL_COLOR_ATTACHMENT0_EXT, GL_RENDERBUFFER_EXT,
                                 color_rb);
    glGenRenderbuffersEXT(1, &depth_rb);
    glBindRenderbufferEXT(GL_RENDERBUFFER_EXT, depth_rb);
    glRenderbufferStorageEXT(GL_RENDERBUFFER_EXT, GL_DEPTH_COMPONENT24, (GLsizei)width,
                             (GLsizei)height);
    glFramebufferRenderbufferEXT(GL_FRAMEBUFFER_EXT, GL_DEPTH_ATTACHMENT_EXT, GL_RENDERBUFFER_EXT,
                                 depth_rb);

    glViewport(0, 0, (GLsizei)width, (GLsizei)height);
    glClearColor(0.10f, 0.14f, 0.22f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    if (paint_cb != NULL) {
        paint_cb(width, height, user_data);
    }
    glFinish();
    glReadPixels(0, 0, (GLsizei)width, (GLsizei)height, GL_RGBA, GL_UNSIGNED_BYTE, out_rgba);
    /* Flip OpenGL bottom-to-top rows into top-to-bottom RGBA */
    size_t row_bytes = (size_t)width * 4u;
    for (int32_t y = 0; y < height / 2; y++) {
        uint8_t *top = out_rgba + (size_t)y * row_bytes;
        uint8_t *bot = out_rgba + (size_t)(height - 1 - y) * row_bytes;
        for (size_t x = 0u; x < row_bytes; x++) {
            uint8_t tmp = top[x];
            top[x] = bot[x];
            bot[x] = tmp;
        }
    }

    glBindFramebufferEXT(GL_FRAMEBUFFER_EXT, 0u);
    glDeleteRenderbuffersEXT(1, &depth_rb);
    glDeleteRenderbuffersEXT(1, &color_rb);
    glDeleteFramebuffersEXT(1, &fbo);
    CGLSetCurrentContext(NULL);
    CGLDestroyContext(glctx);
    CGLDestroyPixelFormat(pix);
    return OFUI_OK;
}

static ofui_status_t cocoa_win_set_state(void *backend_data, uintptr_t handle, int32_t state) {
    if (backend_data == NULL || handle == 0u) {
        return OFUI_ERR_INVALID_ARG;
    }
    ofui_cocoa_state_t *st = (ofui_cocoa_state_t *)backend_data;
    int slot = find_cocoa_slot(st, handle);
    if (slot < 0) {
        return OFUI_ERR_NOT_FOUND;
    }
    @autoreleasepool {
        NSWindow *win = (__bridge NSWindow *)st->windows[slot];
        if (state == OFUI_WIN_MINIMISE) {
            st->offscreen_mode ? (void)win : [win miniaturize:nil];
        } else if (state == OFUI_WIN_MAXIMISE || state == OFUI_WIN_SUPER_MAXIMISE) {
            st->offscreen_mode ? (void)win : [win zoom:nil];
        } else {
            st->offscreen_mode ? (void)win : [win deminiaturize:nil];
        }
    }
    return OFUI_OK;
}

static ofui_status_t cocoa_win_set_parent(void *backend_data,
                                          uintptr_t child_handle,
                                          uintptr_t parent_handle) {
    if (backend_data == NULL || child_handle == 0u || parent_handle == 0u) {
        return OFUI_ERR_INVALID_ARG;
    }
    ofui_cocoa_state_t *st = (ofui_cocoa_state_t *)backend_data;
    int cslot = find_cocoa_slot(st, child_handle);
    int pslot = find_cocoa_slot(st, parent_handle);
    if (cslot < 0 || pslot < 0) {
        return OFUI_ERR_NOT_FOUND;
    }
    @autoreleasepool {
        NSWindow *child = (__bridge NSWindow *)st->windows[cslot];
        NSWindow *parent = (__bridge NSWindow *)st->windows[pslot];
        st->offscreen_mode ? (void)child : [parent addChildWindow:child ordered:NSWindowAbove];
    }
    return OFUI_OK;
}

static ofui_status_t cocoa_ctrl_set_frame(void *backend_data,
                                          uintptr_t ctrl_handle,
                                          int32_t x,
                                          int32_t y,
                                          int32_t w,
                                          int32_t h) {
    if (backend_data == NULL || ctrl_handle == 0u) {
        return OFUI_ERR_INVALID_ARG;
    }
    @autoreleasepool {
        NSView *view = (__bridge NSView *)(void *)ctrl_handle;
        [view setFrame:NSMakeRect((CGFloat)x, (CGFloat)y, (CGFloat)w, (CGFloat)h)];
    }
    return OFUI_OK;
}

static void cocoa_ctrl_destroy(void *backend_data, uintptr_t ctrl_handle) {
    if (backend_data == NULL || ctrl_handle == 0u) {
        return;
    }
    @autoreleasepool {
        NSView *view = (__bridge_transfer NSView *)(void *)ctrl_handle;
        objc_setAssociatedObject(view, &kOfuiProxyAssocKey, nil, OBJC_ASSOCIATION_ASSIGN);
        objc_setAssociatedObject(view, &kOfuiDataProxyAssocKey, nil, OBJC_ASSOCIATION_ASSIGN);
        [view removeFromSuperview];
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
    pal.window_move = cocoa_win_move;
    pal.window_resize = cocoa_win_resize;
    pal.window_get_rect = cocoa_win_get_rect;
    pal.window_set_callbacks = cocoa_win_set_callbacks;
    pal.poll_events = cocoa_poll_events;
    pal.run_modal = cocoa_run_modal;
    pal.stop_modal = cocoa_stop_modal;
    pal.control_create = cocoa_ctrl_create;
    pal.control_set_text = cocoa_ctrl_set_text;
    pal.control_set_checked = cocoa_ctrl_set_checked;
    pal.control_set_enabled = cocoa_ctrl_set_enabled;
    pal.control_set_focus = cocoa_ctrl_set_focus;
    pal.control_set_style = cocoa_ctrl_set_style;
    pal.control_set_callbacks = cocoa_ctrl_set_callbacks;
    pal.control_create_box = cocoa_ctrl_create_box;
    pal.control_set_double = cocoa_ctrl_set_double;
    pal.control_add_item = cocoa_ctrl_add_item;
    pal.control_set_selection = cocoa_ctrl_set_selection;
    pal.menu_attach = cocoa_menu_attach;
    pal.canvas_attach = cocoa_canvas_attach;
    pal.canvas_invalidate = cocoa_canvas_invalidate;
    pal.image_load_file = cocoa_image_load_file;
    pal.image_save_file = cocoa_image_save_file;
    pal.dialog_msgbox = cocoa_dialog_msgbox;
    pal.dialog_file = cocoa_dialog_file;
    pal.dialog_colour = cocoa_dialog_colour;
    pal.dialog_font = cocoa_dialog_font;
    pal.clipboard_set = cocoa_clipboard_set;
    pal.clipboard_get = cocoa_clipboard_get;
    pal.audio_beep = cocoa_audio_beep;
    pal.timer_start = cocoa_timer_start;
    pal.timer_stop = cocoa_timer_stop;
    pal.find_files = cocoa_find_files;
    pal.open_url = cocoa_open_url;
    pal.toolbar_attach = cocoa_toolbar_attach;
    pal.statusbar_attach = cocoa_statusbar_attach;
    pal.statusbar_set_text = cocoa_statusbar_set_text;
    pal.menu_popup = cocoa_menu_popup;
    pal.table_set_data = cocoa_table_set_data;
    pal.tree_set_data = cocoa_tree_set_data;
    pal.canvas_draw_text = cocoa_canvas_draw_text;
    pal.gl_render_offscreen = cocoa_gl_render_offscreen;
    pal.window_set_state = cocoa_win_set_state;
    pal.window_set_parent = cocoa_win_set_parent;
    pal.control_set_frame = cocoa_ctrl_set_frame;
    pal.control_destroy = cocoa_ctrl_destroy;
    return pal;
}

size_t ofui_cocoa_build_nsmenu(const ofui_menu_bar_t *menu) {
    if (menu == NULL) {
        return 0u;
    }
    @autoreleasepool {
        NSMenu *root = [[NSMenu alloc] initWithTitle:@"MainMenu"];
        for (size_t i = 0u; i < menu->count; i++) {
            const ofui_menu_item_t *it = &menu->items[i];
            if (it->is_separator) {
                [root addItem:[NSMenuItem separatorItem]];
            } else {
                NSString *title = [NSString stringWithUTF8String:it->clean_label];
                NSString *keyEq = it->accel[0] != '\0' ? [NSString stringWithUTF8String:it->accel] : @"";
                NSMenuItem *nsItem = [[NSMenuItem alloc] initWithTitle:title
                                                                action:nil
                                                         keyEquivalent:keyEq];
                [nsItem setEnabled:it->enabled ? YES : NO];
                [nsItem setState:it->checked ? NSControlStateValueOn : NSControlStateValueOff];
                [root addItem:nsItem];
            }
        }
        return (size_t)[root numberOfItems];
    }
}

bool ofui_cocoa_services_probe(const char *clip_text, char *clip_out, size_t clip_cap) {
    if (clip_text == NULL || clip_out == NULL || clip_cap == 0u) {
        return false;
    }
    @autoreleasepool {
        NSAlert *alert = [[NSAlert alloc] init];
        [alert setMessageText:@"Probe"];
        NSOpenPanel *op = [NSOpenPanel openPanel];
        [op setCanChooseFiles:YES];
        NSSavePanel *sp = [NSSavePanel savePanel];
        [sp setCanCreateDirectories:YES];
        NSPasteboard *pb = [NSPasteboard pasteboardWithUniqueName];
        [pb clearContents];
        [pb setString:[NSString stringWithUTF8String:clip_text] forType:NSPasteboardTypeString];
        NSString *got = [pb stringForType:NSPasteboardTypeString];
        const char *utf8 = got != nil ? [got UTF8String] : "";
        ofui_sv_copy_to_buf(ofui_sv_from_cstr(utf8), clip_out, clip_cap);
        [pb releaseGlobally];
    }
    return true;
}

bool ofui_cocoa_cgbitmap_probe(const ofui_canvas_t *canvas) {
    if (canvas == NULL) {
        return false;
    }
    CGColorSpaceRef cs = CGColorSpaceCreateDeviceRGB();
    CGContextRef cg = CGBitmapContextCreate(canvas->rgba, (size_t)canvas->width,
                                            (size_t)canvas->height, 8u, (size_t)canvas->width * 4u,
                                            cs, (CGBitmapInfo)kCGImageAlphaPremultipliedLast);
    CGImageRef img = CGBitmapContextCreateImage(cg);
    bool ok = (img != NULL);
    CGImageRelease(img);
    CGContextRelease(cg);
    CGColorSpaceRelease(cs);
    return ok;
}

bool ofui_cocoa_gl_probe(int32_t width, int32_t height) {
    if (width <= 0 || height <= 0) {
        return false;
    }
    CGLPixelFormatAttribute attrs[] = {
        kCGLPFAColorSize, (CGLPixelFormatAttribute)24,
        kCGLPFADepthSize, (CGLPixelFormatAttribute)24,
        (CGLPixelFormatAttribute)0
    };
    CGLPixelFormatObj pix = NULL;
    GLint npix = 0;
    CGLChoosePixelFormat(attrs, &pix, &npix);
    CGLContextObj glctx = NULL;
    CGLCreateContext(pix, NULL, &glctx);
    CGLSetCurrentContext(glctx);
    const GLubyte *vendor = glGetString(GL_VENDOR);
    bool ok = (vendor != NULL);
    CGLSetCurrentContext(NULL);
    CGLDestroyContext(glctx);
    CGLDestroyPixelFormat(pix);
    return ok;
}

bool ofui_cocoa_pdf_probe(const ofui_metafile_t *mf) {
    if (mf == NULL) {
        return false;
    }
    CFMutableDataRef data = CFDataCreateMutable(kCFAllocatorDefault, 0);
    CGDataConsumerRef consumer = CGDataConsumerCreateWithCFData(data);
    CGRect media = CGRectMake(0.0, 0.0, (CGFloat)mf->width, (CGFloat)mf->height);
    CGContextRef pdf = CGPDFContextCreate(consumer, &media, NULL);
    CGPDFContextBeginPage(pdf, NULL);
    for (size_t i = 0u; i < mf->count; i++) {
        const ofui_mf_op_t *op = &mf->ops[i];
        CGContextSetRGBStrokeColor(pdf, op->color.r / 255.0, op->color.g / 255.0,
                                   op->color.b / 255.0, 1.0);
        if (op->kind == OFUI_MF_LINE) {
            CGContextMoveToPoint(pdf, (CGFloat)op->x0, (CGFloat)op->y0);
            CGContextAddLineToPoint(pdf, (CGFloat)op->x1, (CGFloat)op->y1);
            CGContextStrokePath(pdf);
        } else if (op->kind == OFUI_MF_RECT || op->kind == OFUI_MF_FILL_RECT) {
            CGContextStrokeRect(pdf, CGRectMake((CGFloat)op->x0, (CGFloat)op->y0,
                                                (CGFloat)op->x1, (CGFloat)op->y1));
        }
    }
    CGPDFContextEndPage(pdf);
    CGPDFContextClose(pdf);
    bool ok = (CFDataGetLength(data) > 8 &&
               memcmp(CFDataGetBytePtr(data), "%PDF-", 5u) == 0);
    CGContextRelease(pdf);
    CGDataConsumerRelease(consumer);
    CFRelease(data);
    return ok;
}
