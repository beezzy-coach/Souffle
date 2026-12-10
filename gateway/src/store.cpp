#include "store.hpp"

#include <fstream>
#include <sstream>

namespace souffle {

void Store::add_station(const Station& s) {
    std::lock_guard<std::mutex> lock(mutex_);
    entries_[s.id].station = s;
}

std::size_t Store::load_stations_csv(const std::string& path) {
    std::ifstream in(path);
    std::string line;
    std::size_t count = 0;
    std::getline(in, line);  // en-tête
    while (std::getline(in, line)) {
        if (line.empty()) {
            continue;
        }
        std::istringstream fields(line);
        Station s;
        std::string lat, lon;
        if (std::getline(fields, s.id, ',') && std::getline(fields, s.name, ',') &&
            std::getline(fields, lat, ',') && std::getline(fields, lon, ',')) {
            try {
                s.latitude = std::stod(lat);
                s.longitude = std::stod(lon);
            } catch (...) {
                continue;
            }
            add_station(s);
            ++count;
        }
    }
    return count;
}

bool Store::is_known(const std::string& station_id) const {
    std::lock_guard<std::mutex> lock(mutex_);
    return entries_.count(station_id) > 0;
}

bool Store::add(const Measurement& m) {
    std::lock_guard<std::mutex> lock(mutex_);
    auto it = entries_.find(m.station_id);
    if (it == entries_.end()) {
        return false;  // R-08 : seules les stations déclarées sont acceptées
    }
    auto& h = it->second.history;
    h.push_back(m);
    if (h.size() > kHistoryCapacity) {
        h.pop_front();
    }
    ++it->second.received;
    return true;
}

std::vector<StationStatus> Store::all() const {
    std::lock_guard<std::mutex> lock(mutex_);
    std::vector<StationStatus> out;
    out.reserve(entries_.size());
    for (const auto& [id, e] : entries_) {
        StationStatus s{e.station, std::nullopt, e.received};
        if (!e.history.empty()) {
            s.latest = e.history.back();
        }
        out.push_back(std::move(s));
    }
    return out;
}

std::optional<StationStatus> Store::get(const std::string& station_id) const {
    std::lock_guard<std::mutex> lock(mutex_);
    auto it = entries_.find(station_id);
    if (it == entries_.end()) {
        return std::nullopt;
    }
    StationStatus s{it->second.station, std::nullopt, it->second.received};
    if (!it->second.history.empty()) {
        s.latest = it->second.history.back();
    }
    return s;
}

std::vector<Measurement> Store::history(const std::string& station_id, std::uint32_t since) const {
    std::lock_guard<std::mutex> lock(mutex_);
    std::vector<Measurement> out;
    auto it = entries_.find(station_id);
    if (it == entries_.end()) {
        return out;
    }
    for (const auto& m : it->second.history) {
        if (m.timestamp >= since) {
            out.push_back(m);
        }
    }
    return out;
}

}  // namespace souffle
