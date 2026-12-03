
#ifndef SENSOR_MQ135_H
#define SENSOR_MQ135_H

struct LeituraMQ {
    int adc;
    float vOut;
    float vReal;
    float rs;
    float ratio;
    float co2PPM;
};

void iniciarMQ();
int lerMQADC();

LeituraMQ lerDadosMQ();

float lerCO2PPM();

#endif
