#include "souffle/correction.h"

float souffle_correct_humidity(float pm, float humidity)
{
    // TODO: À implémenter par le développeur (SOU-008)
    // Sous SOUFFLE_HUMIDITY_CORRECTION_THRESHOLD, renvoyer pm tel quel.
    // Au-dessus, appliquer le facteur de croissance hygroscopique décrit
    // dans la règle R-04 du cahier des charges (wiki).
    (void)humidity;
    return pm;
}

float souffle_ema(float previous, float value, float alpha)
{
    if (alpha <= 0.0f) {
        return previous;
    }
    if (alpha >= 1.0f) {
        return value;
    }
    return alpha * value + (1.0f - alpha) * previous;
}
