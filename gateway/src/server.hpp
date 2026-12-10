#pragma once

#include <atomic>
#include <cstdint>

#include "api.hpp"
#include "store.hpp"

namespace souffle {

/**
 * Reçoit les mesures des capteurs en UDP (une ligne par datagramme), les valide
 * et les range dans le Store. S'arrête quand `stop` passe à true.
 */
void run_udp_listener(std::uint16_t port, Store& store, Stats& stats, const std::atomic<bool>& stop);

/**
 * Serveur HTTP minimal (une connexion à la fois, « Connection: close »).
 * Suffisant pour une passerelle de quartier ; voir SOU-018 pour la montée en charge.
 */
void run_http_server(std::uint16_t port, const Api& api, const std::atomic<bool>& stop);

}  // namespace souffle
