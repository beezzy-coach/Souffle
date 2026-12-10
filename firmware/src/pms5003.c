#include "souffle/pms5003.h"

/* Longueur annoncée dans la trame : 13 valeurs × 2 octets + somme de contrôle. */
#define PMS5003_DECLARED_LEN 28

static uint16_t read_u16_be(const uint8_t *p)
{
    return (uint16_t)((p[0] << 8) | p[1]);
}

uint16_t pms5003_checksum(const uint8_t *frame)
{
    uint16_t sum = 0;
    for (size_t i = 0; i < PMS5003_FRAME_LEN - 2; i++) {
        sum = (uint16_t)(sum + frame[i]);
    }
    return sum;
}

pms5003_status_t pms5003_parse(const uint8_t *frame, size_t len, pms5003_data_t *out)
{
    if (frame == NULL || out == NULL) {
        return PMS5003_ERR_NULL;
    }
    if (len < PMS5003_FRAME_LEN) {
        return PMS5003_ERR_LENGTH;
    }
    if (frame[0] != PMS5003_START_1 || frame[1] != PMS5003_START_2) {
        return PMS5003_ERR_HEADER;
    }
    if (read_u16_be(&frame[2]) != PMS5003_DECLARED_LEN) {
        return PMS5003_ERR_LENGTH;
    }
    if (pms5003_checksum(frame) != read_u16_be(&frame[30])) {
        return PMS5003_ERR_CHECKSUM;
    }

    /* Ordre des valeurs : fiche technique Plantower, tableau « Transport protocol ». */
    out->pm1_cf1        = read_u16_be(&frame[4]);
    out->pm25_cf1       = read_u16_be(&frame[6]);
    out->pm10_cf1       = read_u16_be(&frame[8]);
    out->pm1_atm        = read_u16_be(&frame[10]);
    out->pm25_atm       = read_u16_be(&frame[12]);
    out->pm10_atm       = read_u16_be(&frame[14]);
    out->particles_03um = read_u16_be(&frame[16]);
    return PMS5003_OK;
}

long pms5003_find_frame(const uint8_t *buffer, size_t len)
{
    // TODO: À implémenter par le développeur (SOU-006)
    // Parcourir le buffer et renvoyer l'index du premier 0x42 immédiatement
    // suivi de 0x4D. Attention au dernier octet du buffer.
    (void)buffer;
    (void)len;
    return -1;
}
