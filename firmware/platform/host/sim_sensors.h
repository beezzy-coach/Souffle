/**
 * @file sim_sensors.h
 * @brief Faux capteurs pour le build « hôte » : ils fabriquent les mêmes octets
 *        que les vrais PMS5003 et SHT31, pour que le firmware soit testé de bout en bout
 *        sans aucune carte électronique.
 */
#ifndef SOUFFLE_SIM_SENSORS_H
#define SOUFFLE_SIM_SENSORS_H

#include <stdint.h>

#include "souffle/pms5003.h"
#include "souffle/sht31.h"

/** Profil d'une station simulée. */
typedef struct {
    float base_pm25;    /**< niveau de fond, µg/m³ */
    float traffic;      /**< 0 = parc, 1 = grand axe : amplitude des pics de 8 h et 18 h */
    unsigned seed;      /**< graine du bruit aléatoire, propre à chaque station */
} sim_profile_t;

/** Concentration PM2.5 « vraie » simulée à une heure donnée (0–24, décimale). */
float sim_pm25_at(const sim_profile_t *p, float hour_of_day);

/** Fabrique une trame PMS5003 valide de 32 octets. */
void sim_make_pms5003_frame(uint16_t pm1, uint16_t pm25, uint16_t pm10,
                            uint8_t frame[PMS5003_FRAME_LEN]);

/** Fabrique une lecture SHT31 valide de 6 octets. */
void sim_make_sht31_reading(float temperature, float humidity,
                            uint8_t raw[SHT31_READING_LEN]);

#endif /* SOUFFLE_SIM_SENSORS_H */
