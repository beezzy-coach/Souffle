#pragma once

#include <atomic>
#include <cstdint>
#include <string>

#include "http.hpp"
#include "store.hpp"

namespace souffle {

/** Compteurs exposés par /health, mis à jour par le thread UDP. */
struct Stats {
    std::atomic<std::uint64_t> accepted{0};
    std::atomic<std::uint64_t> rejected{0};
    std::uint32_t started_at = 0;
};

/**
 * Routes de l'API REST (voir la page « Architecture » du wiki) :
 *
 *   GET /health                         état de la passerelle
 *   GET /api/stations                   toutes les stations + dernière mesure + indice
 *   GET /api/stations/{id}              une station
 *   GET /api/stations/{id}/history      historique (SOU-012)
 *   GET /                               carte (fichiers de gateway/web)
 */
class Api {
public:
    Api(const Store& store, const Stats& stats, std::string web_dir);
    http::Response handle(const http::Request& req, std::uint32_t now) const;

private:
    http::Response health(std::uint32_t now) const;
    http::Response stations() const;
    http::Response station(const std::string& id) const;
    http::Response history(const std::string& id, const http::Request& req, std::uint32_t now) const;
    http::Response static_file(const std::string& path) const;

    const Store& store_;
    const Stats& stats_;
    std::string web_dir_;
};

/** Sérialise un StationStatus en objet JSON (utilisé aussi par les tests). */
std::string station_to_json(const StationStatus& s);

}  // namespace souffle
