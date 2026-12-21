#include "hardware.h"
#include <stdio.h>
#include <Wire.h>
#include <Arduino.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <SPI.h>
#include <SD.h>
#include <driver/adc.h>
#include <driver/i2s.h>
#include "config.h"

Adafruit_SSD1306 pantalla(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

void inicializar_hardware(void)
{
    delay(1000);

    Serial.println("\nIniciando ESP32-S3...");

    inicializar_pantalla();
    inicializar_sensor_movimiento();
    inicializar_amplificador();
    inicializar_microfono();
    //inicializar_microsd();
    inicializar_touch();
    inicializar_interruptor();

    Serial.println("Hardware inicializado con exito\n");
}

void inicializar_pantalla(void)
{
    Wire.begin(DISPLAY_SDA, DISPLAY_SCL);
    Wire.setClock(100000);

    Serial.println("I2C INICIANDO\n");
    Serial.println("Conectando a la pantalla...");

    if(!pantalla.begin(SSD1306_SWITCHCAPVCC, 0x3C))
    {
        Serial.println("Error fatal: No se encontro la pantalla");

        while(true)
        {
            delay(100);
        }
    }

    pantalla.clearDisplay();

    Serial.println("Ejecutando clearDisplay...");

    pantalla.display();

    Serial.println("display ejecutando...");
}

void inicializar_sensor_movimiento(void)
{
    pinMode(MOVE_SENSOR_ECHO, INPUT);
    pinMode(MOVE_SENSOR_TRIG, OUTPUT);

    Serial.println("Iniciando sensor de distancia...");
}

void inicializar_microfono(void)
{
    pinMode(MICROPHONE_PIN, INPUT);

    analogReadResolution(12);

    analogSetPinAttenuation((adc1_channel_t) MICROPHONE_PIN, ADC_11db);

    Serial.println("Inicializando microfono analogico KS0035...");
}

void inicializar_microsd(void)
{
    SPI.begin(SD_SCK, SD_MISO, SD_MOSI, SD_CS);

        if(!SD.begin(SD_CS, SPI, 4000000, "/sd", 5, false))   // true = formatear si no tiene formato válido
    {
        Serial.println("Micro SD no detectada...\nEl robot seguira sin ella.");
    }
    else
    {
        Serial.println("Micro SD conectada y lista...");
    }
}


void inicializar_touch(void)
{
    pinMode(TOUCH_PIN, INPUT_PULLDOWN);
    Serial.println("Iniciando sensor touch (TTP223)...");
}

void inicializar_amplificador(void)
{
    i2s_config_t cfg = {};
    cfg.mode = (i2s_mode_t)(I2S_MODE_MASTER | I2S_MODE_TX);
    cfg.sample_rate = AUDIO_SALIDA_SAMPLE_RATE;
    cfg.bits_per_sample = I2S_BITS_PER_SAMPLE_16BIT;
    cfg.channel_format = I2S_CHANNEL_FMT_RIGHT_LEFT;
    cfg.communication_format = I2S_COMM_FORMAT_STAND_I2S;
    cfg.dma_buf_count = 8;
    cfg.dma_buf_len = 256;
    cfg.tx_desc_auto_clear = true;   // silencio cuando no hay datos

    i2s_pin_config_t pines = {};
    pines.mck_io_num = I2S_PIN_NO_CHANGE;
    pines.bck_io_num = AMP_BCLK;
    pines.ws_io_num = AMP_LRC;
    pines.data_out_num = AMP_DOUT;
    pines.data_in_num = I2S_PIN_NO_CHANGE;

    esp_err_t e1 = i2s_driver_install(I2S_NUM_0, &cfg, 0, NULL);
    esp_err_t e2 = i2s_set_pin(I2S_NUM_0, &pines);
    i2s_zero_dma_buffer(I2S_NUM_0);

    Serial.printf("Amplificador: %s / %s\n", esp_err_to_name(e1), esp_err_to_name(e2));
}

void inicializar_interruptor(void)
{
    pinMode(SWITCH_PIN, INPUT_PULLUP);

    Serial.println("Interruptor listo...");
}

int medir_distancia()
{
    /*long duracion;
    int distancia;

    digitalWrite(MOVE_SENSOR_TRIG, LOW);
    delayMicroseconds(2);

    digitalWrite(MOVE_SENSOR_TRIG, HIGH);
    delayMicroseconds(10);

    digitalWrite(MOVE_SENSOR_TRIG, LOW);

    duracion = pulseIn(MOVE_SENSOR_ECHO, HIGH);

    distancia = duracion / 58;

    return distancia;*/
    digitalWrite(MOVE_SENSOR_TRIG, LOW);
    delayMicroseconds(2);
    digitalWrite(MOVE_SENSOR_TRIG, HIGH);
    delayMicroseconds(10);
    digitalWrite(MOVE_SENSOR_TRIG, LOW);

    long duracion = pulseIn(MOVE_SENSOR_ECHO, HIGH, 25000);

    if (duracion == 0) 
    {
        return -1;
    }
    return duracion / 58; //cm
}

int leer_microfono(void)
{
    return analogRead(MICROPHONE_PIN);
}