# AeroSense Indoor — atualização da classificação ambiental

## O que foi atualizado

- A classificação antiga baseada em `FRIO`, `NORMAL` e `QUENTE` foi substituída pelos critérios da tabela de nove cenários.
- O NTC continua sendo o sensor de temperatura ativo nesta etapa.
- O LM35 permanece no projeto para uma futura etapa de validação, mas não é usado para classificar o ambiente.
- Os LEDs continuam com o comportamento de piscar implementado no módulo `indicators.cpp`.
- O buzzer é acionado quando o nível é vermelho, conforme a lógica do módulo atual.
- Foi criada a interface `registrarLeituraCO2(float ppm)` em `include/co2_interface.h` para receber, futuramente, uma leitura de CO2 já calibrada.
- A página web foi atualizada para mostrar temperatura NTC, CO2, classificação, mensagem e as referências de 29 °C e 32 °C no gráfico.
- A tela LCD continua mostrando a temperatura e o estado atual.

## Importante sobre o CO2 e o MQ-135

A leitura de concentração de CO2 permanece desabilitada porque ainda não existe uma leitura de CO2 integrada e calibrada no programa. O código `lerAmoniaPPM()` do módulo MQ-135 usa uma curva experimental identificada como NH3 (amônia); portanto, esse valor não deve ser interpretado como CO2.

Enquanto não houver uma fonte de CO2 apropriada e calibrada:

- Para temperatura até 32 °C, o sistema mostra `AGUARDANDO CO2` e mantém os LEDs apagados, pois os casos da tabela dependem da concentração de CO2.
- Para temperatura acima de 32 °C, o sistema aciona o vermelho por excesso de temperatura. O número do caso fica indeterminado até existir a leitura de CO2.

## Limites aplicados

- Temperatura: até 29 °C; acima de 29 °C até 32 °C; acima de 32 °C.
- CO2: até 1000 ppm; acima de 1000 ppm até 1500 ppm; acima de 1500 ppm.

Os limites foram organizados sem sobreposição: 29 °C pertence à primeira faixa; 32 °C pertence à segunda; 1000 ppm pertence à primeira faixa de CO2; 1500 ppm pertence à segunda.

## Arquivos principais alterados

- `include/config.h`
- `include/lcd.h`
- `include/pagina.h`
- `include/sensor_mq135.h`
- `src/main.cpp`
- `src/lcd.cpp`
- `src/sensor_lm35.cpp`
- `src/sensor_mq135.cpp`

Os módulos de LEDs, NTC e buzzer foram preservados, mantendo os pinos e a estrutura original.
