#include "measurement.hpp"

#include <charconv>
#include <map>
#include <sstream>

namespace souffle {

namespace {

bool to_double(const std::string& s, double& out) {
    try {
        std::size_t used = 0;
        out = std::stod(s, &used);
        return used == s.size();
    } catch (...) {
        return false;
    }
}

bool to_long(const std::string& s, long long& out) {
    auto [ptr, ec] = std::from_chars(s.data(), s.data() + s.size(), out);
    return ec == std::errc() && ptr == s.data() + s.size();
}

}  // namespace

ParseResult parse_line(std::string_view line) {
    while (!line.empty() && (line.back() == '\n' || line.back() == '\r')) {
        line.remove_suffix(1);
    }

    std::istringstream in{std::string(line)};
    std::string prefix;
    in >> prefix;
    if (prefix != "SOUFFLE/1") {
        return {std::nullopt, "préfixe inconnu (attendu SOUFFLE/1)"};
    }

    std::map<std::string, std::string> fields;
    std::string token;
    while (in >> token) {
        auto eq = token.find('=');
        if (eq == std::string::npos || eq == 0) {
            return {std::nullopt, "champ mal formé : " + token};
        }
        fields[token.substr(0, eq)] = token.substr(eq + 1);
    }

    for (const char* key : {"id", "ts", "pm1", "pm25", "pm10", "t", "rh", "bat"}) {
        if (fields.find(key) == fields.end()) {
            return {std::nullopt, std::string("champ manquant : ") + key};
        }
    }

    Measurement m;
    m.station_id = fields["id"];
    long long ts = 0;
    long long bat = 0;
    if (!to_long(fields["ts"], ts) || ts < 0 || ts > 0xFFFFFFFFLL) {
        return {std::nullopt, "horodatage invalide"};
    }
    if (!to_long(fields["bat"], bat)) {
        return {std::nullopt, "batterie invalide"};
    }
    m.timestamp = static_cast<std::uint32_t>(ts);
    m.battery = static_cast<int>(bat);

    if (!to_double(fields["pm1"], m.pm1) || !to_double(fields["pm25"], m.pm25) ||
        !to_double(fields["pm10"], m.pm10) || !to_double(fields["t"], m.temperature) ||
        !to_double(fields["rh"], m.humidity)) {
        return {std::nullopt, "valeur numérique invalide"};
    }
    return {m, ""};
}

}  // namespace souffle
