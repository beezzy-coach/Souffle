/**
 * @file ringbuf.h
 * @brief File circulaire de mesures, pour ne rien perdre quand le Wi-Fi tombe.
 *
 * Taille fixe, aucune allocation dynamique (règle R-05). Quand la file est
 * pleine, la mesure la plus ancienne est écrasée.
 */
#ifndef SOUFFLE_RINGBUF_H
#define SOUFFLE_RINGBUF_H

#include <stdbool.h>
#include <stddef.h>

#include "souffle/measurement.h"

#ifdef __cplusplus
extern "C" {
#endif

/** 288 mesures = 24 h à raison d'une mesure toutes les 5 minutes. */
#define SOUFFLE_RINGBUF_CAPACITY 288

typedef struct {
    souffle_measurement_t items[SOUFFLE_RINGBUF_CAPACITY];
    size_t head;  /**< prochaine case à écrire */
    size_t count; /**< nombre de mesures stockées */
    size_t dropped; /**< mesures écrasées depuis le démarrage */
} souffle_ringbuf_t;

void   souffle_ringbuf_init(souffle_ringbuf_t *rb);
void   souffle_ringbuf_push(souffle_ringbuf_t *rb, const souffle_measurement_t *m);
/** Retire la mesure la plus ancienne. @return false si la file est vide. */
bool   souffle_ringbuf_pop(souffle_ringbuf_t *rb, souffle_measurement_t *out);
size_t souffle_ringbuf_count(const souffle_ringbuf_t *rb);
bool   souffle_ringbuf_is_full(const souffle_ringbuf_t *rb);

#ifdef __cplusplus
}
#endif

#endif /* SOUFFLE_RINGBUF_H */
