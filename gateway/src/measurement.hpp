#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <string_view>

namespace souffle {

/** Une mesure reçue d'un capteur, côté passerelle. */
struct Measurement {
    std::string station_id;
    std::uint32_t timestamp = 0;  // secondes Unix (UTC)
    double pm1 = 0.0;
    double pm25 = 0.0;
    double pm10 = 0.0;
    double temperature = 0.0;
    double humidity = 0.0;
    int battery = 0;
};

/** Résultat du décodage d'une ligne : soit une mesure, soit un message d'erreur. */
struct ParseResult {
    std::optional<Measurement> measurement;
    std::string error;
};

/**
 * Décode une ligne du protocole Souffle v1 (voir firmware/include/souffle/payload.h).
 *   SOUFFLE/1 id=GRE-001 ts=1765360800 pm1=4.0 pm25=7.5 pm10=12.0 t=8.4 rh=71.0 bat=92
 */
ParseResult parse_line(std::string_view line);

}  // namespace souffle
