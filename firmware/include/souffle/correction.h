/**
 * @file correction.h
 * @brief Corrections appliquées aux mesures brutes avant envoi.
 *
 * Les capteurs optiques surestiment les particules quand l'air est très humide
 * (les gouttelettes sont comptées comme des particules). Voir R-04.
 */
#ifndef SOUFFLE_CORRECTION_H
#define SOUFFLE_CORRECTION_H

#ifdef __cplusplus
extern "C" {
#endif

/** Au-dessus de ce taux d'humidité, la correction s'applique (R-04). */
#define SOUFFLE_HUMIDITY_CORRECTION_THRESHOLD 70.0f

/**
 * Corrige une concentration de particules en fonction de l'humidité relative.
 * Sous le seuil, la valeur est renvoyée telle quelle.
 *
 * TODO: À implémenter par le développeur (SOU-008)
 */
float souffle_correct_humidity(float pm, float humidity);

/**
 * Moyenne glissante exponentielle : lisse les pics isolés.
 * alpha entre 0 (aucune réactivité) et 1 (aucun lissage).
 */
float souffle_ema(float previous, float value, float alpha);

#ifdef __cplusplus
}
#endif

#endif /* SOUFFLE_CORRECTION_H */
