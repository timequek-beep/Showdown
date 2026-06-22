#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/gpio.h"
#include "esp_rom_sys.h"

// Define your ESP32 GPIO Pins
#define STEP_PIN    14  // Connected to STP on DRV8825
#define DIR_PIN     13  // Connected to DIR on DRV8825
#define LBUTTON     
#define RBUTTON
//#define M0_PIN      26  // Connected to M0
//#define M1_PIN      25  // Connected to M1
//#define M2_PIN      33  // Connected to M2

// Motor specs
const int STEPS_PER_REV = 200;

void init_stepper_pins(void) {
    // Reset and configure all pins as output
    gpio_reset_pin(STEP_PIN);
    gpio_reset_pin(DIR_PIN);
    //gpio_reset_pin(M0_PIN);
    //gpio_reset_pin(M1_PIN);
    //gpio_reset_pin(M2_PIN);

    gpio_set_direction(STEP_PIN, GPIO_MODE_OUTPUT);
    gpio_set_direction(DIR_PIN, GPIO_MODE_OUTPUT);
    //gpio_set_direction(M0_PIN, GPIO_MODE_OUTPUT);
    //gpio_set_direction(M1_PIN, GPIO_MODE_OUTPUT);
    //gpio_set_direction(M2_PIN, GPIO_MODE_OUTPUT);

    // Set Full-Step Mode (M0, M1, M2 all LOW)
    //gpio_set_level(M0_PIN, 0);
    //gpio_set_level(M1_PIN, 0);
    //gpio_set_level(M2_PIN, 0);
}

// Function to move a specific number of steps with a delay in microseconds
void move_steps(int steps, int direction, uint32_t delay_us) {
    gpio_set_level(DIR_PIN, direction); // 1 = CW, 0 = CCW
    
    for (int i = 0; i < steps; i++) {
        gpio_set_level(STEP_PIN, 1);
        esp_rom_delay_us(delay_us); // High-precision hardware timer delay
        gpio_set_level(STEP_PIN, 0);
        esp_rom_delay_us(delay_us);
    }
}

void app_main(void) {
    init_stepper_pins();
    
    printf("Starting DRV8825 ESP-IDF Stepper Control...\n");

    while (1) {
        // Spin Clockwise 1 full turn (200 steps), 1000us phase delay
        printf("Moving Clockwise...\n");
        move_steps(STEPS_PER_REV, 1, 2000);
        vTaskDelay(pdMS_TO_TICKS(1000)); // Pause for 1 second safely using FreeRTOS

        // Spin Counter-Clockwise 1 full turn
        //printf("Moving Counter-Clockwise...\n");
        //move_steps(STEPS_PER_REV, 0, 1000);
        //vTaskDelay(pdMS_TO_TICKS(1000)); // Pause for 1 second safely using FreeRTOS
    }
}