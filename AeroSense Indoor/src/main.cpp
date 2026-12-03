#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <math.h>

#include "config.h"
#include "sensor_ntc.h"
#include "sensor_lm35.h"
#include "sensor_mq135.h"
#include "indicators.h"
#include "buzzer.h"
#include "lcd.h"
#include "pagina.h"
#include "co2_interface.h"

// ============================================================
// REDE WI-FI DO ESP32 (ACCESS POINT)
// ============================================================

const char* WIFI_SSID = "AeroSense_ESP32";
const char* WIFI_PASS = "12345678";

WebServer server(80);

// ============================================================
// VARIAVEIS DE MEDICAO
// ============================================================

int ntcADC = 0;
float tempNTC = NAN;

int lm35ADC = 0;
float tempLM35 = NAN;

// Temperatura combinada (Sensor Fusion NTC + LM35 com fallback)
float temperaturaC = NAN;

// Sensor MQ-135 (Amonia - NH3)
LeituraMQ dadosMQ = {0, NAN, NAN, NAN, NAN, NAN};

// Interface pronta para sensor de CO2 calibrado
float co2PPM = NAN;
bool co2Disponivel = false;

unsigned long ultimaLeitura = 0;

// ============================================================
// ESTADO DA CLASSIFICACAO
// ============================================================

enum NivelAlerta {
    NIVEL_AGUARDANDO,
    NIVEL_INVALIDO,
    NIVEL_VERDE,
    NIVEL_AMARELO,
    NIVEL_VERMELHO
};

NivelAlerta nivelAtual = NIVEL_AGUARDANDO;
int casoAtual = 0;

const char* statusAtual = "INIC.";
const char* mensagemAtual = "Inicializando sensores.";

// Mantem compatibilidade de cores com o pagina.h
const char* obterNivelWeb() {
    switch (nivelAtual) {
        case NIVEL_VERDE:    return "VERDE";
        case NIVEL_AMARELO:  return "AMARELO";
        case NIVEL_VERMELHO: return "VERMELHO";
        case NIVEL_INVALIDO: return "INVALIDO";
        default:             return "AGUARDANDO";
    }
}

// ============================================================
// APLICACAO DAS SAIDAS (SONORO SO PARA TEMP CRITICA OU GAS)
// ============================================================

void aplicarSaidas() {
    switch (nivelAtual) {
        case NIVEL_VERDE:
            ledNormal();
            buzzerDesligar();
            break;

        case NIVEL_AMARELO:
            ledAtencao();
            buzzerDesligar();
            break;

        case NIVEL_VERMELHO:
            ledAlerta();
            buzzerLigar();
            break;

        case NIVEL_INVALIDO:
        case NIVEL_AGUARDANDO:
        default:
            desligarLeds();
            buzzerDesligar();
            break;
    }
}

void atualizarDisplay() {
    atualizarLCDUnico(
        temperaturaC,
        dadosMQ.nh3PPM,
        co2Disponivel,
        co2PPM,
        statusAtual
    );
}

// ============================================================
// CLASSIFICACAO AMBIENTAL (TEMP + AMONIA + 9 CENARIOS DE CO2)
// ============================================================

void classificarAmbiente() {
    casoAtual = 0;

    const bool tempValida = isfinite(temperaturaC);
    const bool nh3Valido = isfinite(dadosMQ.nh3PPM);
    const bool co2Valido = co2Disponivel && isfinite(co2PPM) && (co2PPM >= 0.0f);

    if (!tempValida && !nh3Valido && !co2Valido) {
        nivelAtual = NIVEL_INVALIDO;
        statusAtual = "INVALIDO";
        mensagemAtual = "Verifique os sensores conectados.";
        aplicarSaidas();
        return;
    }

    const bool tempCritica = tempValida && (temperaturaC > LIMITE_TEMP_CRITICA);
    const bool tempAtencao = tempValida && (temperaturaC > LIMITE_TEMP_IDEAL);

    const bool nh3Critico  = nh3Valido && (dadosMQ.nh3PPM >= LIMITE_AMONIA_PPM);
    const bool nh3Atencao  = nh3Valido && (dadosMQ.nh3PPM >= LIMITE_AMONIA_ATENCAO_PPM);

    // 1) Se o CO2 estiver ativo, aplica a tabela completa dos 9 cenarios
    if (tempValida && co2Valido) {
        if (tempCritica) {
            nivelAtual = NIVEL_VERMELHO;
            statusAtual = "ALERTA";
            if (co2PPM <= LIMITE_CO2_BAIXO_PPM) {
                casoAtual = 7;
                mensagemAtual = "Calor excessivo! Resfriar o ambiente.";
            } else if (co2PPM <= LIMITE_CO2_ALTO_PPM) {
                casoAtual = 8;
                mensagemAtual = "Calor alto e CO2 elevado. Ventilar!";
            } else {
                casoAtual = 9;
                mensagemAtual = "Alerta critico! Ventilar o ambiente.";
            }
        } else if (temperaturaC <= LIMITE_TEMP_IDEAL) {
            if (co2PPM <= LIMITE_CO2_BAIXO_PPM) {
                casoAtual = 1;
                nivelAtual = NIVEL_VERDE;
                statusAtual = "NORMAL";
                mensagemAtual = "Ambiente ideal.";
            } else if (co2PPM <= LIMITE_CO2_ALTO_PPM) {
                casoAtual = 2;
                nivelAtual = NIVEL_AMARELO;
                statusAtual = "ATENCAO";
                mensagemAtual = "CO2 moderado. Abrir janelas/portas.";
            } else {
                casoAtual = 3;
                nivelAtual = NIVEL_VERMELHO;
                statusAtual = "ALERTA";
                mensagemAtual = "CO2 alto! Ventilar e reduzir lotacao.";
            }
        } else {
            if (co2PPM <= LIMITE_CO2_BAIXO_PPM) {
                casoAtual = 4;
                nivelAtual = NIVEL_AMARELO;
                statusAtual = "ATENCAO";
                mensagemAtual = "Calor moderado. Ligar ventilacao.";
            } else if (co2PPM <= LIMITE_CO2_ALTO_PPM) {
                casoAtual = 5;
                nivelAtual = NIVEL_AMARELO;
                statusAtual = "ATENCAO";
                mensagemAtual = "Atencao: ventilar e refrescar sala.";
            } else {
                casoAtual = 6;
                nivelAtual = NIVEL_VERMELHO;
                statusAtual = "ALERTA";
                mensagemAtual = "Ar abafado! Renovar ar imediatamente.";
            }
        }

        // Eleva severidade caso haja presenca de amonia (NH3)
        if (nh3Critico) {
            nivelAtual = NIVEL_VERMELHO;
            statusAtual = "ALERTA";
            mensagemAtual = "Presenca critica de amonia (NH3)! Ventilar.";
        } else if (nh3Atencao && nivelAtual == NIVEL_VERDE) {
            nivelAtual = NIVEL_AMARELO;
            statusAtual = "ATENCAO";
            mensagemAtual = "Amonia moderada detectada. Ventilar.";
        }

        aplicarSaidas();
        return;
    }

    // 2) Modo atual (sem CO2 conectado): opera com Temperatura (NTC/LM35) + Amonia (MQ-135)
    if (tempCritica && nh3Critico) {
        nivelAtual = NIVEL_VERMELHO;
        statusAtual = "ALERTA";
        mensagemAtual = "Calor critico e amonia detectada!";
    } else if (nh3Critico) {
        nivelAtual = NIVEL_VERMELHO;
        statusAtual = "ALERTA";
        mensagemAtual = "Presenca critica de amonia (NH3)! Ventilar.";
    } else if (tempCritica) {
        nivelAtual = NIVEL_VERMELHO;
        statusAtual = "ALERTA";
        mensagemAtual = "Calor excessivo! Resfriar o ambiente.";
    } else if (tempAtencao || nh3Atencao) {
        nivelAtual = NIVEL_AMARELO;
        statusAtual = "ATENCAO";
        mensagemAtual = nh3Atencao
            ? "Presenca moderada de amonia. Ventilar."
            : "Calor moderado. Ligar ventilacao.";
    } else if (tempValida) {
        nivelAtual = NIVEL_VERDE;
        statusAtual = "NORMAL";
        mensagemAtual = "Temperatura e NH3 normais (aguardando CO2).";
    } else {
        nivelAtual = NIVEL_INVALIDO;
        statusAtual = "INVALIDO";
        mensagemAtual = "Verifique sensores de temperatura.";
    }

    aplicarSaidas();
}

// ============================================================
// INTERFACE PARA A FUTURA LEITURA DE CO2
// ============================================================

void registrarLeituraCO2(float ppm) {
    if (isfinite(ppm) && ppm >= 0.0f) {
        co2PPM = ppm;
        co2Disponivel = true;
    } else {
        co2PPM = NAN;
        co2Disponivel = false;
    }

    classificarAmbiente();
    atualizarDisplay();
}

// ============================================================
// LEITURA DE TODOS OS SENSORES
// ============================================================

void lerSensores() {
    // 1. NTC
    ntcADC = lerNTC();
    tempNTC = converterTemperatura(ntcADC);

    // 2. LM35
    lm35ADC = lerLM35ADC();
    tempLM35 = lerTemperaturaLM35();

    // Fusao de sensores (Sensor Fusion) com redundancia automatica
    const bool ntcOK = isfinite(tempNTC);
    const bool lmOK = isfinite(tempLM35) && (tempLM35 > 0.0f && tempLM35 < 100.0f);

    if (ntcOK && lmOK) {
        temperaturaC = (tempNTC + tempLM35) / 2.0f;
    } else if (ntcOK) {
        temperaturaC = tempNTC;
    } else if (lmOK) {
        temperaturaC = tempLM35;
    } else {
        temperaturaC = NAN;
    }

    // 3. MQ-135 (Amonia - NH3)
    dadosMQ = lerDadosMQ();

    classificarAmbiente();
    atualizarDisplay();

    Serial.print("NTC_ADC:"); Serial.print(ntcADC);
    Serial.print(" | T_NTC:");
    if (ntcOK) Serial.print(tempNTC, 2); else Serial.print("INV");
    Serial.print(" | LM_ADC:"); Serial.print(lm35ADC);
    Serial.print(" | T_LM35:");
    if (lmOK) Serial.print(tempLM35, 2); else Serial.print("INV");

    Serial.print(" | T_Fusao:");
    if (isfinite(temperaturaC)) Serial.print(temperaturaC, 2); else Serial.print("INV");

    Serial.print(" | MQ_ADC:"); Serial.print(dadosMQ.adc);
    Serial.print(" | Vout:"); Serial.print(dadosMQ.vOut, 3);
    Serial.print("V | Vreal:"); Serial.print(dadosMQ.vReal, 3);
    Serial.print("V | Rs:");
    if (isfinite(dadosMQ.rs)) Serial.print(dadosMQ.rs, 1); else Serial.print("INV");

    Serial.print(" | NH3:");
    if (isfinite(dadosMQ.nh3PPM)) {
        Serial.print(dadosMQ.nh3PPM, 2);
        Serial.print("ppm");
    } else {
        Serial.print("INV");
    }

    Serial.print(" | Estado:"); Serial.println(statusAtual);
}

// ============================================================
// ROTAS DO SUPERVISORIO WEB
// ============================================================

void handleRoot() {
    server.send_P(200, "text/html", MAIN_PAGE);
}

void handleData() {
    const bool temperaturaValida = isfinite(temperaturaC);
    const bool leituraCO2Valida = co2Disponivel && isfinite(co2PPM);
    const bool nh3Valido = isfinite(dadosMQ.nh3PPM);
    const bool lm35Valido = isfinite(tempLM35);

    char json[640];
    snprintf(
        json,
        sizeof(json),
        "{\"ntc_adc\":%d,\"temperature_valid\":%s,\"temperature\":%.2f,"
        "\"ntc_temp\":%.2f,\"lm35_valid\":%s,\"lm35_temp\":%.2f,"
        "\"mq_adc\":%d,\"nh3_valid\":%s,\"nh3_ppm\":%.2f,"
        "\"co2_valid\":%s,\"co2_ppm\":%.1f,\"level\":\"%s\","
        "\"status\":\"%s\",\"scenario\":%d,\"message\":\"%s\"}",
        ntcADC,
        temperaturaValida ? "true" : "false",
        temperaturaValida ? temperaturaC : 0.0f,
        isfinite(tempNTC) ? tempNTC : 0.0f,
        lm35Valido ? "true" : "false",
        lm35Valido ? tempLM35 : 0.0f,
        dadosMQ.adc,
        nh3Valido ? "true" : "false",
        nh3Valido ? dadosMQ.nh3PPM : 0.0f,
        leituraCO2Valida ? "true" : "false",
        leituraCO2Valida ? co2PPM : 0.0f,
        obterNivelWeb(),
        statusAtual,
        casoAtual,
        mensagemAtual
    );

    server.send(200, "application/json", json);
}

// ============================================================
// AUTOTESTE DOS INDICADORES
// ============================================================

void executarAutoteste() {
    Serial.println("Iniciando autoteste dos LEDs e buzzer...");
    ledNormal();   delay(350);
    ledAtencao();  delay(350);
    ledAlerta();   delay(350);
    desligarLeds();
    buzzerAlerta();
    buzzerDesligar();
    Serial.println("Autoteste concluido.");
}

void handleTest() {
    server.send(200, "text/plain", "Autoteste executado");
    executarAutoteste();
    classificarAmbiente();
}

// ============================================================
// SETUP E LOOP
// ============================================================

void setup() {
    Serial.begin(115200);
    delay(300);

    iniciarNTC();
    iniciarLM35();
    iniciarMQ();
    iniciarIndicadores();
    iniciarBuzzer();
    buzzerAlerta();
    iniciarLCD();

    executarAutoteste();
    lerSensores();
    ultimaLeitura = millis();

    WiFi.mode(WIFI_AP);
    if (WiFi.softAP(WIFI_SSID, WIFI_PASS)) {
        Serial.println("Ponto de acesso iniciado.");
        Serial.print("SSID: "); Serial.println(WIFI_SSID);
        Serial.print("IP: ");   Serial.println(WiFi.softAPIP());
    } else {
        Serial.println("Erro ao iniciar o ponto de acesso Wi-Fi.");
    }

    server.on("/", HTTP_GET, handleRoot);
    server.on("/data", HTTP_GET, handleData);
    server.on("/test", HTTP_GET, handleTest);
    server.begin();
    Serial.println("Servidor HTTP iniciado.");
}

void loop() {
    server.handleClient();
    atualizarLeds();
    atualizarBuzzer();

    const unsigned long agora = millis();
    if (agora - ultimaLeitura >= INTERVALO_LEITURA) {
        ultimaLeitura = agora;
        lerSensores();
    }
}