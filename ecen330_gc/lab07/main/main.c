#include <stdio.h>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/timers.h"
#include "esp_log.h"
#include "esp_timer.h"

#include "hw.h"
#include "pin.h"
#include "lcd.h"
#include "joy.h"
#include "com.h"
#include "game.h"
#include "config.h"

static const char *TAG = "lab07";

#define PER_MS ((uint32_t)(GAME_TIMER_PERIOD * 1000))
#define TIME_OUT 500

#define CHECK_RETURN(x) ({                                           \
        int32_t ret_val = (x);                                  \
        if (ret_val != 0) {                                     \
            ESP_LOGE(TAG, "FAIL: return %ld, %s", ret_val, #x); \
        }                                                       \
        ret_val;                                                \
    })

static TimerHandle_t update_timer;
static volatile bool interrupt_flag;
static uint32_t isr_triggered_count;
static uint32_t isr_handled_count;

static void update(TimerHandle_t xTimer) {
	interrupt_flag = true;
	isr_triggered_count++;
}

static void init_buttons(void) {
	const int buttons[] = { HW_BTN_A, HW_BTN_B, HW_BTN_MENU, HW_BTN_OPTION, HW_BTN_SELECT, HW_BTN_START };
	for (int i = 0; i < (int)(sizeof(buttons) / sizeof(buttons[0])); i++) {
		pin_reset(buttons[i]);
		pin_input(buttons[i], true);
	}
}

// Main application
void app_main(void)
{
	ESP_LOGI(TAG, "Starting");

	interrupt_flag = false; 
	isr_triggered_count = 0;
	isr_handled_count = 0;

	lcd_init();
	lcd_frameEnable();
	lcd_fillScreen(COLOR_BACKGROUND);
	CHECK_RETURN(joy_init());
	init_buttons();

	if (CHECK_RETURN(com_init())){
		return;
	}
	game_init();

	update_timer = xTimerCreate("update_timer", pdMS_TO_TICKS(PER_MS), pdTRUE, NULL, update);
	if (update_timer == NULL) {
		ESP_LOGE(TAG, "Error creating update timer");
		return;
	}
	if (xTimerStart(update_timer, pdMS_TO_TICKS(TIME_OUT)) != pdPASS) {
		ESP_LOGE(TAG, "Error starting update timer");
		return;
	}

	uint64_t t1, t2, tmax = 0;
	while (pin_get_level(HW_BTN_MENU)) {
		while (!interrupt_flag);
		t1 = esp_timer_get_time();
		interrupt_flag = false;
		isr_handled_count++;

		game_tick();
		lcd_writeFrame();

		t2 = esp_timer_get_time() - t1;
		if (t2 > tmax) tmax = t2;
	}

	printf("Handled %lu of %lu interrupts\n", isr_handled_count, isr_triggered_count);
	printf("WCET us: %llu\n", tmax);
	com_deinit();
	joy_deinit();
}
