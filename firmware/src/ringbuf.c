#include "souffle/ringbuf.h"

#include <string.h>

void souffle_ringbuf_init(souffle_ringbuf_t *rb)
{
    memset(rb, 0, sizeof(*rb));
}

void souffle_ringbuf_push(souffle_ringbuf_t *rb, const souffle_measurement_t *m)
{
    rb->items[rb->head] = *m;
    rb->head = (rb->head + 1) % SOUFFLE_RINGBUF_CAPACITY;
    if (rb->count < SOUFFLE_RINGBUF_CAPACITY) {
        rb->count++;
    } else {
        rb->dropped++; /* la plus ancienne vient d'être écrasée */
    }
}

bool souffle_ringbuf_pop(souffle_ringbuf_t *rb, souffle_measurement_t *out)
{
    if (rb->count == 0) {
        return false;
    }
    size_t tail = (rb->head + SOUFFLE_RINGBUF_CAPACITY - rb->count) % SOUFFLE_RINGBUF_CAPACITY;
    *out = rb->items[tail];
    rb->count--;
    return true;
}

size_t souffle_ringbuf_count(const souffle_ringbuf_t *rb)
{
    return rb->count;
}

bool souffle_ringbuf_is_full(const souffle_ringbuf_t *rb)
{
    return rb->count == SOUFFLE_RINGBUF_CAPACITY;
}
