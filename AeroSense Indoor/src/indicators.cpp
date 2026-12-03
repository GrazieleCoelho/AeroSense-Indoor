#include <Arduino.h>
#include "indicators.h"
#include "config.h"

static int ledAtivo = -1;
static bool estadoLed = false;
static unsigned long ultimoToggle = 0;
constexpr unsigned long INTERVALO_PISCA = 500; // Pisca a cada 0,5 segundo

static void definirLedAtivo(int pino) {
    if (ledAtivo == pino) return; // Não reinicia o ciclo se já for o mesmo LED

    desligarLeds();
    ledAtivo = pino;
    estadoLed = true;
    ultimoToggle = millis();
    digitalWrite(ledAtivo, HIGH);
}

void iniciarIndicadores() {
    pinMode(LED_VERDE, OUTPUT);
    pinMode(LED_AMARELO, OUTPUT);
    pinMode(LED_VERMELHO, OUTPUT);
    desligarLeds();
}

void desligarLeds() {
    ledAtivo = -1;
    estadoLed = false;
    digitalWrite(LED_VERDE, LOW);
    digitalWrite(LED_AMARELO, LOW);
    digitalWrite(LED_VERMELHO, LOW);
}

void ledNormal()  { definirLedAtivo(LED_VERDE); }
void ledAtencao() { definirLedAtivo(LED_AMARELO); }
void ledAlerta()  { definirLedAtivo(LED_VERMELHO); }

void atualizarLeds() {
    if (ledAtivo == -1) return;

    unsigned long agora = millis();
    if (agora - ultimoToggle >= INTERVALO_PISCA) {
        ultimoToggle = agora;
        estadoLed = !estadoLed;
        digitalWrite(ledAtivo, estadoLed ? HIGH : LOW);
    }
}