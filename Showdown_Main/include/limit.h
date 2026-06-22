#define LIMIT_SWITCH_PIN  32 // Connect switch between this pin and GND

void init_limit_switch(void) {
    gpio_reset_pin((gpio_num_t)LIMIT_SWITCH_PIN);
    gpio_set_direction((gpio_num_t)LIMIT_SWITCH_PIN, GPIO_MODE_INPUT);
    // Enable internal pull-up so the pin stays HIGH (1) normally, 
    // and drops to LOW (0) when the player hits the switch.
    gpio_set_pull_mode((gpio_num_t)LIMIT_SWITCH_PIN, GPIO_PULLUP_ONLY); 
}

#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/gpio.h"
#include "esp_rom_sys.h"

// Hardware Assignments (Adding the Left Limit Switch)
#define STEP_PIN          14
#define DIR_PIN           13
#define LEFT_LIMIT_PIN    22 // NEW: Connect Left Limit Switch here and to GND

void init_homing_hardware(void) {
    // Stepper Outputs
    gpio_reset_pin((gpio_num_t)STEP_PIN);
    gpio_reset_pin((gpio_num_t)DIR_PIN);
    gpio_set_direction((gpio_num_t)STEP_PIN, GPIO_MODE_OUTPUT);
    gpio_set_direction((gpio_num_t)DIR_PIN, GPIO_MODE_OUTPUT);

    // Left Limit Switch Input with internal pull-up
    gpio_reset_pin((gpio_num_t)LEFT_LIMIT_PIN);
    gpio_set_direction((gpio_num_t)LEFT_LIMIT_PIN, GPIO_MODE_INPUT);
    gpio_set_pull_mode((gpio_num_t)LEFT_LIMIT_PIN, GPIO_PULLUP_ONLY); 
}

// Low-level single stepping helper function
void step_once(int direction, uint32_t delay_us) {
    gpio_set_level((gpio_num_t)DIR_PIN, direction);
    gpio_set_level((gpio_num_t)STEP_PIN, 1);
    esp_rom_delay_us(delay_us);
    gpio_set_level((gpio_num_t)STEP_PIN, 0);
    esp_rom_delay_us(delay_us);
}

// --- THE CALIBRATION FUNCTION ---
void home_stepper_axis(void) {
    printf("🤖 Initializing Homing Sequence... Moving to Left Limit.\n");

    // Check if the player is ALREADY sitting on the switch at startup
    // (0 means pressed because it's active-low)
    if (gpio_get_level((gpio_num_t)LEFT_LIMIT_PIN) == 0) {
        printf("⚠️ Already at Left Boundary! Backing off slightly first...\n");
        // Move right (direction 1) for 40 steps to clear the switch activation area
        for (int i = 0; i < 40; i++) {
            step_once(1, 1000);
        }
        // Small delay to let the mechanical switch spring snap back open
        esp_rom_delay_us(100000); 
    }

    // Keep stepping Left (direction 0) until the switch pin drops to 0
    while (gpio_get_level((gpio_num_t)LEFT_LIMIT_PIN) == 1) {
        // Step slowly at 1200us phase delay for a safe, high-torque crawl
        step_once(0, 1200); 
        
        // Feed the watchdog timer occasionally if the rail is incredibly long
        esp_rom_delay_us(10); 
    }

    printf("🎯 Left Limit Switch Triggered! Zero Position Set.\n");

    // Optional: Move 20 steps to the right so the game doesn't start 
    // jammed tightly against the rubber bumper cushion
    for (int i = 0; i < 20; i++) {
        step_once(1, 1000);
    }
    
    printf("⚙️ Calibration Complete. Player position aligned!\n");
}