/**
 * @file sht31.h
 * @brief Décodage des mesures du capteur de température et d'humidité Sensirion SHT31 (I2C).
 *
 * Une lecture renvoie 6 octets :
 *   T (MSB) | T (LSB) | CRC-8 de T | HR (MSB) | HR (LSB) | CRC-8 de HR
 *
 * CRC-8 : polynôme 0x31, valeur initiale 0xFF (fiche technique Sensirion, §4.12).
 */
#ifndef SOUFFLE_SHT31_H
#define SOUFFLE_SHT31_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define SHT31_READING_LEN 6

typedef struct {
    float temperature; /**< °C */
    float humidity;    /**< % HR, borné entre 0 et 100 */
} sht31_data_t;

/** CRC-8 Sensirion sur deux octets. sht31_crc8({0xBE, 0xEF}) == 0x92. */
uint8_t sht31_crc8(const uint8_t data[2]);

/**
 * Décode une lecture de 6 octets.
 * @return false si un pointeur est nul ou si un CRC est faux.
 */
bool sht31_parse(const uint8_t raw[SHT31_READING_LEN], sht31_data_t *out);

#ifdef __cplusplus
}
#endif

#endif /* SOUFFLE_SHT31_H */
