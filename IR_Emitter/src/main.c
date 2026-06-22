#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/gpio.h"
#include "esp_log.h"
#include "driver/rmt_rx.h" 

#define IR_RECEIVE_PIN          33
#define RMT_RESOLUTION_HZ      1000000 // 1MHz resolution, 1 tick = 1us
#define RMT_MEM_BLOCK_SYMBOLS  64
#define LED_PIN                2

static const char *TAG = "COMBINED_APP";

// ============================================================================
// 1. LED BLINK TASK (Core 0)
// ============================================================================
void led_task(void *pvParameters)
{
    gpio_reset_pin(LED_PIN);
    gpio_set_direction(LED_PIN, GPIO_MODE_OUTPUT);

    while (1) {
        gpio_set_level(LED_PIN, 1);
        vTaskDelay(pdMS_TO_TICKS(500)); // 500ms ON

        gpio_set_level(LED_PIN, 0);
        vTaskDelay(pdMS_TO_TICKS(500)); // 500ms OFF
    }
}

// ============================================================================
// 2. IR RECEIVER TASK (Core 1)
// ============================================================================
void ir_task(void *pvParameters)
{
    int t = 0;
    
    // Create the RMT RX Channel Configuration
    rmt_rx_channel_config_t rx_chan_config = {
        .gpio_num = IR_RECEIVE_PIN,
        .clk_src = RMT_CLK_SRC_DEFAULT,
        .resolution_hz = RMT_RESOLUTION_HZ,
        .mem_block_symbols = RMT_MEM_BLOCK_SYMBOLS, 
        .flags.with_dma = false,
    };
    rmt_channel_handle_t rx_channel = NULL;
    ESP_ERROR_CHECK(rmt_new_rx_channel(&rx_chan_config, &rx_channel));
    ESP_ERROR_CHECK(rmt_enable(rx_channel));

    size_t incoming_symbols_size = RMT_MEM_BLOCK_SYMBOLS * sizeof(rmt_symbol_word_t);
    rmt_symbol_word_t *received_symbols = malloc(incoming_symbols_size);
    if (!received_symbols) 
    {
        ESP_LOGE(TAG, "Failed to allocate memory for RX symbols");
        vTaskDelete(NULL);
        return;
    }
    while (1) {
        if (rmt_receive(rx_channel, received_symbols, incoming_symbols_size, NULL) == ESP_OK) {
            printf("%d\n", t++);
        }
        vTaskDelay(pdMS_TO_TICKS(10));
    }
}

void app_main(void)
{
    ESP_LOGI(TAG, "System Booting... Launching FreeRTOS tasks.");
    xTaskCreatePinnedToCore(led_task, "LED_Task", 2048, NULL, 1, NULL, 0);
    xTaskCreatePinnedToCore(ir_task, "IR_Task", 4096, NULL, 2, NULL, 1);
}