#ifndef CONFIG_H
#define CONFIG_H

// ============================================================
// PINOUT ESP32 - AEROSENSE INDOOR
// ============================================================

#define PINO_NTC          34  // ADC1 - NTC 10k
#define PINO_LM35         35  // ADC1 - LM35
#define PINO_MQ           32  // ADC1 - saida analogica do MQ-135

// LEDs indicadores
#define LED_VERDE         25
#define LED_AMARELO       26
#define LED_VERMELHO      27

// Buzzer
#define BUZZER_PIN        14

// LCD 16x2 com interface I2C
#define LCD_SDA           21
#define LCD_SCL           22
#define LCD_ADDR          0x3B
#define LCD_COLUNAS       16
#define LCD_LINHAS        2

// ============================================================
// INTERVALOS E CRITERIOS DE CLASSIFICACAO
// ============================================================

#define INTERVALO_LEITURA           1000UL
#define INTERVALO_TROCA_TELA_LCD    2500UL

// Limites de temperatura (tabela de cenarios)
#define LIMITE_TEMP_IDEAL           29.0f
#define LIMITE_TEMP_CRITICA         32.0f

// Limites de CO2 (tabela de cenarios)
#define LIMITE_CO2_BAIXO_PPM        1000.0f
#define LIMITE_CO2_ALTO_PPM         1500.0f

// ============================================================
// PARAMETROS DO NTC 10k - Beta 3950
// Divisor: 3,3 V -> resistor fixo (10k) -> ADC -> NTC -> GND
// ============================================================

#define RESISTOR_NTC                10000.0f
#define RESISTENCIA_NOMINAL         10000.0f
#define TEMPERATURA_NOMINAL         298.15f
#define BETA_NTC                    3950.0f


// ============================================================
// PARAMETROS DO MQ-135 (CO2)
// ============================================================

// Fator de correcao do divisor de tensao
#define MQ_DIVISOR_FATOR            2.0f

// Coeficientes da calibracao experimental de CO2
#define CO2_COEF_ANGULAR            7575.76f
#define CO2_COEF_LINEAR            -845.06f

// Limites experimentais de concentracao (ppm)
#define LIMITE_CO2_ATENCAO_PPM      800.0f
#define LIMITE_CO2_ALERTA_PPM       1200.0f

#endif // CONFIG_H