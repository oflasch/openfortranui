#import <Cocoa/Cocoa.h>

#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "ofui_qa_capture.h"

ofui_status_t ofui_qa_cocoa_capture_window(const ofui_cocoa_state_t *st,
                                           uintptr_t win_handle,
                                           uint8_t **out_rgba,
                                           int32_t *out_w,
                                           int32_t *out_h) {
    if (st == NULL || win_handle == 0u || out_rgba == NULL || out_w == NULL || out_h == NULL) {
        return OFUI_ERR_INVALID_ARG;
    }
    *out_rgba = NULL;
    *out_w = 0;
    *out_h = 0;

    int slot = -1;
    for (int i = 0; i < (int)OFUI_PAL_MAX_WINDOWS; i++) {
        if ((uintptr_t)st->windows[i] == win_handle) {
            slot = i;
            break;
        }
    }
    if (slot < 0) {
        return OFUI_ERR_NOT_FOUND;
    }

    @autoreleasepool {
        NSWindow *win = (__bridge NSWindow *)st->windows[slot];
        NSView *cv = [win contentView];
        if (cv == nil) {
            return OFUI_ERR_BACKEND;
        }
        [cv layoutSubtreeIfNeeded];
        NSRect bounds = [cv bounds];
        int32_t w = (int32_t)lround(bounds.size.width);
        int32_t h = (int32_t)lround(bounds.size.height);
        if (w <= 0 || h <= 0) {
            return OFUI_ERR_STATE;
        }

        NSBitmapImageRep *rep = [cv bitmapImageRepForCachingDisplayInRect:bounds];
        if (rep == nil) {
            return OFUI_ERR_BACKEND;
        }
        [cv cacheDisplayInRect:bounds toBitmapImageRep:rep];
        CGImageRef cgImg = [rep CGImage];
        if (cgImg == NULL) {
            return OFUI_ERR_BACKEND;
        }

        size_t bytes = (size_t)w * (size_t)h * 4u;
        uint8_t *rgba = (uint8_t *)calloc(1u, bytes);
        if (rgba == NULL) {
            return OFUI_ERR_OUT_OF_MEMORY;
        }

        CGColorSpaceRef cs = CGColorSpaceCreateDeviceRGB();
        CGContextRef ctx = CGBitmapContextCreate(
            rgba, (size_t)w, (size_t)h, 8u, (size_t)w * 4u, cs,
            (CGBitmapInfo)(kCGImageAlphaPremultipliedLast | kCGBitmapByteOrder32Big));
        CGColorSpaceRelease(cs);
        if (ctx == NULL) {
            free(rgba);
            return OFUI_ERR_BACKEND;
        }

        CGContextSetRGBFillColor(ctx, 1.0, 1.0, 1.0, 1.0);
        CGContextFillRect(ctx, CGRectMake(0.0, 0.0, (CGFloat)w, (CGFloat)h));
        CGContextSetInterpolationQuality(ctx, kCGInterpolationHigh);
        CGContextDrawImage(ctx, CGRectMake(0.0, 0.0, (CGFloat)w, (CGFloat)h), cgImg);
        CGContextRelease(ctx);

        *out_rgba = rgba;
        *out_w = w;
        *out_h = h;
    }

    return OFUI_OK;
}

ofui_status_t ofui_qa_cocoa_get_ctrl_frame(uintptr_t ctrl_handle,
                                           int32_t *out_x,
                                           int32_t *out_y,
                                           int32_t *out_w,
                                           int32_t *out_h) {
    if (ctrl_handle == 0u || out_x == NULL || out_y == NULL || out_w == NULL || out_h == NULL) {
        return OFUI_ERR_INVALID_ARG;
    }
    @autoreleasepool {
        NSView *view = (__bridge NSView *)(void *)ctrl_handle;
        NSRect f = [view frame];
        *out_x = (int32_t)lround(f.origin.x);
        *out_y = (int32_t)lround(f.origin.y);
        *out_w = (int32_t)lround(f.size.width);
        *out_h = (int32_t)lround(f.size.height);
    }
    return OFUI_OK;
}
