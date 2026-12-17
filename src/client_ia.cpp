#include "client_ia.h"
#include "config.h"
#include <Arduino.h>
#include <HTTPClient.h>
#include <WiFi.h>
#include <ArduinoJson.h>
#include <driver/i2s.h>

bool ia_procesar_audio(const uint8_t* audio, size_t bytesAudio, RespuestaIA& respuesta)
{
    if (audio == nullptr || bytesAudio == 0)
    {
        Serial.println("[IA] ERROR: no hay audio para enviar");
        return false;
    }

    if (WiFi.status() != WL_CONNECTED)
    {
        Serial.println("[IA] ERROR: sin WiFi");
        return false;
    }

    Serial.printf("[IA] Enviando %u bytes a %s\n", (unsigned)bytesAudio, IA_SERVER_URL);

    HTTPClient http;
    http.begin(IA_SERVER_URL);
    http.addHeader("Content-Type", "audio/wav");
    http.setTimeout(IA_TIMEOUT_MS);

    int codigo = http.POST((uint8_t*)audio, bytesAudio);
    Serial.printf("[IA] HTTP codigo: %d\n", codigo);

    if (codigo <= 0)
    {
        Serial.printf("[IA] ERROR de conexion: %s\n", http.errorToString(codigo).c_str());
        http.end();
        return false;
    }

    String contenido = http.getString();
    http.end();

    if (codigo != HTTP_CODE_OK)
    {
        Serial.printf("[IA] ERROR: el servidor respondio %d: %s\n", codigo, contenido.c_str());
        return false;
    }

    JsonDocument documento;
    DeserializationError error = deserializeJson(documento, contenido);

    if (error)
    {
        Serial.printf("[IA] ERROR: JSON invalido: %s\n", contenido.c_str());
        return false;
    }

    if (!documento["comando"].is<const char*>() || !documento["valor"].is<const char*>())
    {
        Serial.printf("[IA] ERROR: faltan campos en el JSON: %s\n", contenido.c_str());
        return false;
    }

    respuesta.version   = documento["version"] | 1;
    respuesta.comando   = documento["comando"].as<String>();
    respuesta.valor     = documento["valor"].as<String>();
    respuesta.respuesta = documento["respuesta"].as<String>();

    return true;
}

bool ia_reproducir_respuesta(void)
{
    HTTPClient http;
    http.begin(IA_AUDIO_URL);
    http.setTimeout(IA_TIMEOUT_MS);

    int codigo = http.GET();
    Serial.printf("[AUDIO] HTTP codigo: %d\n", codigo);

    if (codigo != HTTP_CODE_OK)
    {
        http.end();
        return false;
    }

    int restante = http.getSize();   // bytes de audio (-1 si no se sabe)
    Serial.printf("[AUDIO] Reproduciendo %d bytes\n", restante);

    WiFiClient* stream = http.getStreamPtr();

    int16_t mono[256];       // lo que llega del servidor (1 canal)
    int16_t estereo[512];    // lo que va al amplificador (2 canales)

    while (http.connected() && (restante > 0 || restante == -1))
    {
        size_t disponible = stream->available();
        if (disponible == 0)
        {
            delay(1);
            continue;
        }

        size_t a_leer = min(disponible, sizeof(mono));
        a_leer &= ~((size_t)1);   // siempre un número par de bytes (muestras completas)
        if (a_leer == 0)
        {
            delay(1);
            continue;
        }

        int leidos = stream->readBytes((uint8_t*)mono, a_leer);
        if (leidos <= 0)
        {
            break;
        }
        if (restante > 0)
        {
            restante -= leidos;
        }

        int n = leidos / 2;
        for (int i = 0; i < n; i++)
        {
            int16_t m = (int16_t)(mono[i] * VOLUMEN_VOZ);
            estereo[2 * i] = m;
            estereo[2 * i + 1] = m;
        }

        size_t escritos;
        i2s_write(I2S_NUM_0, estereo, n * 4, &escritos, portMAX_DELAY);
    }

    http.end();
    i2s_zero_dma_buffer(I2S_NUM_0);   // silencio al terminar
    Serial.println("[AUDIO] Fin");
    return true;
}