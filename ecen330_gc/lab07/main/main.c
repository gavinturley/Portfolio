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

#define GAME_TASK_STACK 4096
#define GAME_TASK_PRIO 3
#define GAME_TASK_CORE 1

#define CHECK_RETURN(x) ({                                           \
        int32_t ret_val = (x);                                  \
        if (ret_val != 0) {                                     \
            ESP_LOGE(TAG, "FAIL: return %ld, %s", ret_val, #x); \
        }                                                       \
        ret_val;                                                \
    })

/* Tick variables */
static volatile uint32_t ticks_run;
static volatile uint32_t ticks_missed;
static volatile uint64_t tmax_us;

/* Initializes all hw buttons */
static void init_buttons(void) {
	const int buttons[] = { HW_BTN_A, HW_BTN_B, HW_BTN_MENU, HW_BTN_OPTION, HW_BTN_SELECT, HW_BTN_START };
	for (int i = 0; i < (int)(sizeof(buttons) / sizeof(buttons[0])); i++) {
		pin_reset(buttons[i]);
		pin_input(buttons[i], true);
	}
}

/* Instance of a game task using FreeRTOS */
static void game_task(void *arg) {
	TaskHandle_t parent = (TaskHandle_t)arg;
	const TickType_t period = pdMS_TO_TICKS(PER_MS);
	TickType_t last = xTaskGetTickCount();

	while (pin_get_level(HW_BTN_MENU)) {
		uint64_t t1 = esp_timer_get_time();

		game_tick();

		uint64_t dt = esp_timer_get_time() - t1;
		if (dt > tmax_us) tmax_us = dt;
		ticks_run++;

		if (xTaskDelayUntil(&last, period) == pdFALSE) {
			ticks_missed++;
			last = xTaskGetTickCount();
		}
	}

	ESP_LOGI(TAG, "game_task stack high-water mark: %u bytes", (unsigned)uxTaskGetStackHighWaterMark(NULL));
	xTaskNotifyGive(parent);
	vTaskDelete(NULL);
}

// Main application
void app_main(void)
{
	ESP_LOGI(TAG, "Starting");

	lcd_init();
	lcd_frameEnable();
	lcd_fillScreen(COLOR_BACKGROUND);
	CHECK_RETURN(joy_init());
	init_buttons();

	if (CHECK_RETURN(com_init())){
		return;
	}
	game_init();

	if (xTaskCreatePinnedToCore(game_task, "game", GAME_TASK_STACK, xTaskGetCurrentTaskHandle(), GAME_TASK_PRIO, NULL, GAME_TASK_CORE) != pdPASS) {
		ESP_LOGE(TAG, "Error creating game task");
		return;
	}

	ulTaskNotifyTake(pdTRUE, portMAX_DELAY);

	printf("Ticks run: %lu, missed deadlines: %lu\n", ticks_run, ticks_missed);
	printf("WCET us: %llu\n", tmax_us);
	com_deinit();
	joy_deinit();
}
