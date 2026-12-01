#include <mach-o/dyld.h>
#include <dispatch/dispatch.h>
#include <os/log.h>
#include <stdbool.h>
#include <stdint.h>
#include <unistd.h>
#include "offsets.h"

static bool plausible(float v) { return v > 0.01f && v < 4.0f; }

static float *slot(uintptr_t base, int s, int m) {
    return (float *)(base + RADIUS_OFF + (uintptr_t)s * STYLE_STRIDE + (uintptr_t)m * 4);
}

static void scale_all(uintptr_t base) {
    int n = 0;
    for (int s = 0; s < NUM_STYLES; s++) {
        for (int m = 0; m < NUM_MOVES; m++) {
            float *p = slot(base, s, m);
            float v = *p;
            if (!plausible(v)) continue;
            *p = v * MULT;
            n++;
            os_log(OS_LOG_DEFAULT, "[hitbox] style %d move %d: %f -> %f", s, m, v, v * MULT);
        }
    }
    os_log(OS_LOG_DEFAULT, "[hitbox] scaled %d entries", n);
}

static void worker(void) {
    uintptr_t base = (uintptr_t)_dyld_get_image_header(0);
    for (int i = 0; i < 180; i++) {
        sleep(1);
        int found = 0;
        for (int s = 0; s < 4; s++)
            for (int m = 0; m < NUM_MOVES; m++)
                if (plausible(*slot(base, s, m))) found++;
        if (found >= 3) {
            sleep(5);
            scale_all(base);
            return;
        }
    }
    os_log(OS_LOG_DEFAULT, "[hitbox] timeout");
}

__attribute__((constructor))
static void hitbox_init(void) {
    dispatch_async(dispatch_get_global_queue(QOS_CLASS_BACKGROUND, 0), ^{ worker(); });
}
