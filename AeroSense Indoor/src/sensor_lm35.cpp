#include <Arduino.h>
#include <math.h>

#include "sensor_lm35.h"
#include "config.h"

constexpr int AMOSTRAS_LM35 = 10;

void iniciarLM35() {
    pinMode(PINO_LM35, INPUT);
    analogReadResolution(12);
    analogSetPinAttenuation(PINO_LM35, ADC_11db);
}

int lerLM35ADC() {
    long soma = 0;
    for (int i = 0; i < AMOSTRAS_LM35; i++) {
        soma += analogRead(PINO_LM35);
        delay(2);
    }
    return static_cast<int>(soma / AMOSTRAS_LM35);
}

float lerTemperaturaLM35() {
    long somaMv = 0;
    for (int i = 0; i < AMOSTRAS_LM35; i++) {
        somaMv += analogReadMilliVolts(PINO_LM35);
        delay(2);
    }

    const float mediaMv = somaMv / static_cast<float>(AMOSTRAS_LM35);
    if (mediaMv <= 1.0f) {
        return NAN;
    }

    // LM35: sensibilidade nominal de 10 mV/°C.
    return mediaMv / 10.0f;
}
