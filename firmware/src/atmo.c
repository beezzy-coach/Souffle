#include "souffle/atmo.h"

/* Bornes hautes (incluses) des classes 1 à 5, en µg/m³. Au-delà : classe 6. */
static const float PM25_THRESHOLDS[5] = {10.0f, 20.0f, 25.0f, 50.0f, 75.0f};

static atmo_level_t level_from_thresholds(float value, const float thresholds[5])
{
    if (value < 0.0f) {
        return ATMO_UNKNOWN;
    }
    for (int i = 0; i < 5; i++) {
        if (value <= thresholds[i]) {
            return (atmo_level_t)(i + 1);
        }
    }
    return ATMO_EXTREMELY_POOR;
}

atmo_level_t atmo_from_pm25(float pm25)
{
    return level_from_thresholds(pm25, PM25_THRESHOLDS);
}

atmo_level_t atmo_from_pm10(float pm10)
{
    // TODO: À implémenter par le développeur (SOU-001)
    // Seuils PM10 : 20, 40, 50, 100, 150 µg/m³ (voir atmo.h).
    (void)pm10;
    return ATMO_UNKNOWN;
}

atmo_level_t atmo_index(float pm25, float pm10)
{
    atmo_level_t a = atmo_from_pm25(pm25);
    atmo_level_t b = atmo_from_pm10(pm10);
    return a > b ? a : b;
}

const char *atmo_label(atmo_level_t level)
{
    switch (level) {
    case ATMO_GOOD:           return "Bon";
    case ATMO_FAIR:           return "Moyen";
    case ATMO_DEGRADED:       return "Dégradé";
    case ATMO_POOR:           return "Mauvais";
    case ATMO_VERY_POOR:      return "Très mauvais";
    case ATMO_EXTREMELY_POOR: return "Extrêmement mauvais";
    case ATMO_UNKNOWN:
    default:                  return "Inconnu";
    }
}
