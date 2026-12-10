/**
 * @file atmo.h
 * @brief Indice ATMO (version 2021) calculé à partir des particules fines.
 *
 * L'indice ATMO officiel combine 5 polluants sur une moyenne journalière.
 * Souffle ne mesure que les particules : il affiche donc un indice
 * « particules » indicatif, en reprenant les seuils officiels (µg/m³).
 *
 * | Classe              | PM2.5    | PM10      |
 * |---------------------|----------|-----------|
 * | 1 Bon               | 0 – 10   | 0 – 20    |
 * | 2 Moyen             | 11 – 20  | 21 – 40   |
 * | 3 Dégradé           | 21 – 25  | 41 – 50   |
 * | 4 Mauvais           | 26 – 50  | 51 – 100  |
 * | 5 Très mauvais      | 51 – 75  | 101 – 150 |
 * | 6 Extrêmement mauvais | > 75   | > 150     |
 *
 * Voir la règle R-03 du cahier des charges (wiki).
 */
#ifndef SOUFFLE_ATMO_H
#define SOUFFLE_ATMO_H

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    ATMO_UNKNOWN = 0,
    ATMO_GOOD = 1,
    ATMO_FAIR = 2,
    ATMO_DEGRADED = 3,
    ATMO_POOR = 4,
    ATMO_VERY_POOR = 5,
    ATMO_EXTREMELY_POOR = 6
} atmo_level_t;

/** Sous-indice PM2.5. Une valeur négative donne ATMO_UNKNOWN. */
atmo_level_t atmo_from_pm25(float pm25);

/**
 * Sous-indice PM10.
 * TODO: À implémenter par le développeur (SOU-001)
 */
atmo_level_t atmo_from_pm10(float pm10);

/** Indice global : le plus mauvais des deux sous-indices. */
atmo_level_t atmo_index(float pm25, float pm10);

/** Libellé français de la classe, ex. "Dégradé". */
const char *atmo_label(atmo_level_t level);

#ifdef __cplusplus
}
#endif

#endif /* SOUFFLE_ATMO_H */
