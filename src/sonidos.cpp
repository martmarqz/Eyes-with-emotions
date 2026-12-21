#include <Arduino.h>
#include <LittleFS.h>
#include <driver/i2s.h>
#include "sonidos.h"
#include "config.h"

static bool sonidos_listos = false;

bool inicializar_sonidos(void)
{
    sonidos_listos = LittleFS.begin(true);

    if (!sonidos_listos)
    {
        Serial.println("[SONIDOS] Error al montar la memoria interna");
        return false;
    }

    Serial.printf("[SONIDOS] Memoria: %u KB usados de %u KB\n",
                  (unsigned)(LittleFS.usedBytes() / 1024),
                  (unsigned)(LittleFS.totalBytes() / 1024));
    return true;
}

bool reproducir_sonido(const char* nombre)
{
    if (!sonidos_listos)
    {
        return false;
    }

    char ruta[40];
    snprintf(ruta, sizeof(ruta), "/sonidos/%s.pcm", nombre);

    File archivo = LittleFS.open(ruta, "r");
    if (!archivo)
    {
        Serial.printf("[SONIDOS] No se encontro %s\n", ruta);
        return false;
    }

    int16_t mono[256];      // lo que se lee de la memoria (1 canal)
    int16_t estereo[512];   // lo que va al amplificador (2 canales)

    while (archivo.available())
    {
        int leidos = archivo.read((uint8_t*)mono, sizeof(mono));
        if (leidos <= 0)
        {
            break;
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

    archivo.close();
    i2s_zero_dma_buffer(I2S_NUM_0);   // silencio al terminar
    return true;
}