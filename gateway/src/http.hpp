#pragma once

#include <map>
#include <optional>
#include <string>
#include <string_view>

namespace souffle::http {

struct Request {
    std::string method;                        // "GET"
    std::string path;                          // "/api/stations"
    std::map<std::string, std::string> query;  // ?hours=24 → {"hours": "24"}
};

struct Response {
    int status = 200;
    std::string content_type = "application/json; charset=utf-8";
    std::string body;
};

/** Décode la ligne de requête et la query string. nullopt si la requête est illisible. */
std::optional<Request> parse_request(std::string_view raw);

/** Réponse HTTP/1.1 complète (en-têtes + corps), connexion fermée après envoi. */
std::string serialize(const Response& r);

/** Raccourci : réponse JSON d'erreur {"error": "..."}. */
Response error(int status, std::string_view message);

}  // namespace souffle::http
