/**
 * @file pms5003.h
 * @brief Décodage des trames du capteur de particules Plantower PMS5003.
 *
 * Le capteur envoie toutes les secondes, sur sa liaison série (9600 bauds),
 * une trame de 32 octets :
 *
 *   0x42 0x4D | longueur (2) | 13 valeurs de 16 bits | somme de contrôle (2)
 *
 * Toutes les valeurs sont en big-endian. Voir la page « Matériel » du wiki.
 */
#ifndef SOUFFLE_PMS5003_H
#define SOUFFLE_PMS5003_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define PMS5003_FRAME_LEN 32
#define PMS5003_START_1   0x42
#define PMS5003_START_2   0x4D

typedef enum {
    PMS5003_OK = 0,
    PMS5003_ERR_NULL,       /**< pointeur nul */
    PMS5003_ERR_LENGTH,     /**< moins de 32 octets, ou longueur annoncée != 28 */
    PMS5003_ERR_HEADER,     /**< ne commence pas par 0x42 0x4D */
    PMS5003_ERR_CHECKSUM    /**< somme de contrôle fausse */
} pms5003_status_t;

typedef struct {
    /* Concentrations « atmosphériques » (µg/m³), celles qu'on publie. */
    uint16_t pm1_atm;
    uint16_t pm25_atm;
    uint16_t pm10_atm;
    /* Concentrations « CF=1 » (étalonnage usine), utiles pour la recherche. */
    uint16_t pm1_cf1;
    uint16_t pm25_cf1;
    uint16_t pm10_cf1;
    /* Nombre de particules > 0,3 µm dans 0,1 L d'air. */
    uint16_t particles_03um;
} pms5003_data_t;

/**
 * Décode une trame complète de 32 octets.
 * @param frame trame reçue (doit commencer par 0x42 0x4D)
 * @param len   nombre d'octets disponibles dans frame
 * @param out   résultat, rempli seulement si PMS5003_OK
 */
pms5003_status_t pms5003_parse(const uint8_t *frame, size_t len, pms5003_data_t *out);

/** Somme de tous les octets de la trame sauf les deux derniers. */
uint16_t pms5003_checksum(const uint8_t *frame);

/**
 * Cherche le début d'une trame (0x42 0x4D) dans un flux d'octets.
 * @return l'index du premier 0x42 suivi de 0x4D, ou -1 s'il n'y en a pas.
 *
 * TODO: À implémenter par le développeur (SOU-006)
 */
long pms5003_find_frame(const uint8_t *buffer, size_t len);

#ifdef __cplusplus
}
#endif

#endif /* SOUFFLE_PMS5003_H */
