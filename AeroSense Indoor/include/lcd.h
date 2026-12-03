#ifndef LCD_H
#define LCD_H

void iniciarLCD();
void atualizarLCD(float temperatura, const char* estado, int adc);
void atualizarLCDUnico(
    float temperatura,
    float nh3PPM,
    bool co2Disponivel,
    float co2PPM,
    const char* estado
);
void mensagemLCD(const char* linha1, const char* linha2);

#endif