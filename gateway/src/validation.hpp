#pragma once

#include <cstdint>
#include <string>

#include "measurement.hpp"

namespace souffle {

/** Plages physiquement plausibles (règle R-07 du cahier des charges). */
namespace limits {
constexpr double kPmMax = 1000.0;        // µg/m³ : au-delà, capteur en panne
constexpr double kTemperatureMin = -40.0;
constexpr double kTemperatureMax = 85.0;  // plage de fonctionnement du SHT31
constexpr std::uint32_t kMaxClockSkewS = 300;  // mesure « dans le futur » tolérée : 5 min
}  // namespace limits

struct Validation {
    bool ok = true;
    std::string reason;
};

/**
 * Vérifie qu'une mesure est plausible avant de la stocker.
 * @param now heure courante de la passerelle (secondes Unix), pour contrôler l'horodatage
 */
Validation validate(const Measurement& m, std::uint32_t now);

}  // namespace souffle
