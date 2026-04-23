#ifndef PRACTICA_H
#define PRACTICA_H

#include <stdint.h>
#include <stdbool.h> // Necesario para usar 'true' y 'false'

// Definición de pines
#define PIN_BOTON 4
#define PIN_LDR_1 34 // ADC1_CHANNEL_6
#define PIN_LDR_2 35 // ADC1_CHANNEL_7
#define PIN_SERVO 18
#define PIN_LED_1 21 // LED Alarma Izquierda
#define PIN_LED_2 22 // LED Alarma Derecha

// Estructura de estado
typedef struct {
    volatile uint32_t pulso_conteo;
    volatile int64_t tiempo_anterior;
    volatile int64_t tiempo_diferencia; // Guarda el tiempo calculado
    volatile bool nuevo_pulso;          // Bandera de aviso
} EstadoApp_t;

// Prototipos de funciones
void init_interrupciones(EstadoApp_t *estado);
void init_adc(void);
void init_pwm(void);
void init_leds(void);
void procesar_adc_y_pwm(void);

#endif // PRACTICA_H