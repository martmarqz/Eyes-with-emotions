/**
 * @file reactividad.cpp
 * @brief Reacciones según touch, proximidad y modo reposo
 * @author Jose Monje
 */

#include <Arduino.h>
#include "reactividad.h"
#include "sensores.h"
#include "status.h"
#include "animation.h"
#include "special.h"
#include "sonidos.h"

// ===== Ajustes del modo reposo =====
#define TIEMPO_PARA_DORMIR_MS   20000   // 20 s sin actividad -> se duerme
#define PARPADEO_MIN_MS         2000
#define PARPADEO_MAX_MS         6000
#define VISTAZO_MIN_MS          6000
#define VISTAZO_MAX_MS          14000
#define DURACION_VISTAZO_MIN_MS 600
#define DURACION_VISTAZO_MAX_MS 1200
#define PROB_DOBLE_PARPADEO     20      // % de veces que parpadea dos veces

// ===== Ajustes del touch =====
#define TIEMPO_PULSACION_LARGA_MS 1000  // mantener 1 s = hablar
#define TOUCH_TRABADO_MS          5000  // más de 5 s apretado = trabado

// ===== Ajustes de proximidad =====
#define CAMBIO_EXPRESION_MS     4000    // misma zona: cambia de cara cada 4 s
#define CONFIRMACIONES_ZONA     2       // lecturas seguidas para aceptar una zona nueva
#define CONFIRMACIONES_REPOSO   4       // más lecturas para pasar a reposo
#define DURACION_TRISTEZA_MS    2500

// El orden importa: de más cerca a más lejos
enum Zona { ZONA_NINGUNA, ZONA_INTIMA, ZONA_MUY_CERCA, ZONA_CERCA, ZONA_MEDIA, ZONA_LEJOS, ZONA_REPOSO };
enum EstadoReposo { DESPIERTO, MIRANDO_COSTADO, DORMIDO };

static Zona zona_anterior = ZONA_NINGUNA;
static Zona ultima_zona_real = ZONA_REPOSO;
static Zona zona_candidata = ZONA_NINGUNA;
static int confirmaciones = 0;
static EstadoReposo estado_reposo = DESPIERTO;

static unsigned long proximo_parpadeo = 0;
static unsigned long proximo_vistazo = 0;
static unsigned long fin_vistazo = 0;
static unsigned long ultima_actividad = 0;
static unsigned long reposo_bloqueado_hasta = 0;
static unsigned long proximo_cambio_expresion = 0;

static bool pedido_voz = false;
static bool ignorar_touch = false;
static unsigned long ignorar_desde = 0;

// ===== Caras posibles por zona =====
typedef void (*FuncionCara)(void);

static FuncionCara caras_intima[]    = { dibujar_ojos_furiosos,     dibujar_en_shock,      dibujar_ojos_asustados };
static FuncionCara caras_muy_cerca[] = { dibujar_ojos_sorprendidos, dibujar_boquiabiertos, dibujar_timidos };
static FuncionCara caras_cerca[]     = { dibujar_ojos_interesados,  dibujar_fascinados,    dibujar_investigadores };
static FuncionCara caras_media[]     = { dibujar_ojos_felices,      dibujar_confiados,     dibujar_ojos_enamorados };
static FuncionCara caras_lejos[]     = { dibujar_ojos_neutros,      dibujar_desconfiados,  dibujar_mirando_fijamente };

#define CANTIDAD(lista) (sizeof(lista) / sizeof(lista[0]))

static int ultima_cara = -1;

// true si ya llegó el momento 't' (funciona aunque millis() se desborde)
static bool llego(unsigned long t)
{
    return (long)(millis() - t) >= 0;
}

static void programar_parpadeo(void)
{
    proximo_parpadeo = millis() + random(PARPADEO_MIN_MS, PARPADEO_MAX_MS);
}

static void programar_vistazo(void)
{
    proximo_vistazo = millis() + random(VISTAZO_MIN_MS, VISTAZO_MAX_MS);
}

static void registrar_actividad(void)
{
    ultima_actividad = millis();
}

// Dibuja una cara al azar de la zona (distinta de la anterior)
static void dibujar_cara_de_zona(Zona zona)
{
    FuncionCara* lista;
    int n;

    switch (zona)
    {
        case ZONA_INTIMA:    lista = caras_intima;    n = CANTIDAD(caras_intima);    break;
        case ZONA_MUY_CERCA: lista = caras_muy_cerca; n = CANTIDAD(caras_muy_cerca); break;
        case ZONA_CERCA:     lista = caras_cerca;     n = CANTIDAD(caras_cerca);     break;
        case ZONA_MEDIA:     lista = caras_media;     n = CANTIDAD(caras_media);     break;
        case ZONA_LEJOS:     lista = caras_lejos;     n = CANTIDAD(caras_lejos);     break;
        default: return;
    }

    int i = random(n);
    if (n > 1 && i == ultima_cara)
    {
        i = (i + 1) % n;   // no repetir la misma cara
    }
    ultima_cara = i;

    lista[i]();
    proximo_cambio_expresion = millis() + CAMBIO_EXPRESION_MS;
}

void reactividad_mostrar_emocion_temporal(unsigned long ms)
{
    reposo_bloqueado_hasta = millis() + ms;
    zona_anterior = ZONA_NINGUNA;   // al terminar, vuelve a dibujar
    estado_reposo = DESPIERTO;
    registrar_actividad();
}

bool reactividad_pedido_voz(void)
{
    if (pedido_voz)
    {
        pedido_voz = false;   // se consume una sola vez
        return true;
    }
    return false;
}

// Comportamiento cuando no hay nadie cerca
static void actualizar_reposo(void)
{
    switch (estado_reposo)
    {
        case DESPIERTO:
            if (millis() - ultima_actividad >= TIEMPO_PARA_DORMIR_MS)
            {
                dormir();
                reproducir_sonido("dormir");
                estado_reposo = DORMIDO;
                Serial.println("[REPOSO] Durmiendo...");
                break;
            }

            if (llego(proximo_vistazo))
            {
                if (random(2) == 0) dibujar_mirada_reojo();
                else                dibujar_mirada_reojo_derecha();

                fin_vistazo = millis() + random(DURACION_VISTAZO_MIN_MS, DURACION_VISTAZO_MAX_MS);
                estado_reposo = MIRANDO_COSTADO;
                break;
            }

            if (llego(proximo_parpadeo))
            {
                parpadeo();
                if (random(100) < PROB_DOBLE_PARPADEO)
                {
                    delay(120);
                    parpadeo();
                }
                programar_parpadeo();
            }
            break;

        case MIRANDO_COSTADO:
            if (llego(fin_vistazo))
            {
                dibujar_ojos_neutros();
                estado_reposo = DESPIERTO;
                programar_vistazo();
                programar_parpadeo();
            }
            break;

        case DORMIDO:
            break;
    }
}

void actualizar_emocion_por_proximidad(int distancia)
{
    // ===== Touch =====
    bool touch = touch_presionado();

    // Si ya se usó el toque, esperar a que lo suelten antes de aceptar otro
    if (ignorar_touch)
    {
        if (!touch)
        {
            ignorar_touch = false;
        }
        else if (millis() - ignorar_desde < TOUCH_TRABADO_MS)
        {
            return;
        }
        else
        {
            static bool avisado = false;
            if (!avisado)
            {
                Serial.println("[TOUCH] Parece trabado, se ignora");
                avisado = true;
            }
            touch = false;
        }
    }

    if (touch)
    {
        registrar_actividad();

        if (estado_reposo == DORMIDO)
        {
            Serial.println("[REPOSO] Despertando!");
            despertar_golpe();
            reproducir_sonido("despertar");
        }
        else
        {
            unsigned long inicio = millis();
            while (touch_presionado() && millis() - inicio < TIEMPO_PULSACION_LARGA_MS)
            {
                delay(10);
            }

            if (touch_presionado())
            {
                Serial.println("[TOUCH] Pulsacion larga: modo voz");
                pedido_voz = true;
            }
            else
            {
                reproducir_sonido("miau");
                ejecutar_animacion_calabazas();
            }
        }

        ignorar_touch = true;
        ignorar_desde = millis();
        estado_reposo = DESPIERTO;
        zona_anterior = ZONA_NINGUNA;
        return;
    }

    // ===== Emoción temporal (por ejemplo, de la IA) =====
    if (!llego(reposo_bloqueado_hasta))
    {
        return;
    }

    // ===== Dormido: solo el touch lo despierta =====
    if (estado_reposo == DORMIDO)
    {
        return;
    }

    // ===== Zona según distancia =====
    Zona zona;
    if (distancia <= 0 || distancia > 120) zona = ZONA_REPOSO;
    else if (distancia < 8)                zona = ZONA_INTIMA;
    else if (distancia < 20)               zona = ZONA_MUY_CERCA;
    else if (distancia < 40)               zona = ZONA_CERCA;
    else if (distancia < 70)               zona = ZONA_MEDIA;
    else                                   zona = ZONA_LEJOS;

    // ===== Confirmar la zona (evita saltos por lecturas sueltas) =====
    if (zona_anterior != ZONA_NINGUNA && zona != zona_anterior)
    {
        if (zona == zona_candidata)
        {
            confirmaciones++;
        }
        else
        {
            zona_candidata = zona;
            confirmaciones = 1;
        }

        int necesarias = (zona == ZONA_REPOSO) ? CONFIRMACIONES_REPOSO : CONFIRMACIONES_ZONA;
        if (confirmaciones < necesarias)
        {
            zona = zona_anterior;   // todavía no: mantener la zona actual
        }
    }
    else
    {
        zona_candidata = ZONA_NINGUNA;
        confirmaciones = 0;
    }

    // ===== Cambió de zona =====
    if (zona != zona_anterior)
    {
        Zona previa = ultima_zona_real;
        zona_anterior = zona;
        ultima_zona_real = zona;

        // Se acercaron de golpe desde lejos: susto
        if (zona <= ZONA_MUY_CERCA && previa >= ZONA_LEJOS)
        {
            Serial.println("[PROX] Susto: se acercaron de golpe");
            sorpresa();
            registrar_actividad();
            zona_anterior = ZONA_NINGUNA;   // después dibuja la cara de la zona
            return;
        }

        // Estaban cerca y se fueron: tristeza
        if (zona == ZONA_REPOSO && previa <= ZONA_CERCA)
        {
            Serial.println("[PROX] Tristeza: se fueron");
            dibujar_ojos_tristes();
            reactividad_mostrar_emocion_temporal(DURACION_TRISTEZA_MS);
            return;
        }

        if (zona == ZONA_REPOSO)
        {
            dibujar_ojos_neutros();
            estado_reposo = DESPIERTO;
            programar_parpadeo();
            programar_vistazo();
        }
        else
        {
            dibujar_cara_de_zona(zona);
            registrar_actividad();
        }
    }
    // ===== Misma zona por un rato: cambiar de expresión =====
    else if (zona != ZONA_REPOSO && llego(proximo_cambio_expresion))
    {
        dibujar_cara_de_zona(zona);
        registrar_actividad();
    }

    if (zona == ZONA_REPOSO)
    {
        actualizar_reposo();
    }
}