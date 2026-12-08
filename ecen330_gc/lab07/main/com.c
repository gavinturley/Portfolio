#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "hw.h"
#include "lcd.h"
#include "net.h"
#include "com.h"
#include "config.h"

#define GROUP_WAIT_TIME 4000
#define GROUP_ID 330

int32_t com_init(void) {
    if (net_init()) return 1;
    if (net_group_open(GROUP_ID)) return 1;

    printf("Waiting to join group...\n");
    lcd_drawString(10, LCD_H / 2, "Waiting to join group...", COLOR_STRING);
    lcd_writeFrame(); 
    vTaskDelay(pdMS_TO_TICKS(GROUP_WAIT_TIME));

    return net_group_close() ? 1 : 0;
}

int32_t com_deinit(void) {
    return net_deinit();
}

int32_t com_write(const void *buf, uint32_t size) {
    return net_send(NULL, buf, size, 0);
}

int32_t com_read(void *buf, uint32_t size) {
    uint8_t src[NET_ALEN];
    return net_recv(src, buf, size, 0);
}