#include <Arduino.h>
#include <math.h>

#include "sensor_ntc.h"
#include "config.h"

constexpr int AMOSTRAS_NTC = 21;

void iniciarNTC() {
    pinMode(PINO_NTC, INPUT);
    analogReadResolution(12);
    analogSetPinAttenuation(PINO_NTC, ADC_11db);
}

int lerNTC() {
    int leituras[AMOSTRAS_NTC];
    for (int i = 0; i < AMOSTRAS_NTC; i++) {
        leituras[i] = analogRead(PINO_NTC);
        delay(2);
    }

    // Ordenacao simples para obter a mediana (rejeita picos e ruido de Wi-Fi)
    for (int i = 1; i < AMOSTRAS_NTC; i++) {
        int chave = leituras[i];
        int j = i - 1;
        while (j >= 0 && leituras[j] > chave) {
            leituras[j + 1] = leituras[j];
            j--;
        }
        leituras[j + 1] = chave;
    }

    // Media das 5 amostras centrais
    long soma = 0;
    const int centro = AMOSTRAS_NTC / 2;
    for (int i = centro - 2; i <= centro + 2; i++) {
        soma += leituras[i];
    }
    return static_cast<int>(soma / 5);
}

float converterTemperatura(int leitura) {
    if (leitura <= 10 || leitura >= 4085) {
        return NAN;
    }

    // Divisor: 3,3 V -> resistor fixo -> ADC -> NTC -> GND
    float resistenciaNTC = RESISTOR_NTC * leitura / (4095.0f - leitura);

    float temperaturaK =
        1.0f / (
            (1.0f / TEMPERATURA_NOMINAL) +
            (1.0f / BETA_NTC) *
            logf(resistenciaNTC / RESISTENCIA_NOMINAL)
        );

    float tempC = temperaturaK - 273.15f;
    if (tempC < -10.0f || tempC > 100.0f) {
        return NAN;
    }

    return tempC;
}