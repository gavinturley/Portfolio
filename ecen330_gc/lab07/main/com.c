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
#define STRING_X_START 10

// Initialize the communication channel.
// Return zero if successful, or non-zero otherwise.
int32_t com_init(void) {
    if (net_init()) return 1;
    if (net_group_open(GROUP_ID)) return 1;

    printf("Waiting to join group...\n");
    lcd_drawString(STRING_X_START, LCD_H / 2, "Waiting to join group...", COLOR_STRING);
    lcd_writeFrame(); 
    vTaskDelay(pdMS_TO_TICKS(GROUP_WAIT_TIME));

    return net_group_close() ? 1 : 0;
}

// Free resources used for communication.
// Return zero if successful, or non-zero otherwise.
int32_t com_deinit(void) {
    return net_deinit();
}

// Write data to the communication channel. Does not wait for data.
// *buf: pointer to data buffer
// size: size of data in bytes to write
// Return number of bytes written, or negative number if error.
int32_t com_write(const void *buf, uint32_t size) {
    return net_send(NULL, buf, size, 0);
}

// Read data from the communication channel. Does not wait for data.
// *buf: pointer to data buffer
// size: size of data in bytes to read
// Return number of bytes read, or negative number if error.
int32_t com_read(void *buf, uint32_t size) {
    uint8_t src[NET_ALEN];
    return net_recv(src, buf, size, 0);
}