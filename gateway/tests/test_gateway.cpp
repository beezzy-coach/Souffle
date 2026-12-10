// Tests unitaires de la passerelle. Lancer : ctest --test-dir build --output-on-failure
#include <string>

#include "../../firmware/tests/minitest.h"
#include "../src/api.hpp"
#include "../src/http.hpp"
#include "../src/measurement.hpp"
#include "../src/store.hpp"
#include "../src/validation.hpp"

using namespace souffle;

namespace {

const char* kLine = "SOUFFLE/1 id=GRE-001 ts=1765360800 pm1=4.0 pm25=7.5 pm10=12.0 t=8.4 rh=71.0 bat=92\n";
constexpr std::uint32_t kNow = 1765360800u;

Measurement sample() { return *parse_line(kLine).measurement; }

bool contains(const std::string& haystack, const std::string& needle) {
    return haystack.find(needle) != std::string::npos;
}

}  // namespace

// ---------- Protocole ----------

TEST(parses_a_valid_line) {
    auto r = parse_line(kLine);
    CHECK(r.measurement.has_value());
    CHECK(r.measurement->station_id == "GRE-001");
    CHECK_EQ_INT(r.measurement->timestamp, 1765360800u);
    CHECK_NEAR(r.measurement->pm25, 7.5, 1e-9);
    CHECK_EQ_INT(r.measurement->battery, 92);
}

TEST(rejects_malformed_lines) {
    CHECK(!parse_line("").measurement);
    CHECK(!parse_line("HELLO/1 id=X").measurement);
    CHECK(!parse_line("SOUFFLE/1 id=GRE-001 ts=1").measurement);  // champs manquants
    CHECK(!parse_line("SOUFFLE/1 id=GRE-001 ts=abc pm1=1 pm25=1 pm10=1 t=1 rh=1 bat=1").measurement);
    CHECK(!parse_line("SOUFFLE/1 id=GRE-001 ts=1 pm1=1 pm25=1,5 pm10=1 t=1 rh=1 bat=1").measurement);
}

// ---------- Validation ----------

TEST(accepts_a_plausible_measurement) { CHECK(validate(sample(), kNow).ok); }

TEST(rejects_out_of_range_values) {
    auto m = sample();
    m.pm25 = 5000;
    CHECK(!validate(m, kNow).ok);
    m = sample();
    m.humidity = 120;
    CHECK(!validate(m, kNow).ok);
    m = sample();
    m.battery = -1;
    CHECK(!validate(m, kNow).ok);
}

TEST(rejects_measurements_from_the_future) {
    SKIP("SOU-004");
    auto m = sample();
    m.timestamp = kNow + 301;
    auto v = validate(m, kNow);
    CHECK(!v.ok);
    CHECK(v.reason == "horodatage dans le futur");
    m.timestamp = kNow + 299;
    CHECK(validate(m, kNow).ok);
}

TEST(rejects_inconsistent_particle_sizes) {
    SKIP("SOU-010");
    auto m = sample();
    m.pm25 = 30;
    m.pm10 = 12;  // PM2.5 > PM10 : impossible
    CHECK(!validate(m, kNow).ok);
}

// ---------- Stockage ----------

TEST(store_keeps_latest_and_ignores_unknown_stations) {
    Store store;
    store.add_station({"GRE-001", "Test", 45.0, 5.0});
    auto m = sample();
    CHECK(store.add(m));
    m.timestamp += 60;
    m.pm25 = 9.0;
    CHECK(store.add(m));
    m.station_id = "XXX";
    CHECK(!store.add(m));
    auto s = store.get("GRE-001");
    CHECK(s.has_value());
    CHECK_NEAR(s->latest->pm25, 9.0, 1e-9);
    CHECK_EQ_INT(s->received, 2);
    CHECK_EQ_INT(store.history("GRE-001", kNow + 1).size(), 1);
}

// ---------- HTTP et API ----------

TEST(parses_http_requests) {
    auto r = http::parse_request("GET /api/stations?hours=6&x HTTP/1.1\r\nHost: a\r\n\r\n");
    CHECK(r.has_value());
    CHECK(r->method == "GET");
    CHECK(r->path == "/api/stations");
    CHECK(r->query["hours"] == "6");
    CHECK(!http::parse_request("n'importe quoi").has_value());
}

TEST(decodes_percent_encoded_query_strings) {
    SKIP("SOU-003");
    auto r = http::parse_request("GET /api/x?nom=Saint-Martin-d%27H%C3%A8res&q=a+b HTTP/1.1\r\n\r\n");
    CHECK(r->query["nom"] == "Saint-Martin-d'Hères");
    CHECK(r->query["q"] == "a b");
}

TEST(api_lists_stations_with_atmo_index) {
    Store store;
    store.add_station({"GRE-001", "Place \"Victor Hugo\"", 45.1885, 5.7245});
    store.add_station({"GRE-002", "Gare", 45.19, 5.71});
    store.add(sample());
    Stats stats;
    Api api(store, stats, "/nonexistent");
    auto res = api.handle({"GET", "/api/stations", {}}, kNow);
    CHECK_EQ_INT(res.status, 200);
    CHECK(contains(res.body, "\"id\":\"GRE-001\""));
    CHECK(contains(res.body, "Place \\\"Victor Hugo\\\""));  // JSON échappé
    CHECK(contains(res.body, "\"pm25\":7.5"));
    CHECK(contains(res.body, "\"atmo\":{\"level\":"));
    CHECK(contains(res.body, "\"latest\":null"));  // GRE-002 n'a encore rien envoyé
}

TEST(api_returns_404_and_405) {
    Store store;
    Stats stats;
    Api api(store, stats, "/nonexistent");
    CHECK_EQ_INT(api.handle({"GET", "/api/stations/NOPE", {}}, kNow).status, 404);
    CHECK_EQ_INT(api.handle({"POST", "/api/stations", {}}, kNow).status, 405);
    CHECK_EQ_INT(api.handle({"GET", "/../etc/passwd", {}}, kNow).status, 400);
}

TEST(api_returns_station_history) {
    SKIP("SOU-012");
    Store store;
    store.add_station({"GRE-001", "Test", 45.0, 5.0});
    auto m = sample();
    m.timestamp = kNow - 7200;  // il y a 2 h
    store.add(m);
    m.timestamp = kNow - 600;   // il y a 10 min
    store.add(m);
    Stats stats;
    Api api(store, stats, "/nonexistent");
    auto res = api.handle({"GET", "/api/stations/GRE-001/history", {{"hours", "1"}}}, kNow);
    CHECK_EQ_INT(res.status, 200);
    CHECK(contains(res.body, "\"measurements\":[{\"timestamp\":" + std::to_string(kNow - 600)));
    CHECK_EQ_INT(api.handle({"GET", "/api/stations/GRE-001/history", {{"hours", "99"}}}, kNow).status, 400);
}

int main() {
    std::printf("Passerelle Souffle — tests unitaires\n");
    RUN(parses_a_valid_line);
    RUN(rejects_malformed_lines);
    RUN(accepts_a_plausible_measurement);
    RUN(rejects_out_of_range_values);
    RUN(rejects_measurements_from_the_future);
    RUN(rejects_inconsistent_particle_sizes);
    RUN(store_keeps_latest_and_ignores_unknown_stations);
    RUN(parses_http_requests);
    RUN(decodes_percent_encoded_query_strings);
    RUN(api_lists_stations_with_atmo_index);
    RUN(api_returns_404_and_405);
    RUN(api_returns_station_history);
    return minitest_report();
}
