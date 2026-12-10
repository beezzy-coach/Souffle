#include "server.hpp"

#include <arpa/inet.h>
#include <netinet/in.h>
#include <poll.h>
#include <sys/socket.h>
#include <unistd.h>

#include <cerrno>
#include <cstring>
#include <ctime>
#include <iostream>
#include <stdexcept>
#include <string>

#include "http.hpp"
#include "validation.hpp"

namespace souffle {

namespace {

constexpr int kPollTimeoutMs = 500;  // pour vérifier régulièrement `stop`

std::uint32_t now_s() { return static_cast<std::uint32_t>(std::time(nullptr)); }

int bind_socket(int type, std::uint16_t port) {
    int fd = ::socket(AF_INET, type, 0);
    if (fd < 0) {
        throw std::runtime_error(std::string("socket: ") + std::strerror(errno));
    }
    int yes = 1;
    ::setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof yes);
    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_ANY);
    addr.sin_port = htons(port);
    if (::bind(fd, reinterpret_cast<sockaddr*>(&addr), sizeof addr) < 0) {
        ::close(fd);
        throw std::runtime_error("bind sur le port " + std::to_string(port) + " : " + std::strerror(errno));
    }
    return fd;
}

bool wait_readable(int fd) {
    pollfd p{fd, POLLIN, 0};
    return ::poll(&p, 1, kPollTimeoutMs) > 0 && (p.revents & POLLIN);
}

}  // namespace

void run_udp_listener(std::uint16_t port, Store& store, Stats& stats, const std::atomic<bool>& stop) {
    int fd = bind_socket(SOCK_DGRAM, port);
    std::cout << "UDP : écoute des capteurs sur le port " << port << std::endl;
    char buf[512];
    while (!stop) {
        if (!wait_readable(fd)) {
            continue;
        }
        ssize_t n = ::recv(fd, buf, sizeof buf - 1, 0);
        if (n <= 0) {
            continue;
        }
        buf[n] = '\0';
        auto parsed = parse_line(buf);
        if (!parsed.measurement) {
            ++stats.rejected;
            std::cerr << "Mesure rejetée (" << parsed.error << ")" << std::endl;
            continue;
        }
        // TODO: À implémenter par le développeur (SOU-021)
        // Vérifier la signature HMAC de la ligne avant tout traitement.
        auto check = validate(*parsed.measurement, now_s());
        if (!check.ok) {
            ++stats.rejected;
            std::cerr << "[" << parsed.measurement->station_id << "] mesure rejetée : " << check.reason
                      << std::endl;
            continue;
        }
        if (!store.add(*parsed.measurement)) {
            ++stats.rejected;
            std::cerr << "Station inconnue : " << parsed.measurement->station_id << std::endl;
            continue;
        }
        ++stats.accepted;
    }
    ::close(fd);
}

void run_http_server(std::uint16_t port, const Api& api, const std::atomic<bool>& stop) {
    int fd = bind_socket(SOCK_STREAM, port);
    ::listen(fd, 16);
    std::cout << "HTTP : carte et API sur http://localhost:" << port << std::endl;
    while (!stop) {
        if (!wait_readable(fd)) {
            continue;
        }
        int client = ::accept(fd, nullptr, nullptr);
        if (client < 0) {
            continue;
        }
        // Lecture des en-têtes seulement (pas de corps : l'API n'accepte que GET).
        std::string raw;
        char buf[1024];
        while (raw.find("\r\n\r\n") == std::string::npos && raw.size() < 8192) {
            if (!wait_readable(client)) {
                break;
            }
            ssize_t n = ::recv(client, buf, sizeof buf, 0);
            if (n <= 0) {
                break;
            }
            raw.append(buf, static_cast<std::size_t>(n));
        }
        auto req = http::parse_request(raw);
        http::Response res = req ? api.handle(*req, now_s()) : http::error(400, "requête illisible");
        std::string out = http::serialize(res);
        std::size_t sent = 0;
        while (sent < out.size()) {
            ssize_t n = ::send(client, out.data() + sent, out.size() - sent, MSG_NOSIGNAL);
            if (n <= 0) {
                break;
            }
            sent += static_cast<std::size_t>(n);
        }
        ::close(client);
    }
    ::close(fd);
}

}  // namespace souffle
