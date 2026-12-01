#include <stdio.h>
#include <string.h>
#include "esp_log.h"
#include "esp_http_client.h"
#include "esp_crt_bundle.h"


void send_message_via_callmebot( char *mensaje_url_encoded,
                                       const char *PHONE, const char *api_key, int estado_wifi)
{
    if (!estado_wifi) {
        ESP_LOGW("CALLMEBOT", "Sin conexion Wi-Fi. No se pudo enviar la notificacion.");
        return;
    }

    char url[256];
    snprintf(url, sizeof(url),
             "https://api.callmebot.com/whatsapp.php?phone=%s&text=%s&apikey=%s",
             PHONE, mensaje_url_encoded, api_key);

    esp_http_client_config_t config = {
        .url = url,
        .method = HTTP_METHOD_GET,
        .timeout_ms = 10000,
        .buffer_size = 1024,
        .buffer_size_tx = 1024,
        .crt_bundle_attach = esp_crt_bundle_attach,
    };

    esp_http_client_handle_t client = esp_http_client_init(&config);
    if (client == NULL) {
        ESP_LOGE("CALLMEBOT", "No se pudo inicializar el cliente HTTP");
        return;
    }

    esp_err_t err = esp_http_client_perform(client);
    if (err == ESP_OK) {
        int status_code = esp_http_client_get_status_code(client);
        ESP_LOGI("CALLMEBOT", "Notificacion enviada - HTTP Status: %d", status_code);
    } else {
        ESP_LOGE("CALLMEBOT", "Fallo la solicitud HTTP: %s", esp_err_to_name(err));
    }

    esp_http_client_cleanup(client);
}
