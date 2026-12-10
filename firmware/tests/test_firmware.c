/* Tests unitaires du cœur du firmware. Lancer : ctest --test-dir build --output-on-failure */
#include <string.h>

#include "minitest.h"
#include "../platform/host/sim_sensors.h"
#include "souffle/atmo.h"
#include "souffle/correction.h"
#include "souffle/payload.h"
#include "souffle/pms5003.h"
#include "souffle/ringbuf.h"
#include "souffle/sht31.h"

/* ---------- PMS5003 ---------- */

TEST(pms5003_parses_a_valid_frame)
{
    uint8_t frame[PMS5003_FRAME_LEN];
    sim_make_pms5003_frame(4, 12, 19, frame);
    pms5003_data_t d;
    CHECK_EQ_INT(pms5003_parse(frame, sizeof frame, &d), PMS5003_OK);
    CHECK_EQ_INT(d.pm1_atm, 4);
    CHECK_EQ_INT(d.pm25_atm, 12);
    CHECK_EQ_INT(d.pm10_atm, 19);
}

TEST(pms5003_rejects_a_bad_checksum)
{
    uint8_t frame[PMS5003_FRAME_LEN];
    sim_make_pms5003_frame(4, 12, 19, frame);
    frame[12] ^= 0x01; /* un bit corrompu sur la ligne série */
    pms5003_data_t d;
    CHECK_EQ_INT(pms5003_parse(frame, sizeof frame, &d), PMS5003_ERR_CHECKSUM);
}

TEST(pms5003_rejects_short_or_misaligned_frames)
{
    uint8_t frame[PMS5003_FRAME_LEN];
    sim_make_pms5003_frame(1, 2, 3, frame);
    pms5003_data_t d;
    CHECK_EQ_INT(pms5003_parse(frame, 10, &d), PMS5003_ERR_LENGTH);
    CHECK_EQ_INT(pms5003_parse(frame + 1, PMS5003_FRAME_LEN - 1, &d), PMS5003_ERR_LENGTH);
    CHECK_EQ_INT(pms5003_parse(NULL, 32, &d), PMS5003_ERR_NULL);
}

TEST(pms5003_finds_a_frame_in_a_noisy_stream)
{
    SKIP("SOU-006");
    uint8_t stream[64] = {0x00, 0x4D, 0x42, 0x11, 0x42};
    sim_make_pms5003_frame(5, 6, 7, &stream[5]);
    CHECK_EQ_INT(pms5003_find_frame(stream, sizeof stream), 5);
    CHECK_EQ_INT(pms5003_find_frame(stream, 5), -1);
}

/* ---------- SHT31 ---------- */

TEST(sht31_crc_matches_the_datasheet_example)
{
    const uint8_t data[2] = {0xBE, 0xEF};
    CHECK_EQ_INT(sht31_crc8(data), 0x92);
}

TEST(sht31_round_trip)
{
    uint8_t raw[SHT31_READING_LEN];
    sim_make_sht31_reading(21.5f, 48.0f, raw);
    sht31_data_t d;
    CHECK(sht31_parse(raw, &d));
    CHECK_NEAR(d.temperature, 21.5, 0.01);
    CHECK_NEAR(d.humidity, 48.0, 0.01);
    raw[5] ^= 0xFF;
    CHECK(!sht31_parse(raw, &d));
}

/* ---------- ATMO ---------- */

TEST(atmo_pm25_thresholds)
{
    CHECK_EQ_INT(atmo_from_pm25(0.0f), ATMO_GOOD);
    CHECK_EQ_INT(atmo_from_pm25(10.0f), ATMO_GOOD);
    CHECK_EQ_INT(atmo_from_pm25(10.1f), ATMO_FAIR);
    CHECK_EQ_INT(atmo_from_pm25(25.0f), ATMO_DEGRADED);
    CHECK_EQ_INT(atmo_from_pm25(75.0f), ATMO_VERY_POOR);
    CHECK_EQ_INT(atmo_from_pm25(80.0f), ATMO_EXTREMELY_POOR);
    CHECK_EQ_INT(atmo_from_pm25(-1.0f), ATMO_UNKNOWN);
}

TEST(atmo_pm10_thresholds)
{
    SKIP("SOU-001");
    CHECK_EQ_INT(atmo_from_pm10(20.0f), ATMO_GOOD);
    CHECK_EQ_INT(atmo_from_pm10(40.0f), ATMO_FAIR);
    CHECK_EQ_INT(atmo_from_pm10(50.0f), ATMO_DEGRADED);
    CHECK_EQ_INT(atmo_from_pm10(100.0f), ATMO_POOR);
    CHECK_EQ_INT(atmo_from_pm10(150.0f), ATMO_VERY_POOR);
    CHECK_EQ_INT(atmo_from_pm10(151.0f), ATMO_EXTREMELY_POOR);
    CHECK_EQ_INT(atmo_index(5.0f, 60.0f), ATMO_POOR);
}

TEST(atmo_labels_are_in_french)
{
    CHECK(strcmp(atmo_label(ATMO_DEGRADED), "Dégradé") == 0);
    CHECK(strcmp(atmo_label(ATMO_UNKNOWN), "Inconnu") == 0);
}

/* ---------- Corrections ---------- */

TEST(ema_smooths_values)
{
    CHECK_NEAR(souffle_ema(10.0f, 20.0f, 0.5f), 15.0, 1e-6);
    CHECK_NEAR(souffle_ema(10.0f, 20.0f, 0.0f), 10.0, 1e-6);
    CHECK_NEAR(souffle_ema(10.0f, 20.0f, 1.0f), 20.0, 1e-6);
}

TEST(humidity_correction_lowers_values_in_humid_air)
{
    SKIP("SOU-008");
    CHECK_NEAR(souffle_correct_humidity(20.0f, 50.0f), 20.0, 1e-6);
    CHECK(souffle_correct_humidity(20.0f, 90.0f) < 20.0f);
    CHECK(souffle_correct_humidity(20.0f, 95.0f) < souffle_correct_humidity(20.0f, 85.0f));
}

/* ---------- File circulaire ---------- */

TEST(ringbuf_is_fifo_and_overwrites_the_oldest)
{
    static souffle_ringbuf_t rb;
    souffle_ringbuf_init(&rb);
    souffle_measurement_t m, out;
    for (uint32_t i = 0; i < SOUFFLE_RINGBUF_CAPACITY + 3; i++) {
        souffle_measurement_init(&m, "TEST-1", i);
        souffle_ringbuf_push(&rb, &m);
    }
    CHECK(souffle_ringbuf_is_full(&rb));
    CHECK_EQ_INT(rb.dropped, 3);
    CHECK(souffle_ringbuf_pop(&rb, &out));
    CHECK_EQ_INT(out.timestamp, 3); /* les 3 premières ont été écrasées */
    CHECK_EQ_INT(souffle_ringbuf_count(&rb), SOUFFLE_RINGBUF_CAPACITY - 1);
}

/* ---------- Encodage ---------- */

TEST(payload_encodes_the_line_protocol)
{
    souffle_measurement_t m;
    CHECK(souffle_measurement_init(&m, "GRE-001", 1765360800u));
    m.pm1 = 4.0f;
    m.pm25 = 7.5f;
    m.pm10 = 12.0f;
    m.temperature = 8.4f;
    m.humidity = 71.0f;
    m.battery = 92;
    char buf[SOUFFLE_PAYLOAD_MAX];
    int n = souffle_payload_encode(&m, buf, sizeof buf);
    CHECK(n > 0);
    CHECK(strcmp(buf, "SOUFFLE/1 id=GRE-001 ts=1765360800 pm1=4.0 pm25=7.5 pm10=12.0 "
                      "t=8.4 rh=71.0 bat=92\n") == 0);
    CHECK_EQ_INT(souffle_payload_encode(&m, buf, 10), -1);
}

TEST(station_id_is_validated)
{
    souffle_measurement_t m;
    CHECK(!souffle_measurement_init(&m, "", 0));
    CHECK(!souffle_measurement_init(&m, "UN-IDENTIFIANT-BEAUCOUP-TROP-LONG-POUR-LA-STATION", 0));
}

int main(void)
{
    printf("Firmware Souffle — tests unitaires\n");
    RUN(pms5003_parses_a_valid_frame);
    RUN(pms5003_rejects_a_bad_checksum);
    RUN(pms5003_rejects_short_or_misaligned_frames);
    RUN(pms5003_finds_a_frame_in_a_noisy_stream);
    RUN(sht31_crc_matches_the_datasheet_example);
    RUN(sht31_round_trip);
    RUN(atmo_pm25_thresholds);
    RUN(atmo_pm10_thresholds);
    RUN(atmo_labels_are_in_french);
    RUN(ema_smooths_values);
    RUN(humidity_correction_lowers_values_in_humid_air);
    RUN(ringbuf_is_fifo_and_overwrites_the_oldest);
    RUN(payload_encodes_the_line_protocol);
    RUN(station_id_is_validated);
    return minitest_report();
}
