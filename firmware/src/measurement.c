#include "souffle/measurement.h"

#include <string.h>

bool souffle_measurement_init(souffle_measurement_t *m, const char *station_id,
                              uint32_t timestamp)
{
    if (m == NULL || station_id == NULL) {
        return false;
    }
    size_t len = strlen(station_id);
    if (len == 0 || len > SOUFFLE_STATION_ID_MAX) {
        return false;
    }
    memset(m, 0, sizeof(*m));
    memcpy(m->station_id, station_id, len + 1);
    m->timestamp = timestamp;
    return true;
}
