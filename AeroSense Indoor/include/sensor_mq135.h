#ifndef SENSOR_MQ_H
#define SENSOR_MQ_H

struct LeituraMQ {
    int adc;
    float vOut;
    float vReal;
    float rs;
    float ratio;
    float nh3PPM;
};

void iniciarMQ();
int lerMQADC();
LeituraMQ lerDadosMQ();
float lerCO2PPM();

#endif