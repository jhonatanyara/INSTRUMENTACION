#include "practica.h"
#include "freertos/FreeRTOS.h"
#include "driver/gpio.h"
#include "esp_adc/adc_oneshot.h" 
#include "driver/ledc.h"
#include "esp_timer.h"
#include <stdio.h>

static adc_oneshot_unit_handle_t adc1_handle;
static int angulo_actual = 90; // Guarda el ángulo estimado del servo

// --- PUNTO 1 y 2: INTERRUPCIONES Y TIMERS ---
// --- PUNTO 1 y 2: INTERRUPCIONES Y TIMERS ---
static void IRAM_ATTR gpio_isr_handler(void* arg) {
    EstadoApp_t *estado = (EstadoApp_t *)arg;
    uint32_t tiempo_actual = esp_timer_get_time(); // Timer en microsegundos
    
    // Antirrebote (Debounce) por software de 200ms
    if ((tiempo_actual - estado->tiempo_anterior) > 200000) { 
        estado->pulso_conteo++;
        estado->tiempo_diferencia = (tiempo_actual - estado->tiempo_anterior);
        estado->tiempo_anterior = tiempo_actual;
        estado->nuevo_pulso = true; // Levantamos la bandera para que el 'main' imprima
    }
}

void init_interrupciones(EstadoApp_t *estado) {
    gpio_config_t io_conf = {
        .intr_type = GPIO_INTR_POSEDGE,
        .pin_bit_mask = (1ULL << PIN_BOTON),
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = 1 // Pull-up interno activado
    };
    gpio_config(&io_conf);
    gpio_install_isr_service(0);
    gpio_isr_handler_add(PIN_BOTON, gpio_isr_handler, (void*)estado);
}

void init_leds(void) {
    gpio_reset_pin(PIN_LED_1);
    gpio_set_direction(PIN_LED_1, GPIO_MODE_OUTPUT);
    gpio_reset_pin(PIN_LED_2);
    gpio_set_direction(PIN_LED_2, GPIO_MODE_OUTPUT);
}

void init_adc(void) {
    adc_oneshot_unit_init_cfg_t init_config1 = {
        .unit_id = ADC_UNIT_1,
    };
    adc_oneshot_new_unit(&init_config1, &adc1_handle);

    adc_oneshot_chan_cfg_t config = {
        .bitwidth = ADC_BITWIDTH_12,
        .atten = ADC_ATTEN_DB_12,
    };
    adc_oneshot_config_channel(adc1_handle, ADC_CHANNEL_6, &config); 
    adc_oneshot_config_channel(adc1_handle, ADC_CHANNEL_7, &config); 
}

void init_pwm(void) {
    ledc_timer_config_t ledc_timer = {
        .speed_mode = LEDC_LOW_SPEED_MODE,
        .duty_resolution = LEDC_TIMER_13_BIT,
        .timer_num = LEDC_TIMER_0,
        .freq_hz = 50 // Frecuencia de 50Hz para el Servo
    };
    ledc_timer_config(&ledc_timer);

    ledc_channel_config_t ledc_channel = {
        .gpio_num = PIN_SERVO,
        .speed_mode = LEDC_LOW_SPEED_MODE,
        .channel = LEDC_CHANNEL_0,
        .timer_sel = LEDC_TIMER_0,
        .duty = 0
    };
    ledc_channel_config(&ledc_channel);
}

// --- PUNTO 3 y 4: LECTURA A/D, ALARMAS LED Y CONTROL PWM ---
void procesar_adc_y_pwm(void) {
    int ldr1_raw = 0;
    int ldr2_raw = 0;

    adc_oneshot_read(adc1_handle, ADC_CHANNEL_6, &ldr1_raw);
    adc_oneshot_read(adc1_handle, ADC_CHANNEL_7, &ldr2_raw);

    // Evitar división por cero
    if (ldr1_raw == 0) ldr1_raw = 1;
    if (ldr2_raw == 0) ldr2_raw = 1;

    // Calcular resistencia de cada sensor (Divisor de tensión con 10k)
    float r_ldr1 = 10000.0 * ((4095.0 / (float)ldr1_raw) - 1.0);
    float r_ldr2 = 10000.0 * ((4095.0 / (float)ldr2_raw) - 1.0);

    // Determinar posición del foco, encender Alarmas (LEDs) y mover Servo
    const char* posicion_foco = "Centro";

    if (ldr1_raw > (ldr2_raw + 150)) {
        gpio_set_level(PIN_LED_1, 1); // Enciende Alarma LDR 1
        gpio_set_level(PIN_LED_2, 0); // Apaga Alarma LDR 2
        posicion_foco = "Izquierda (LDR1)";
        angulo_actual = 180;
        ledc_set_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0, 800); // Mueve a 180°
        
    } else if (ldr2_raw > (ldr1_raw + 150)) {
        gpio_set_level(PIN_LED_1, 0); // Apaga Alarma LDR 1
        gpio_set_level(PIN_LED_2, 1); // Enciende Alarma LDR 2
        posicion_foco = "Derecha (LDR2)";
        angulo_actual = 90;
        ledc_set_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0, 400); // Mueve a 90°
        
    } else {
        gpio_set_level(PIN_LED_1, 0); // Sin alarma
        gpio_set_level(PIN_LED_2, 0); // Sin alarma
        posicion_foco = "Balanceado";
    }
    
    ledc_update_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0);

    // Imprimir toda la información solicitada
    printf("Foco: %-16s | Angulo Servo: %d grados | R1: %7.2f Ohms | R2: %7.2f Ohms\n", 
            posicion_foco, angulo_actual, r_ldr1, r_ldr2);
}
