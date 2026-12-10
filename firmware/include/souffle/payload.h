/**
 * @file payload.h
 * @brief Format d'échange capteur → passerelle (« protocole ligne » Souffle v1).
 *
 * Une mesure = une ligne de texte ASCII, terminée par '\n' :
 *
 *   SOUFFLE/1 id=GRE-001 ts=1765360800 pm1=4.0 pm25=7.5 pm10=12.0 t=8.4 rh=71.0 bat=92
 *
 * Les champs sont séparés par un espace, dans cet ordre. Les décimales
 * utilisent le point. Voir la page « Architecture » du wiki, §Protocole.
 */
#ifndef SOUFFLE_PAYLOAD_H
#define SOUFFLE_PAYLOAD_H

#include <stddef.h>

#include "souffle/measurement.h"

#ifdef __cplusplus
extern "C" {
#endif

#define SOUFFLE_PAYLOAD_PREFIX "SOUFFLE/1"
#define SOUFFLE_PAYLOAD_MAX    160

/**
 * Écrit la mesure au format ligne dans buf.
 * @return nombre de caractères écrits (sans le '\0'), ou -1 si buf est trop petit.
 */
int souffle_payload_encode(const souffle_measurement_t *m, char *buf, size_t size);

#ifdef __cplusplus
}
#endif

#endif /* SOUFFLE_PAYLOAD_H */
