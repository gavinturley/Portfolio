#include "freertos/FreeRTOS.h"
#include "hw.h"
#include "lcd.h"
#include "net.h"
#include "com.h"
#include "config.h"
#include "graphics.h"

#define GROUP_WAIT_TIME 4000
#define GROUP_ID 1

// Initialize the communication channel.
// Return zero if successful, or non-zero otherwise.
int32_t com_init(void){
    if (net_init()) {
        return 1;
    }
    
    if (net_group_open(GROUP_ID)){
        return 1;
    } else {

    }
    
	printf("Waiting to join group...\n");
    graphics_drawMessage("Waiting to join group...", CONFIG_MESS_CLR, CONFIG_BACK_CLR);
    vTaskDelay(pdMS_TO_TICKS(GROUP_WAIT_TIME));

    if (net_group_close()){
        return 1;
    }

    return 0;
}

// Free resources used for communication.
// Return zero if successful, or non-zero otherwise.
int32_t com_deinit(void){
    return net_deinit();
}

// Write data to the communication channel. Does not wait for data.
// *buf: pointer to data buffer
// size: size of data in bytes to write
// Return number of bytes written, or negative number if error.
int32_t com_write(const void *buf, uint32_t size){
    int32_t bytes = net_send(NULL, buf, size, 0);
    return bytes;
}

// Read data from the communication channel. Does not wait for data.
// *buf: pointer to data buffer
// size: size of data in bytes to read
// Return number of bytes read, or negative number if error.
int32_t com_read(void *buf, uint32_t size){
    uint8_t src[NET_ALEN];
    uint32_t bytes = net_recv(src, buf, size, 0);
    return bytes;
}