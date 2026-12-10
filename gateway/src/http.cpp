#include "http.hpp"

#include "json.hpp"

namespace souffle::http {

namespace {

const char* reason(int status) {
    switch (status) {
        case 200: return "OK";
        case 400: return "Bad Request";
        case 404: return "Not Found";
        case 405: return "Method Not Allowed";
        case 500: return "Internal Server Error";
        case 501: return "Not Implemented";
        default: return "Unknown";
    }
}

void parse_query(std::string_view qs, std::map<std::string, std::string>& out) {
    while (!qs.empty()) {
        auto amp = qs.find('&');
        auto pair = qs.substr(0, amp);
        auto eq = pair.find('=');
        if (eq != std::string_view::npos) {
            out[std::string(pair.substr(0, eq))] = std::string(pair.substr(eq + 1));
        } else if (!pair.empty()) {
            out[std::string(pair)] = "";
        }
        if (amp == std::string_view::npos) {
            break;
        }
        qs.remove_prefix(amp + 1);
    }
    // TODO: À implémenter par le développeur (SOU-003)
    // Décoder les caractères encodés (%20, %C3%A9, +) dans les clés et les valeurs.
}

}  // namespace

std::optional<Request> parse_request(std::string_view raw) {
    auto line_end = raw.find("\r\n");
    if (line_end == std::string_view::npos) {
        return std::nullopt;
    }
    auto line = raw.substr(0, line_end);
    auto sp1 = line.find(' ');
    auto sp2 = line.find(' ', sp1 == std::string_view::npos ? 0 : sp1 + 1);
    if (sp1 == std::string_view::npos || sp2 == std::string_view::npos) {
        return std::nullopt;
    }
    Request req;
    req.method = std::string(line.substr(0, sp1));
    auto target = line.substr(sp1 + 1, sp2 - sp1 - 1);
    if (target.empty() || target.front() != '/') {
        return std::nullopt;
    }
    auto qmark = target.find('?');
    req.path = std::string(target.substr(0, qmark));
    if (qmark != std::string_view::npos) {
        parse_query(target.substr(qmark + 1), req.query);
    }
    return req;
}

std::string serialize(const Response& r) {
    std::string out = "HTTP/1.1 " + std::to_string(r.status) + " " + reason(r.status) + "\r\n";
    out += "Content-Type: " + r.content_type + "\r\n";
    out += "Content-Length: " + std::to_string(r.body.size()) + "\r\n";
    out += "Access-Control-Allow-Origin: *\r\n";  // le front de démo peut être servi ailleurs
    out += "Connection: close\r\n\r\n";
    out += r.body;
    return out;
}

Response error(int status, std::string_view message) {
    return {status, "application/json; charset=utf-8", "{\"error\":" + json::str(message) + "}"};
}

}  // namespace souffle::http
