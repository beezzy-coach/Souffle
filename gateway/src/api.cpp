#include "api.hpp"

#include <fstream>
#include <sstream>

#include "json.hpp"

extern "C" {
#include "souffle/atmo.h"
}

namespace souffle {

namespace {

std::string measurement_to_json(const Measurement& m) {
    std::ostringstream o;
    o << "{\"timestamp\":" << m.timestamp << ",\"pm1\":" << json::num(m.pm1)
      << ",\"pm25\":" << json::num(m.pm25) << ",\"pm10\":" << json::num(m.pm10)
      << ",\"temperature\":" << json::num(m.temperature)
      << ",\"humidity\":" << json::num(m.humidity) << ",\"battery\":" << m.battery << "}";
    return o.str();
}

std::string content_type_for(const std::string& path) {
    auto ends_with = [&](const char* ext) {
        std::string e(ext);
        return path.size() >= e.size() && path.compare(path.size() - e.size(), e.size(), e) == 0;
    };
    if (ends_with(".html")) return "text/html; charset=utf-8";
    if (ends_with(".js")) return "text/javascript; charset=utf-8";
    if (ends_with(".css")) return "text/css; charset=utf-8";
    if (ends_with(".json")) return "application/json; charset=utf-8";
    if (ends_with(".svg")) return "image/svg+xml";
    return "application/octet-stream";
}

}  // namespace

std::string station_to_json(const StationStatus& s) {
    std::ostringstream o;
    o << "{\"id\":" << json::str(s.station.id) << ",\"name\":" << json::str(s.station.name)
      << ",\"latitude\":" << s.station.latitude << ",\"longitude\":" << s.station.longitude
      << ",\"received\":" << s.received;
    if (s.latest) {
        auto level = atmo_index(static_cast<float>(s.latest->pm25), static_cast<float>(s.latest->pm10));
        o << ",\"latest\":" << measurement_to_json(*s.latest) << ",\"atmo\":{\"level\":"
          << static_cast<int>(level) << ",\"label\":" << json::str(atmo_label(level)) << "}";
        // TODO: À implémenter par le développeur (SOU-016)
        // Ajouter "atmo_daily" : indice calculé sur la moyenne des 24 dernières heures.
    } else {
        o << ",\"latest\":null,\"atmo\":null";
    }
    o << "}";
    return o.str();
}

Api::Api(const Store& store, const Stats& stats, std::string web_dir)
    : store_(store), stats_(stats), web_dir_(std::move(web_dir)) {}

http::Response Api::handle(const http::Request& req, std::uint32_t now) const {
    if (req.method != "GET") {
        return http::error(405, "seule la méthode GET est acceptée");
    }
    if (req.path == "/health") {
        return health(now);
    }
    if (req.path == "/api/stations") {
        return stations();
    }
    const std::string prefix = "/api/stations/";
    if (req.path.rfind(prefix, 0) == 0) {
        std::string rest = req.path.substr(prefix.size());
        auto slash = rest.find('/');
        if (slash == std::string::npos) {
            return station(rest);
        }
        if (rest.substr(slash) == "/history") {
            return history(rest.substr(0, slash), req, now);
        }
        return http::error(404, "route inconnue");
    }
    if (req.path.rfind("/api/", 0) == 0) {
        return http::error(404, "route inconnue");
    }
    return static_file(req.path == "/" ? "/index.html" : req.path);
}

http::Response Api::health(std::uint32_t now) const {
    std::ostringstream o;
    o << "{\"status\":\"ok\",\"uptime_s\":" << (now - stats_.started_at)
      << ",\"accepted\":" << stats_.accepted.load() << ",\"rejected\":" << stats_.rejected.load()
      << ",\"stations\":" << store_.all().size() << "}";
    return {200, "application/json; charset=utf-8", o.str()};
}

http::Response Api::stations() const {
    std::string body = "[";
    bool first = true;
    for (const auto& s : store_.all()) {
        if (!first) body += ",";
        body += station_to_json(s);
        first = false;
    }
    body += "]";
    return {200, "application/json; charset=utf-8", body};
}

http::Response Api::station(const std::string& id) const {
    auto s = store_.get(id);
    if (!s) {
        return http::error(404, "station inconnue : " + id);
    }
    return {200, "application/json; charset=utf-8", station_to_json(*s)};
}

http::Response Api::history(const std::string& id, const http::Request& req, std::uint32_t now) const {
    // TODO: À implémenter par le développeur (SOU-012)
    // Renvoyer {"station": "<id>", "measurements": [...]} avec les mesures des `hours`
    // dernières heures (paramètre ?hours=, 24 par défaut, entre 1 et 24) via store_.history().
    // 404 si la station est inconnue, 400 si `hours` est invalide.
    (void)id;
    (void)req;
    (void)now;
    return http::error(501, "historique pas encore disponible (SOU-012)");
}

http::Response Api::static_file(const std::string& path) const {
    if (path.find("..") != std::string::npos) {
        return http::error(400, "chemin invalide");
    }
    std::ifstream in(web_dir_ + path, std::ios::binary);
    if (!in) {
        return http::error(404, "fichier introuvable");
    }
    std::ostringstream body;
    body << in.rdbuf();
    return {200, content_type_for(path), body.str()};
}

}  // namespace souffle
