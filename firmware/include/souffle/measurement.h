/**
 * @file measurement.h
 * @brief Une mesure complète d'un capteur Souffle, prête à être envoyée.
 */
#ifndef SOUFFLE_MEASUREMENT_H
#define SOUFFLE_MEASUREMENT_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/** Longueur maximale d'un identifiant de station (sans le '\0'). */
#define SOUFFLE_STATION_ID_MAX 31

typedef struct {
    char     station_id[SOUFFLE_STATION_ID_MAX + 1]; /**< ex. "GRE-001" */
    uint32_t timestamp;   /**< secondes depuis l'époque Unix (UTC) */
    float    pm1;         /**< µg/m³ */
    float    pm25;        /**< µg/m³ */
    float    pm10;        /**< µg/m³ */
    float    temperature; /**< °C */
    float    humidity;    /**< % d'humidité relative */
    uint8_t  battery;     /**< % de batterie, 0 à 100 */
} souffle_measurement_t;

/**
 * Initialise une mesure vide pour une station.
 * @return false si l'identifiant est vide ou trop long.
 */
bool souffle_measurement_init(souffle_measurement_t *m, const char *station_id,
                              uint32_t timestamp);

#ifdef __cplusplus
}
#endif

#endif /* SOUFFLE_MEASUREMENT_H */
