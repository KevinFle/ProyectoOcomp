#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "nvs_flash.h"

static const char *PHONE = "+5493408575430";
static const char *APIKEY = "2813357";

#define PERIODO_MUESTREO_MS 1000


// Funciones implementadas en assembler
extern int leer_sensor_inicial(void);
extern int leer_sensor(void);
extern void toggle_led(int estado);
extern void send_message_via_callmebot( char *mensaje_url_encoded,
                                       const char *phone, const char *apikey);
extern int estado_wifi; // Variable global para el estado del Wi-Fi
extern void wifi_init_sta(void);



void app_main(void)
{
    esp_err_t ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        ret = nvs_flash_init();
    }
    ESP_ERROR_CHECK(ret);

    wifi_init_sta(); //inciando conexion wifi

    // Lectura inicial (negada: 1 = lloviendo, 0 = seco)
    int estado_actual = !leer_sensor_inicial();
    toggle_led(estado_actual);

    uint32_t ultimo_cambio_ms = esp_log_timestamp();
    printf("[%lu ms] Estado inicial: %s\n",
           (unsigned long)ultimo_cambio_ms,
           estado_actual ? "MOJADO" : "SECO");

    while (1)
    {
        vTaskDelay(pdMS_TO_TICKS(PERIODO_MUESTREO_MS));

        // leer_sensor() aplica antirrebote 
        int nuevo_estado = !leer_sensor();

        // Solo actuar cuando hay una transicion confirmada
        if (nuevo_estado != estado_actual) {
            estado_actual = nuevo_estado;
            toggle_led(estado_actual); //cambio el estado del led

            uint32_t ahora_ms = esp_log_timestamp();
            //diferencia de tiempo desde el ultimo cambio
            uint32_t duracion_ms = ahora_ms - ultimo_cambio_ms; 
            ultimo_cambio_ms = ahora_ms;

            if (estado_actual == 1) {
                printf("[%lu ms] Cambio de estado: SECO -> MOJADO (estuvo seco durante %lu ms / %.1f s)\n",
                       (unsigned long)ahora_ms,
                       (unsigned long)duracion_ms,
                       duracion_ms / 1000.0f);
                       //enviar notificacion
                send_message_via_callmebot("Aviso%3A%20Comenzo%20a%20llover", PHONE, APIKEY);
            } else {
                printf("[%lu ms] Cambio de estado: MOJADO -> SECO (estuvo lloviendo durante %lu ms / %.1f s)\n",
                       (unsigned long)ahora_ms,
                       (unsigned long)duracion_ms,
                       duracion_ms / 1000.0f);
                       //enviar notificacion
                send_message_via_callmebot("Aviso%3A%20Paro%20de%20llover", PHONE, APIKEY);
            }
        }
    }
}