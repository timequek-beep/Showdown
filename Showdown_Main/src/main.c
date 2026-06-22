#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/gpio.h"
#include "esp_rom_sys.h"
#include "esp_log.h"
/*
#include "OUT.h"
#include "limit.h"
*/
#define STEP_PIN    14
#define DIR_PIN     13
#define LEFT_PIN    25
#define RIGHT_PIN   26
#define IR_REC_PIN  33
#define RMT_RESOLUTION_HZ      1000000 // 1MHz resolution, 1 tick = 1us
#define RMT_MEM_BLOCK_SYMBOLS  64
#define IR_MIT_PIN  27
#define LIMIT_SWITCH_PIN  32
static const char *TAG = "COMBINED_APP";

volatile int player_health = 10;

void init_ir_simple(void) {
    gpio_reset_pin(IR_REC_PIN);
    gpio_set_direction(IR_REC_PIN, GPIO_MODE_INPUT);
    gpio_set_pull_mode(IR_REC_PIN, GPIO_PULLUP_ONLY);
}
/*
void init_limit_switch(void) {
    gpio_reset_pin(LIMIT_SWITCH_PIN);
    gpio_set_direction(LIMIT_SWITCH_PIN, GPIO_MODE_INPUT);
    // Enable internal pull-up so the pin stays HIGH (1) normally, 
    // and drops to LOW (0) when the player hits the switch.
    gpio_set_pull_mode(LIMIT_SWITCH_PIN, GPIO_PULLUP_ONLY); 
}
*/

void init_stepper_pins(void) {
    gpio_reset_pin(STEP_PIN);
    gpio_reset_pin(DIR_PIN);
    gpio_set_direction(STEP_PIN, GPIO_MODE_OUTPUT);
    gpio_set_direction(DIR_PIN, GPIO_MODE_OUTPUT);
    
    gpio_reset_pin(LEFT_PIN);
    gpio_reset_pin(RIGHT_PIN);
    gpio_set_direction(LEFT_PIN, GPIO_MODE_INPUT);
    gpio_set_direction(RIGHT_PIN, GPIO_MODE_INPUT);
    
    // THE FIX: Activate internal PULL-UP resistors for your 2-wire GND buttons
    gpio_set_pull_mode(LEFT_PIN, GPIO_PULLUP_ONLY);
    gpio_set_pull_mode(RIGHT_PIN, GPIO_PULLUP_ONLY);
}

void move_steps(int steps, int direction, uint32_t delay_us) {
    gpio_set_level(DIR_PIN, direction); // You only need to set direction once!
    
    for (int i = 0; i < steps; i++) {
        gpio_set_level(STEP_PIN, 1);
        esp_rom_delay_us(delay_us);
        gpio_set_level(STEP_PIN, 0);
        esp_rom_delay_us(delay_us);
    }
}
/*
void ir_emit(void *pvParameters)
{
    gpio_reset_pin(IR_MIT_PIN);
    gpio_set_direction(IR_MIT_PIN, GPIO_MODE_OUTPUT);
    // Set the pin to Active High (Constant 3.3V)
    gpio_set_level(IR_MIT_PIN, 1);
    while (1) {
        vTaskDelay(portMAX_DELAY); 
    }
}

void ir_rec(void *pvParameters) {
    init_ir_simple();
    int t = 0;
    printf("IR Receiver is working");
    while (1) {
        // If the pin drops to 0, it means an IR blast is actively hitting the sensor
        if (gpio_get_level(IR_REC_PIN) == 0) {
            printf("IR Signal Detected! %d\n", t++);
            vTaskDelay(pdMS_TO_TICKS(200)); //Debounce delay
        }
        // Check the pin every 10ms
        vTaskDelay(pdMS_TO_TICKS(10));
    }
}
*/
void movement_main(void *pvParameters){
    init_stepper_pins();
    printf("Showdown Machine is starting...\n");

    while (1) {
        if (gpio_get_level(RIGHT_PIN) == 0) 
        {
            // Move 10 steps at a time for smooth continuous motion, no printf lag
            move_steps(10, 1, 1000); 
        }
        else if (gpio_get_level(LEFT_PIN) == 0)
        {
            move_steps(10, 0, 1000);
        }
        
        vTaskDelay(pdMS_TO_TICKS(10)); // Safe FreeRTOS yield
    }
}

void app_main(void) {
    ESP_LOGI(TAG, "System Booting... Launching FreeRTOS tasks.");
    //xTaskCreatePinnedToCore(ir_emit, "LED_Task", 2048, NULL, 1, NULL, 0);
    //xTaskCreatePinnedToCore(ir_rec, "IR_Task", 4096, NULL, 2, NULL, 0);
    xTaskCreatePinnedToCore(movement_main, "Motor_Movement", 4096, NULL, 3, NULL, 1); 
}