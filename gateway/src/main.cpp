/**
 * Passerelle Souffle : reçoit les mesures des capteurs (UDP), les valide,
 * les garde en mémoire et les sert à la carte (HTTP).
 *
 * Variables d'environnement :
 *   SOUFFLE_UDP_PORT       (défaut 7070)
 *   SOUFFLE_HTTP_PORT      (défaut 8080)
 *   SOUFFLE_STATIONS_FILE  (défaut common/stations.csv)
 *   SOUFFLE_WEB_DIR        (défaut gateway/web)
 */
#include <atomic>
#include <csignal>
#include <cstdlib>
#include <ctime>
#include <exception>
#include <iostream>
#include <string>
#include <thread>

#include "api.hpp"
#include "server.hpp"
#include "store.hpp"

namespace {

std::atomic<bool> g_stop{false};

void on_signal(int) { g_stop = true; }

std::string env_or(const char* name, const char* fallback) {
    const char* v = std::getenv(name);
    return (v != nullptr && *v != '\0') ? v : fallback;
}

std::uint16_t port_from_env(const char* name, const char* fallback) {
    int p = std::atoi(env_or(name, fallback).c_str());
    if (p <= 0 || p > 65535) {
        std::cerr << name << " invalide, valeur par défaut " << fallback << std::endl;
        p = std::atoi(fallback);
    }
    return static_cast<std::uint16_t>(p);
}

}  // namespace

int main() {
    std::signal(SIGINT, on_signal);
    std::signal(SIGTERM, on_signal);

    souffle::Store store;
    const auto stations_file = env_or("SOUFFLE_STATIONS_FILE", "common/stations.csv");
    auto n = store.load_stations_csv(stations_file);
    if (n == 0) {
        std::cerr << "Aucune station chargée depuis " << stations_file << std::endl;
        return 1;
    }
    std::cout << n << " stations chargées depuis " << stations_file << std::endl;

    souffle::Stats stats;
    stats.started_at = static_cast<std::uint32_t>(std::time(nullptr));
    souffle::Api api(store, stats, env_or("SOUFFLE_WEB_DIR", "gateway/web"));

    try {
        std::thread udp([&] {
            souffle::run_udp_listener(port_from_env("SOUFFLE_UDP_PORT", "7070"), store, stats, g_stop);
        });
        souffle::run_http_server(port_from_env("SOUFFLE_HTTP_PORT", "8080"), api, g_stop);
        g_stop = true;
        udp.join();
    } catch (const std::exception& e) {
        std::cerr << "Erreur fatale : " << e.what() << std::endl;
        return 1;
    }
    std::cout << "Passerelle arrêtée." << std::endl;
    return 0;
}
