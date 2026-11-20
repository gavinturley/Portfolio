#include <stdio.h>
#include <inttypes.h>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "driver/gptimer.h"
#include "hw.h"
#include "lcd.h"
#include "pin.h"
#include "watch.h"
#include "esp_timer.h"

#define ONE_MEG_RESOLUTION_HZ 1000000
#define ALARM_PERIOD 10000
#define MAX_ISR_COUNT 500

static const char *TAG = "lab03";

volatile uint32_t timer_ticks;
volatile bool running;
volatile int64_t isr_max; // Maximum ISR execution time (us)
volatile int32_t isr_cnt; // Count of ISR invocations


static bool timer_on_alarm_cb(gptimer_handle_t timer, const gptimer_alarm_event_data_t *edata, void *user_ctx)
{
    isr_cnt++;
    int pre_isr_timer = esp_timer_get_time();

    if (running){
        timer_ticks++;
    }

    if (!pin_get_level(HW_BTN_A)) {
        running = true;
    }

    if (!pin_get_level(HW_BTN_B)) {
        running = false;
    }

    if (!pin_get_level(HW_BTN_START)) {
        running = false;
        timer_ticks = 0;
    }

    int post_isr_timer = esp_timer_get_time();
    int isr_time = post_isr_timer - pre_isr_timer;
    if (isr_time > isr_max){
        isr_max = isr_time;
    }

    return false;
}


// Main application
void app_main(void)
{
	ESP_LOGI(TAG, "Starting");

    int pre_pin_config = esp_timer_get_time();

    pin_reset(HW_BTN_A);
    pin_reset(HW_BTN_B);
    pin_reset(HW_BTN_START);

    pin_input(HW_BTN_A, true);
    pin_input(HW_BTN_B, true);
    pin_input(HW_BTN_START, true);

    int post_pin_config = esp_timer_get_time();

    printf("Configure I/O pins: %dms\n", (post_pin_config - pre_pin_config));


    int pre_timer_config = esp_timer_get_time();

    gptimer_handle_t gptimer = NULL;
    gptimer_config_t timer_config = {
        .clk_src = GPTIMER_CLK_SRC_DEFAULT, // Select the default clock source
        .direction = GPTIMER_COUNT_UP,      // Counting direction is up
        .resolution_hz = ONE_MEG_RESOLUTION_HZ,   // Resolution is 1 MHz, i.e., 1 tick equals 1 microsecond
    };

    // Create a timer instance
    ESP_ERROR_CHECK(gptimer_new_timer(&timer_config, &gptimer));

    gptimer_alarm_config_t alarm_config = {
        .reload_count = 0,      // When the alarm event occurs, the timer will automatically reload to 0
        .alarm_count = ALARM_PERIOD, // Set the actual alarm period, since the resolution is 1us, 1000000 represents 1s
        .flags.auto_reload_on_alarm = true, // Enable auto-reload function
    };

    // Set the timer's alarm action
    ESP_ERROR_CHECK(gptimer_set_alarm_action(gptimer, &alarm_config));
    gptimer_event_callbacks_t cbs = {
        .on_alarm = timer_on_alarm_cb, // Call the user callback function when the alarm event occurs
    };

    // Register timer event callback functions, allowing user context to be carried
    ESP_ERROR_CHECK(gptimer_register_event_callbacks(gptimer, &cbs, NULL));
    // Enable the timer
    ESP_ERROR_CHECK(gptimer_enable(gptimer));
    // Start the timer
    ESP_ERROR_CHECK(gptimer_start(gptimer));
    
    int post_timer_config = esp_timer_get_time();
    printf("Configure stopwatch timer: %dms\n", (post_timer_config - pre_timer_config));


    int pre_esp_logi = esp_timer_get_time();
    ESP_LOGI(TAG, "Stopwatch update");
    int post_esp_logi = esp_timer_get_time();
    printf("ESP_LOGI time: %dms\n", (post_esp_logi - pre_esp_logi));

    lcd_init(); // Initialize LCD display
    watch_init(); // Initialize stopwatch face
    for (;;) { // forever update loop
        watch_update(timer_ticks);
        if (isr_cnt >= MAX_ISR_COUNT){
            printf("ISR max: %d\n", (int)isr_max);
            isr_cnt = 0;
            isr_max = 0;
        }
    }
    ESP_ERROR_CHECK(gptimer_disable(gptimer));
}