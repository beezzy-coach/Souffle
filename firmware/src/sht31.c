#include "souffle/sht31.h"

#include <stddef.h>

uint8_t sht31_crc8(const uint8_t data[2])
{
    uint8_t crc = 0xFF;
    for (int i = 0; i < 2; i++) {
        crc = (uint8_t)(crc ^ data[i]);
        for (int bit = 0; bit < 8; bit++) {
            crc = (uint8_t)((crc & 0x80) ? ((crc << 1) ^ 0x31) : (crc << 1));
        }
    }
    return crc;
}

bool sht31_parse(const uint8_t raw[SHT31_READING_LEN], sht31_data_t *out)
{
    if (raw == NULL || out == NULL) {
        return false;
    }
    if (sht31_crc8(&raw[0]) != raw[2] || sht31_crc8(&raw[3]) != raw[5]) {
        return false;
    }

    uint16_t raw_t  = (uint16_t)((raw[0] << 8) | raw[1]);
    uint16_t raw_rh = (uint16_t)((raw[3] << 8) | raw[4]);

    /* Formules de conversion de la fiche technique, §4.13. */
    out->temperature = -45.0f + 175.0f * (float)raw_t / 65535.0f;
    float rh = 100.0f * (float)raw_rh / 65535.0f;
    out->humidity = rh > 100.0f ? 100.0f : rh;
    return true;
}
