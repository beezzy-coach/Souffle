#include "validation.hpp"

namespace souffle {

namespace {

bool in_range(double v, double lo, double hi) { return v >= lo && v <= hi; }

}  // namespace

Validation validate(const Measurement& m, std::uint32_t now) {
    if (m.station_id.empty()) {
        return {false, "identifiant de station vide"};
    }
    if (!in_range(m.pm1, 0, limits::kPmMax) || !in_range(m.pm25, 0, limits::kPmMax) ||
        !in_range(m.pm10, 0, limits::kPmMax)) {
        return {false, "particules hors plage (0 – 1000 µg/m³)"};
    }
    if (!in_range(m.temperature, limits::kTemperatureMin, limits::kTemperatureMax)) {
        return {false, "température hors plage"};
    }
    if (!in_range(m.humidity, 0, 100)) {
        return {false, "humidité hors plage"};
    }
    if (m.battery < 0 || m.battery > 100) {
        return {false, "batterie hors plage"};
    }

    // TODO: À implémenter par le développeur (SOU-004)
    // Rejeter une mesure horodatée plus de limits::kMaxClockSkewS secondes dans le futur
    // par rapport à `now`, avec le motif « horodatage dans le futur ».
    (void)now;

    // TODO: À implémenter par le développeur (SOU-010)
    // Incohérence physique : PM1 <= PM2.5 <= PM10 (tolérance de 1 µg/m³).

    return {true, ""};
}

}  // namespace souffle
