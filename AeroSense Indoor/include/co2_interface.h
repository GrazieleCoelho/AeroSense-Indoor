#ifndef CO2_INTERFACE_H
#define CO2_INTERFACE_H

// Chamado pela futura rotina de leitura de um sensor de CO2 calibrado.
// Nao encaminhar para esta funcao o retorno de lerAmoniaPPM().
void registrarLeituraCO2(float ppm);

#endif
