#pragma once

#include <cstddef>
#include <deque>
#include <map>
#include <mutex>
#include <optional>
#include <string>
#include <vector>

#include "measurement.hpp"

namespace souffle {

/** Station déclarée dans common/stations.csv. */
struct Station {
    std::string id;
    std::string name;
    double latitude = 0.0;
    double longitude = 0.0;
};

/** Ce que l'API renvoie pour une station : sa fiche et sa dernière mesure. */
struct StationStatus {
    Station station;
    std::optional<Measurement> latest;
    std::size_t received = 0;  // mesures acceptées depuis le démarrage
};

/**
 * Stockage en mémoire, partagé entre le thread UDP (écriture) et le thread HTTP (lecture).
 * Toutes les méthodes publiques sont thread-safe.
 *
 * La persistance sur disque viendra avec SOU-015 (SQLite).
 */
class Store {
public:
    /** Mesures conservées par station : 24 h à une mesure par minute. */
    static constexpr std::size_t kHistoryCapacity = 1440;

    void add_station(const Station& s);
    /** Charge un fichier CSV id,name,latitude,longitude. @return nombre de stations lues. */
    std::size_t load_stations_csv(const std::string& path);

    bool is_known(const std::string& station_id) const;
    /** Ajoute une mesure. @return false si la station est inconnue (mesure ignorée). */
    bool add(const Measurement& m);

    std::vector<StationStatus> all() const;
    std::optional<StationStatus> get(const std::string& station_id) const;
    /** Mesures d'une station depuis `since` (secondes Unix), de la plus ancienne à la plus récente. */
    std::vector<Measurement> history(const std::string& station_id, std::uint32_t since) const;

private:
    struct Entry {
        Station station;
        std::deque<Measurement> history;
        std::size_t received = 0;
    };
    mutable std::mutex mutex_;
    std::map<std::string, Entry> entries_;
};

}  // namespace souffle
