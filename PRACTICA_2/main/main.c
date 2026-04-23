#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "practica.h"

void app_main(void) {
    EstadoApp_t mi_estado_app = {
        .pulso_conteo = 0,
        .tiempo_anterior = 0,
        .tiempo_diferencia = 0,
        .nuevo_pulso = false
    };

    init_interrupciones(&mi_estado_app); 
    init_adc();
    init_pwm();
    init_leds(); 

    while(1) {
        // Si la interrupción detectó un pulso válido, lo imprimimos aquí
        if (mi_estado_app.nuevo_pulso) {
            printf("\n---> [INTERRUPCION] Pulso: %lu | Tiempo pasado: %lld us <---\n\n", 
                    mi_estado_app.pulso_conteo, mi_estado_app.tiempo_diferencia);
            mi_estado_app.nuevo_pulso = false; // Bajamos la bandera
        }

        procesar_adc_y_pwm();
        vTaskDelay(pdMS_TO_TICKS(500)); // Se ejecuta cada medio segundo
    }
}