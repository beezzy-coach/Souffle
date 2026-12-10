/**
 * Point d'entrée du firmware sur ESP32 (ESP-IDF v5).
 *
 * Ce fichier n'est PAS compilé par le build hôte (CMake à la racine) :
 * il se compile avec `idf.py build` depuis firmware/platform/esp32.
 * Voir la page « Matériel » du wiki pour le câblage.
 *
 * TODO: À implémenter par le développeur (SOU-019)
 *   - lire le PMS5003 sur l'UART 2 (GPIO 16 / 17, 9600 bauds) avec pms5003_find_frame + pms5003_parse
 *   - lire le SHT31 en I2C (GPIO 21 / 22, adresse 0x44) avec sht31_parse
 *   - construire la mesure, appliquer les corrections, l'encoder avec souffle_payload_encode
 *   - l'envoyer en UDP à la passerelle (adresse dans menuconfig)
 */
#include <stdio.h>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "souffle/atmo.h"

void app_main(void)
{
    printf("Souffle — firmware ESP32 (squelette)\n");
    printf("Indice de test : %s\n", atmo_label(atmo_from_pm25(12.0f)));
    for (;;) {
        vTaskDelay(pdMS_TO_TICKS(5000));
    }
}
