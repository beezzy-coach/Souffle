#include "souffle/payload.h"

#include <stdio.h>

int souffle_payload_encode(const souffle_measurement_t *m, char *buf, size_t size)
{
    if (m == NULL || buf == NULL || size == 0) {
        return -1;
    }
    int n = snprintf(buf, size,
                     SOUFFLE_PAYLOAD_PREFIX
                     " id=%s ts=%lu pm1=%.1f pm25=%.1f pm10=%.1f t=%.1f rh=%.1f bat=%u\n",
                     m->station_id, (unsigned long)m->timestamp, (double)m->pm1,
                     (double)m->pm25, (double)m->pm10, (double)m->temperature,
                     (double)m->humidity, (unsigned)m->battery);
    if (n < 0 || (size_t)n >= size) {
        return -1;
    }
    return n;
}
