/**
 * Simulateur Souffle : fait tourner le VRAI code du firmware (drivers, corrections,
 * file d'attente, encodage) sur des capteurs simulés, et envoie les mesures en UDP
 * à la passerelle, comme le ferait un ESP32.
 *
 * Variables d'environnement :
 *   SOUFFLE_GATEWAY_HOST   (défaut 127.0.0.1)
 *   SOUFFLE_GATEWAY_PORT   (défaut 7070)
 *   SOUFFLE_STATIONS_FILE  (défaut common/stations.csv)
 *   SOUFFLE_INTERVAL_S     intervalle entre deux mesures, en secondes réelles (défaut 5)
 *   SOUFFLE_TIME_FACTOR    accélération de la journée simulée (défaut 60 : 1 s = 1 min)
 *   SOUFFLE_ONCE           si défini : une seule mesure par station, puis sortie
 */
#define _POSIX_C_SOURCE 200809L

#include <arpa/inet.h>
#include <math.h>
#include <netdb.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <time.h>
#include <unistd.h>

#include "sim_sensors.h"
#include "souffle/correction.h"
#include "souffle/measurement.h"
#include "souffle/payload.h"
#include "souffle/ringbuf.h"

#define MAX_STATIONS 32

typedef struct {
    char id[SOUFFLE_STATION_ID_MAX + 1];
    sim_profile_t profile;
    float pm25_smoothed;
    uint8_t battery;
    souffle_ringbuf_t queue; /* mesures pas encore envoyées */
} sim_station_t;

static const char *env_or(const char *name, const char *fallback)
{
    const char *v = getenv(name);
    return (v != NULL && v[0] != '\0') ? v : fallback;
}

static int load_stations(const char *path, sim_station_t *stations, int max)
{
    FILE *f = fopen(path, "r");
    if (f == NULL) {
        perror(path);
        return -1;
    }
    char line[256];
    int n = 0;
    if (fgets(line, sizeof line, f) == NULL) { /* en-tête */
        fclose(f);
        return 0;
    }
    while (n < max && fgets(line, sizeof line, f) != NULL) {
        char *comma = strchr(line, ',');
        if (comma == NULL) {
            continue;
        }
        *comma = '\0';
        sim_station_t *s = &stations[n];
        memset(s, 0, sizeof *s);
        if (strlen(line) > SOUFFLE_STATION_ID_MAX) {
            continue; /* identifiant trop long : station ignorée */
        }
        memcpy(s->id, line, strlen(line) + 1);
        s->profile.base_pm25 = 5.0f + (float)(n % 3) * 3.0f;
        s->profile.traffic = (n % 2 == 0) ? 1.0f : 0.3f; /* une station sur deux sur un grand axe */
        s->profile.seed = (unsigned)(n + 1) * 7919u;
        s->battery = 100;
        souffle_ringbuf_init(&s->queue);
        n++;
    }
    fclose(f);
    return n;
}

static int open_gateway(const char *host, const char *port, struct sockaddr_storage *addr,
                        socklen_t *addr_len)
{
    struct addrinfo hints = {0}, *res = NULL;
    hints.ai_family = AF_UNSPEC;
    hints.ai_socktype = SOCK_DGRAM;
    int err = getaddrinfo(host, port, &hints, &res);
    if (err != 0) {
        fprintf(stderr, "Passerelle introuvable (%s:%s) : %s\n", host, port, gai_strerror(err));
        return -1;
    }
    int fd = socket(res->ai_family, res->ai_socktype, res->ai_protocol);
    memcpy(addr, res->ai_addr, res->ai_addrlen);
    *addr_len = res->ai_addrlen;
    freeaddrinfo(res);
    return fd;
}

/** Une mesure complète : octets bruts → drivers → corrections → mesure. */
static void sample(sim_station_t *s, uint32_t now, float hour, souffle_measurement_t *out)
{
    srand(s->profile.seed + now);
    float pm25_true = sim_pm25_at(&s->profile, hour);
    float temperature = 6.0f + 6.0f * (float)(hour > 6.0f && hour < 18.0f);
    float humidity = 85.0f - 25.0f * (float)(hour > 10.0f && hour < 17.0f);

    uint8_t frame[PMS5003_FRAME_LEN];
    sim_make_pms5003_frame((uint16_t)(pm25_true * 0.7f), (uint16_t)pm25_true,
                           (uint16_t)(pm25_true * 1.6f), frame);
    uint8_t raw[SHT31_READING_LEN];
    sim_make_sht31_reading(temperature, humidity, raw);

    pms5003_data_t pms;
    sht31_data_t sht;
    souffle_measurement_init(out, s->id, now);
    if (pms5003_parse(frame, sizeof frame, &pms) != PMS5003_OK || !sht31_parse(raw, &sht)) {
        fprintf(stderr, "[%s] lecture capteur invalide, mesure ignorée\n", s->id);
        return;
    }

    float pm25 = souffle_correct_humidity((float)pms.pm25_atm, sht.humidity);
    s->pm25_smoothed = s->pm25_smoothed == 0.0f ? pm25 : souffle_ema(s->pm25_smoothed, pm25, 0.5f);

    out->pm1 = souffle_correct_humidity((float)pms.pm1_atm, sht.humidity);
    out->pm25 = s->pm25_smoothed;
    out->pm10 = souffle_correct_humidity((float)pms.pm10_atm, sht.humidity);
    out->temperature = sht.temperature;
    out->humidity = sht.humidity;
    out->battery = s->battery;
    // TODO: À implémenter par le développeur (SOU-011)
    // Simuler la décharge de la batterie et le passage en mode économie (R-06).
}

int main(void)
{
    const char *host = env_or("SOUFFLE_GATEWAY_HOST", "127.0.0.1");
    const char *port = env_or("SOUFFLE_GATEWAY_PORT", "7070");
    const char *stations_file = env_or("SOUFFLE_STATIONS_FILE", "common/stations.csv");
    int interval = atoi(env_or("SOUFFLE_INTERVAL_S", "5"));
    int time_factor = atoi(env_or("SOUFFLE_TIME_FACTOR", "60"));
    int once = getenv("SOUFFLE_ONCE") != NULL;

    static sim_station_t stations[MAX_STATIONS];
    int count = load_stations(stations_file, stations, MAX_STATIONS);
    if (count <= 0) {
        fprintf(stderr, "Aucune station dans %s\n", stations_file);
        return 1;
    }

    struct sockaddr_storage addr;
    socklen_t addr_len = 0;
    int fd = open_gateway(host, port, &addr, &addr_len);
    if (fd < 0) {
        return 1;
    }
    printf("Simulateur Souffle : %d stations → %s:%s (UDP)\n", count, host, port);
    fflush(stdout);

    time_t start = time(NULL);
    for (;;) {
        /* Les mesures sont horodatées à l'heure réelle ; seul le profil de pollution
           suit une journée accélérée, pour voir passer les pics en quelques minutes. */
        time_t real_now = time(NULL);
        time_t sim_t = start + (real_now - start) * time_factor;
        struct tm tm_utc;
        gmtime_r(&sim_t, &tm_utc);
        float hour = fmodf((float)tm_utc.tm_hour + (float)tm_utc.tm_min / 60.0f + 1.0f, 24.0f); /* heure de Paris (hiver) */
        uint32_t now = (uint32_t)real_now;

        for (int i = 0; i < count; i++) {
            souffle_measurement_t m;
            sample(&stations[i], now, hour, &m);
            souffle_ringbuf_push(&stations[i].queue, &m);

            /* On vide la file : en UDP, l'envoi échoue rarement, mais l'ESP32 peut
               perdre son Wi-Fi (voir SOU-014). */
            souffle_measurement_t pending;
            while (souffle_ringbuf_pop(&stations[i].queue, &pending)) {
                char line[SOUFFLE_PAYLOAD_MAX];
                int len = souffle_payload_encode(&pending, line, sizeof line);
                if (len < 0) {
                    continue;
                }
                if (sendto(fd, line, (size_t)len, 0, (struct sockaddr *)&addr, addr_len) < 0) {
                    perror("sendto");
                    souffle_ringbuf_push(&stations[i].queue, &pending);
                    break;
                }
                if (once) {
                    fputs(line, stdout);
                }
            }
        }
        if (once) {
            break;
        }
        sleep((unsigned)(interval > 0 ? interval : 1));
    }
    close(fd);
    return 0;
}
