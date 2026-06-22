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
    gpio_set_level((gpio_num_t)LCD_EN_PIN, 1);
    esp_rom_delay_us(1);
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
    lcd_send_4bits(value >> 4); 
    lcd_send_4bits(value & 0x0F);
}

void lcd_init(void) {
    // Configure all LCD pins as outputs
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
    vTaskDelay(pdMS_TO_TICKS(50));
    gpio_set_level((gpio_num_t)LCD_RS_PIN, 0);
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
    lcd_send(0x01, 0); // Clear display
    vTaskDelay(pdMS_TO_TICKS(2));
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

// --- Display Word ---
void update_lcd_task(void *pvParameters) {
    lcd_init();
    
    // Clear display and print static top row message once
    lcd_send(0x01, 0); 
    vTaskDelay(pdMS_TO_TICKS(2));
    lcd_print("hello, world!");

    while (1) {
        lcd_set_cursor(0, 1);
        uint32_t seconds = xTaskGetTickCount() * portTICK_PERIOD_MS / 1000;
        char buffer[16];
        snprintf(buffer, sizeof(buffer), "%lu", seconds);
        lcd_print(buffer);
        vTaskDelay(pdMS_TO_TICKS(500));
    }
}

void trigger_hit_feedback(uint32_t duration_ms) {
    gpio_set_level((gpio_num_t)BUZZER_PIN, 1);
    gpio_set_level((gpio_num_t)LED_PIN, 1);
    printf("🎯 HIT! Feedback Triggered!\n");
    vTaskDelay(pdMS_TO_TICKS(duration_ms));
    gpio_set_level((gpio_num_t)BUZZER_PIN, 0);
    gpio_set_level((gpio_num_t)LED_PIN, 0);
}