#include <Arduino.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <math.h>

#include "lcd.h"
#include "config.h"

static LiquidCrystal_I2C lcd(LCD_ADDR, LCD_COLUNAS, LCD_LINHAS);

static void escreverLinha(byte linha, const char* texto) {
    lcd.setCursor(0, linha);

    byte coluna = 0;
    while (texto && texto[coluna] != '\0' && coluna < LCD_COLUNAS) {
        lcd.print(texto[coluna]);
        coluna++;
    }
    while (coluna < LCD_COLUNAS) {
        lcd.print(' ');
        coluna++;
    }
}

void iniciarLCD() {
    Wire.begin(LCD_SDA, LCD_SCL);

    Serial.println("Procurando LCD no barramento I2C...");
    bool encontrou = false;

    for (byte endereco = 1; endereco < 127; endereco++) {
        Wire.beginTransmission(endereco);
        if (Wire.endTransmission() == 0) {
            Serial.printf("Dispositivo I2C encontrado no endereco: 0x%02X\n", endereco);
            encontrou = true;
        }
    }

    if (!encontrou) {
        Serial.println("ERRO: nenhum dispositivo I2C encontrado. Verifique SDA, SCL, VCC e GND.");
    }

    lcd.init();
    lcd.backlight();
    lcd.clear();

    escreverLinha(0, "AeroSense Indoor");
    escreverLinha(1, "Inicializando...");
    delay(1200);
    lcd.clear();
}

void atualizarLCD(float temperatura, const char* estado, int adc) {
    (void)adc;
    atualizarLCDUnico(temperatura, NAN, false, NAN, estado);
}

void atualizarLCDUnico(
    float temperatura,
    float nh3PPM,
    bool co2Disponivel,
    float co2PPM,
    const char* estado
) {
    char strTemp[12];
    char strNH3[12];
    char strCO2[12];
    char linha0[24];
    char linha1[24];

    // Linha 0: "T:27.5C NORMAL  " (max 16 caracteres)
    if (isfinite(temperatura)) {
        snprintf(strTemp, sizeof(strTemp), "T:%4.1fC", temperatura);
    } else {
        snprintf(strTemp, sizeof(strTemp), "T:--.-C");
    }

    snprintf(linha0, sizeof(linha0), "%s %s", strTemp, estado ? estado : "AGUARD.");

    // Linha 1: "NH: 4.2 CO2: ---" ou "NH: 120 CO2:1500" (exatos 16 caracteres)
    if (!isfinite(nh3PPM)) {
        snprintf(strNH3, sizeof(strNH3), "NH:--.-");
    } else if (nh3PPM >= 100.0f) {
        snprintf(strNH3, sizeof(strNH3), "NH:%4.0f", nh3PPM);
    } else {
        snprintf(strNH3, sizeof(strNH3), "NH:%4.1f", nh3PPM);
    }

    if (co2Disponivel && isfinite(co2PPM)) {
        snprintf(strCO2, sizeof(strCO2), "CO2:%4.0f", co2PPM);
    } else {
        snprintf(strCO2, sizeof(strCO2), "CO2: ---");
    }

    snprintf(linha1, sizeof(linha1), "%s %s", strNH3, strCO2);

    escreverLinha(0, linha0);
    escreverLinha(1, linha1);
}

void mensagemLCD(const char* linha1, const char* linha2) {
    escreverLinha(0, linha1 ? linha1 : "");
    escreverLinha(1, linha2 ? linha2 : "");
}