#include <Arduino.h>

#include "hardware.h"
#include "voice.h"
#include "command_router.h"
#include "wifi_manager.h"
#include "animation.h"
#include "sensores.h"
#include "reactividad.h"
#include "config.h"
#include "special.h"
#include "status.h"
#include "sonidos.h"

void setup()
{
    Serial.begin(115200);

    inicializar_hardware();

    inicializar_sonidos();

    inicializar_especial();

    inicializar_wifi();

    inicializar_udp();

    voz_inicializar();

    inicializar_sensores();

    Serial.println(
        "Sistema de voz listo"
    );

    reproducir_sonido("hola");
}


void loop()
{
#if USAR_SENSOR_DISTANCIA
    int distancia = medir_distancia();
#else
    int distancia = -1;
#endif

    actualizar_emocion_por_proximidad(distancia);

    if (distancia > 0)
        Serial.printf("Distancia: %d cm | ", distancia);
    else
        Serial.print("Distancia: No detectada | ");

    Serial.printf("Mic ADC: %d | ", obtener_nivel_mic());
    Serial.println(touch_presionado() ? "Touch presionado" : "Touch no presionado");


    bool quiere_hablar = reactividad_pedido_voz() || digitalRead(SWITCH_PIN) == LOW;

    // Quiere hablar pero no hay WiFi: avisar con voz
    if (quiere_hablar && !wifi_conectado())
    {
        dibujar_error_wifi();
        reproducir_sonido("sinwifi");
        reactividad_mostrar_emocion_temporal(3000);
    }

    if (wifi_conectado() && quiere_hablar)
    {
        Serial.println("Escuchando... habla ahora (5 segundos)");
        dibujar_ojos_escuchando();

        bool resultado = voz_procesar();

        if (resultado)
        {
            Serial.println("Comando ejecutado");
        }
        else
        {
            Serial.println("Error procesando voz");
            dibujar_ojos_confundidos();
        }

        reactividad_mostrar_emocion_temporal(6000);

        while (digitalRead(SWITCH_PIN) == LOW)
        {
            delay(10);
        }
        delay(200);
    }

    delay(100);
}

