#include "sim_sensors.h"

#include <math.h>
#include <stdlib.h>

static float gaussian_peak(float hour, float center, float width)
{
    float d = (hour - center) / width;
    return expf(-d * d);
}

float sim_pm25_at(const sim_profile_t *p, float hour_of_day)
{
    /* Pics de circulation à 8 h et 18 h, un peu de chauffage le soir. */
    float traffic = 18.0f * p->traffic *
                    (gaussian_peak(hour_of_day, 8.0f, 1.5f) + gaussian_peak(hour_of_day, 18.0f, 2.0f));
    float heating = 6.0f * gaussian_peak(hour_of_day, 21.0f, 2.5f);
    float noise = ((float)rand() / (float)RAND_MAX - 0.5f) * 4.0f;
    float value = p->base_pm25 + traffic + heating + noise;
    return value < 0.0f ? 0.0f : value;
}

static void write_u16_be(uint8_t *p, uint16_t v)
{
    p[0] = (uint8_t)(v >> 8);
    p[1] = (uint8_t)(v & 0xFF);
}

void sim_make_pms5003_frame(uint16_t pm1, uint16_t pm25, uint16_t pm10,
                            uint8_t frame[PMS5003_FRAME_LEN])
{
    for (int i = 0; i < PMS5003_FRAME_LEN; i++) {
        frame[i] = 0;
    }
    frame[0] = PMS5003_START_1;
    frame[1] = PMS5003_START_2;
    write_u16_be(&frame[2], 28);
    /* CF=1 et atmosphériques identiques en simulation. */
    write_u16_be(&frame[4], pm1);
    write_u16_be(&frame[6], pm25);
    write_u16_be(&frame[8], pm10);
    write_u16_be(&frame[10], pm1);
    write_u16_be(&frame[12], pm25);
    write_u16_be(&frame[14], pm10);
    write_u16_be(&frame[16], (uint16_t)(pm25 * 120u)); /* ordre de grandeur réaliste */
    write_u16_be(&frame[30], pms5003_checksum(frame));
}

void sim_make_sht31_reading(float temperature, float humidity, uint8_t raw[SHT31_READING_LEN])
{
    uint16_t t  = (uint16_t)lroundf((temperature + 45.0f) * 65535.0f / 175.0f);
    uint16_t rh = (uint16_t)lroundf(humidity * 65535.0f / 100.0f);
    raw[0] = (uint8_t)(t >> 8);
    raw[1] = (uint8_t)(t & 0xFF);
    raw[2] = sht31_crc8(&raw[0]);
    raw[3] = (uint8_t)(rh >> 8);
    raw[4] = (uint8_t)(rh & 0xFF);
    raw[5] = sht31_crc8(&raw[3]);
}
