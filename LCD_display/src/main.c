#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/gpio.h"
#include "esp_rom_sys.h"

#define LCD_RS_PIN   2
#define LCD_EN_PIN   4
#define LCD_D4_PIN   5
#define LCD_D5_PIN   18
#define LCD_D6_PIN   19
#define LCD_D7_PIN   23

#define BUZZER_PIN   26
#define LED_PIN      15

static void lcd_pulse_enable(void) {
    esp_rom_delay_us(1); 
    gpio_set_level((gpio_num_t)LCD_EN_PIN, 1);
    esp_rom_delay_us(100);
    gpio_set_level((gpio_num_t)LCD_EN_PIN, 0);
    esp_rom_delay_us(100);
}

// Sends 4 bits of data to the LCD screen
static void lcd_send_4bits(uint8_t value) {
    gpio_set_level((gpio_num_t)LCD_D4_PIN, (value >> 0) & 0x01);
    gpio_set_level((gpio_num_t)LCD_D5_PIN, (value >> 1) & 0x01);
    gpio_set_level((gpio_num_t)LCD_D6_PIN, (value >> 2) & 0x01);
    gpio_set_level((gpio_num_t)LCD_D7_PIN, (value >> 3) & 0x01);
    lcd_pulse_enable();
}

void lcd_send(uint8_t value, uint8_t mode) {
    gpio_set_level((gpio_num_t)LCD_RS_PIN, mode);
    
    // Send the first half, wait 200us to let the wire voltage settle
    lcd_send_4bits(value >> 4); 
    esp_rom_delay_us(200);       
    
    // Send the second half, wait 200us 
    lcd_send_4bits(value & 0x0F);
    esp_rom_delay_us(200);       
}

uint8_t fade_chars[5][8] = {
    {0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x1F}, // Level 1
    {0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x1F, 0x1F}, // Level 2
    {0x00, 0x00, 0x00, 0x00, 0x00, 0x1F, 0x1F, 0x1F}, // Level 3
    {0x00, 0x00, 0x00, 0x00, 0x1F, 0x1F, 0x1F, 0x1F}, // Level 4
    {0x1F, 0x1F, 0x1F, 0x1F, 0x1F, 0x1F, 0x1F, 0x1F}  // Level 5 (Solid)
};

void load_custom_chars(void) {
    for (int i = 0; i < 5; i++) {
        lcd_send(0x40 + (i * 8), 0);
        for (int j = 0; j < 8; j++) {
            lcd_send(fade_chars[i][j], 1);
        }
    }
}

void lcd_init(void) {
    uint64_t pin_mask = ((1ULL << LCD_RS_PIN) | 
                         (1ULL << LCD_EN_PIN) |
                         (1ULL << LCD_D4_PIN) | 
                         (1ULL << LCD_D5_PIN) |
                         (1ULL << LCD_D6_PIN) | 
                         (1ULL << LCD_D7_PIN));
    
    gpio_config_t io_conf = {
        .pin_bit_mask = pin_mask,
        .mode = GPIO_MODE_OUTPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE
    };
    gpio_config(&io_conf);

    // Crucial 200ms wake-up delay for 5V LCD
    vTaskDelay(pdMS_TO_TICKS(200)); 

    gpio_set_level((gpio_num_t)LCD_RS_PIN, 0);
    gpio_set_level((gpio_num_t)LCD_EN_PIN, 0);

    // Hitatchi HD44780 mandatory 4-bit initialization sequence
    lcd_send_4bits(0x03);
    vTaskDelay(pdMS_TO_TICKS(5));
    lcd_send_4bits(0x03);
    esp_rom_delay_us(150);
    lcd_send_4bits(0x03);
    lcd_send_4bits(0x02); // Set to 4-bit interface mode

    // Configure display settings
    lcd_send(0x28, 0); // Function set: 4-bit mode, 2 lines, 5x8 font
    lcd_send(0x0C, 0); // Display on, cursor off, blink off
    lcd_send(0x06, 0); // Entry mode: increment automatically, no shift

    load_custom_chars();
}

void lcd_set_cursor(uint8_t col, uint8_t row) {
    int row_offsets[] = { 0x00, 0x40 };
    lcd_send(0x80 | (col + row_offsets[row]), 0);
}

void lcd_print(const char *str) {
    while (*str) {
        lcd_send(*str++, 1);
    }
}

void lcd_fade_in_line(const char *str, uint8_t row) {
    for (int level = 0; level < 5; level++) {
        lcd_set_cursor(0, row);
        
        // Print the "Ghost" version of the whole string
        for (int i = 0; str[i] != '\0'; i++) {
            if (str[i] == ' ') {
                lcd_send(' ', 1);
            } else {
                lcd_send(level, 1);
            }
        }
        vTaskDelay(pdMS_TO_TICKS(100));
    }
    lcd_set_cursor(0, row);
    lcd_print(str);
}

void update_scoreboard(uint32_t p1_score, uint32_t p2_score) {
    char buffer[17];
    snprintf(buffer, sizeof(buffer), "%-8lu%8lu", p1_score, p2_score);
    lcd_set_cursor(0, 1); 
    lcd_print(buffer);
}

void draw_initial_blocks(void) {
    // Left group: Positions 1-5 (Indices 0, 1, 2, 3, 4)
    lcd_set_cursor(0, 1);
    lcd_print("\x04\x04\x04\x04\x04"); 
    // Right group: Positions 13-17 (Indices 12, 13, 14, 15, 16)
    lcd_set_cursor(12, 1);
    lcd_print("\x04\x04\x04\x04\x04");
}

void disappear_effect(void) {
    for (int i = 0; i < 5; i++) {
        // Left side: Start at pos 5 (index 4) and move to pos 1 (index 0)
        lcd_set_cursor(4 - i, 1);
        lcd_send(' ', 1);
        
        // Right side: Start at pos 13 (index 12) and move to pos 17 (index 16)
        lcd_set_cursor(11 + i, 1);
        lcd_send(' ', 1);
        
        vTaskDelay(pdMS_TO_TICKS(200));
    }
}
// --- Display Word ---
void update_lcd_task(void *pvParameters) {
    lcd_init();
    
    // 1. Clear display and wait a full 20ms for the chip to process it
    lcd_send(0x01, 0); 
    vTaskDelay(pdMS_TO_TICKS(20));

    // 2. Explicitly anchor to Top Row, Left Column
    lcd_set_cursor(0, 0);
    lcd_fade_in_line("  WELCOME TO    ", 0);
    lcd_fade_in_line("# V'S SHOWDOWN #", 1);
    vTaskDelay(pdMS_TO_TICKS(2000));
    lcd_send(0x01, 0);
    vTaskDelay(pdMS_TO_TICKS(1000));
    lcd_set_cursor(0, 0);
    lcd_print("P1            P2");
    while (1) {
        lcd_set_cursor(0, 1);
        //uint32_t seconds = xTaskGetTickCount() * portTICK_PERIOD_MS / 1000;
        //char buffer[17];
        //update_scoreboard(seconds,seconds);
        //lcd_print(buffer);
        
        lcd_set_cursor(0, 1);
        lcd_print("\x04\x04\x04\x04\x04      \x04\x04\x04\x04\x04"); 
        vTaskDelay(pdMS_TO_TICKS(1000));
        disappear_effect();

        vTaskDelay(pdMS_TO_TICKS(500));
    }
}

void app_main(void) {
    printf("Initializing System...\n");
    xTaskCreate(&update_lcd_task, "lcd_display_task", 2048, NULL, 5, NULL);
}

/*
void trigger_hit_feedback(uint32_t duration_ms) {
    gpio_set_level((gpio_num_t)BUZZER_PIN, 1);
    gpio_set_level((gpio_num_t)LED_PIN, 1);
    printf("🎯 HIT! Feedback Triggered!\n");
    vTaskDelay(pdMS_TO_TICKS(duration_ms));
    gpio_set_level((gpio_num_t)BUZZER_PIN, 0);
    gpio_set_level((gpio_num_t)LED_
*/