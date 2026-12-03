#include <Arduino.h>
#include "buzzer.h"
#include "config.h"

static bool alarmeAcionado = false;
static bool tocando = false;
static unsigned long inicioToque = 0;
constexpr unsigned long DURACAO_TOQUE = 5000; // 5 segundos

void iniciarBuzzer() {
    pinMode(BUZZER_PIN, OUTPUT);
    buzzerDesligar();
}

void buzzerLigar() {
    if (alarmeAcionado) return; 

    alarmeAcionado = true;
    tocando = true;
    inicioToque = millis();
    tone(BUZZER_PIN, 2000);
}

void buzzerDesligar() {
    alarmeAcionado = false;
    tocando = false;
    noTone(BUZZER_PIN);
    pinMode(BUZZER_PIN, OUTPUT);
    digitalWrite(BUZZER_PIN, LOW);
}

void atualizarBuzzer() {
    if (tocando && (millis() - inicioToque >= DURACAO_TOQUE)) {
        tocando = false;
        noTone(BUZZER_PIN);
        pinMode(BUZZER_PIN, OUTPUT);
        digitalWrite(BUZZER_PIN, LOW);
    }
}

void buzzerAlerta() {
    tone(BUZZER_PIN, 2000);
    delay(200);
    noTone(BUZZER_PIN);
    pinMode(BUZZER_PIN, OUTPUT);
    digitalWrite(BUZZER_PIN, LOW);
    delay(200);
}