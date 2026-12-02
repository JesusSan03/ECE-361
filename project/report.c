#include "report.h"
#include <inttypes.h>
#include <math.h>

/* We walk the tree from the oldest reading to the newest reading.
 * Each reading is compared with the one right before it. */
typedef struct {
    FILE *out;
    time_t start;
    float previous_humidity;
    float threshold;
    int has_previous;
    size_t anomalies;
} report_context_t;

static void report_reading(const record_t *record, void *user) {
    report_context_t *ctx = user;
    float current = record->reading.humidity;
    if (ctx->has_previous) {
        float change = current - ctx->previous_humidity;
        /* Both a jump up and a drop down can count as an anomaly. */
        if (fabsf(change) > ctx->threshold) {
            uintmax_t tick = (uintmax_t)record->reading.timestamp - (uintmax_t)ctx->start;
            fprintf(ctx->out, "tick=%" PRIuMAX " temp=%.1f rh=%.1f change=%+.1f\n",
                    tick, record->reading.temp_c, current, change);
            ++ctx->anomalies;
        }
    } else {
        /* Tick zero is never an anomaly because nothing came before it. */
        ctx->start = record->reading.timestamp;
        ctx->has_previous = 1;
    }
    ctx->previous_humidity = current;
}

int report_print(FILE *out, const store_t *store, float threshold) {
    if (!out || !store || !isfinite(threshold) || threshold < 0.0f) return -1;
    report_context_t ctx = {0};
    ctx.out = out;
    ctx.threshold = threshold;
    store_walk(store, report_reading, &ctx);
    if (ctx.anomalies == 0) fputs("No humidity anomalies.\n", out);
    return ferror(out) ? -1 : 0;
}
