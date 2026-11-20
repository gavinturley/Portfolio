#include <stdio.h>
#include <stdint.h>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"

#include "lcd.h"
#include "pac.h"

static const char *TAG = "lab01";

#define DELAY_MS(ms) \
	vTaskDelay(((ms)+(portTICK_PERIOD_MS-1))/portTICK_PERIOD_MS)

//----------------------------------------------------------------------------//
// Car Implementation - Begin
//----------------------------------------------------------------------------//

// Car constants
#define CAR_CLR rgb565(220,30,0)
#define WINDOW_CLR rgb565(180,210,238)
#define TIRE_CLR BLACK
#define HUB_CLR GRAY

#define CAR_W 60
#define CAR_H 32

#define BODY_X0 0
#define BODY_Y0 12
#define BODY_X1 59
#define BODY_Y1 24 

#define WINDOW1_X0 3
#define WINDOW1_X1 18
#define WINDOW2_X0 21
#define WINDOW2_X1 37
#define WINDOW_Y0 1
#define WINDOW_Y1 8
#define WINDOW_RADIUS 2

#define HOOD_X0 40
#define HOOD_Y0 9
#define HOOD_X1 40
#define HOOD_Y1 11
#define HOOD_X2 59
#define HOOD_Y2 11

#define ROOF_X0 1
#define ROOF_Y0 0
#define ROOF_X1 39
#define ROOF_Y1 11

#define TIRE1_CENTER_X 11
#define TIRE2_CENTER_X 48
#define TIRE_CENTER_Y 24

#define RIM_RADIUS 4
#define TIRE_RADIUS 7

#define TITLE_X 0
#define TITLE_Y 10

/**
 * @brief Draw a car at the specified location.
 * @param x      Top left corner X coordinate.
 * @param y      Top left corner Y coordinate.
 * @details Draw the car components relative to the anchor point (top, left).
 */
void drawCar(coord_t x, coord_t y)
{
	// Draws roof
	lcd_fillRect2(x + ROOF_X0, y + ROOF_Y0, x + ROOF_X1, y + ROOF_Y1, CAR_CLR);

	// Draws windows
	lcd_fillRoundRect2(x + WINDOW1_X0, y + WINDOW_Y0, x + WINDOW1_X1, y + WINDOW_Y1, WINDOW_RADIUS, WINDOW_CLR);
	lcd_fillRoundRect2(x + WINDOW2_X0, y + WINDOW_Y0, x + WINDOW2_X1, y + WINDOW_Y1, WINDOW_RADIUS, WINDOW_CLR);

	// Draws body
	lcd_fillRect2(x + BODY_X0, y + BODY_Y0, x + BODY_X1, y + BODY_Y1, CAR_CLR);

	// Draws hood
	lcd_fillTriangle(x + HOOD_X0, y + HOOD_Y0, x + HOOD_X1, y + HOOD_Y1, x + HOOD_X2, y + HOOD_Y2, CAR_CLR);

	// Draws tires
	lcd_fillCircle(x + TIRE1_CENTER_X, y + TIRE_CENTER_Y, TIRE_RADIUS, TIRE_CLR);
	lcd_fillCircle(x + TIRE2_CENTER_X, y + TIRE_CENTER_Y, TIRE_RADIUS, TIRE_CLR);

	// Draws rims
	lcd_fillCircle(x + TIRE1_CENTER_X, y + TIRE_CENTER_Y, RIM_RADIUS, HUB_CLR);
	lcd_fillCircle(x + TIRE2_CENTER_X, y + TIRE_CENTER_Y, RIM_RADIUS, HUB_CLR);
}

//----------------------------------------------------------------------------//
// Car Implementation - End
//----------------------------------------------------------------------------//

// Main display constants
#define BACKGROUND_CLR rgb565(0,60,90)
#define TITLE_CLR GREEN
#define STATUS_CLR WHITE
#define STR_BUF_LEN 12 // string buffer length
#define FONT_SIZE 2
#define FONT_W (LCD_CHAR_W*FONT_SIZE)
#define FONT_H (LCD_CHAR_H*FONT_SIZE)
#define STATUS_W (FONT_W*3)

#define WAIT 2000 // milliseconds
#define DELAY_EX3 20 // milliseconds

// Object position and movement
#define OBJ_X 100
#define OBJ_Y 100
#define OBJ_MOVE 3 // pixels

#define SCREEN_WIDTH 255


// Application main
void app_main(void)
{
	ESP_LOGI(TAG, "Start up");
	lcd_init();
	lcd_fillScreen(BACKGROUND_CLR);
	lcd_setFontSize(FONT_SIZE);
	lcd_drawString(0, 0, "Hello World! (lcd)", TITLE_CLR);
	printf("Hello World! (terminal)\n");
	DELAY_MS(WAIT);

	// TODO: Exercise 1 - Draw car in one location.

    lcd_fillScreen(BACKGROUND_CLR);
	lcd_drawString(0, 0, "Excercise 1", TITLE_CLR);
	drawCar(OBJ_X, OBJ_Y);
	DELAY_MS(WAIT);
	

	// TODO: Exercise 2 - Draw moving car (Method 1), one pass across display.
	// Clear the entire display and redraw all objects each iteration.
	// Use a loop and increment x by OBJ_MOVE each iteration.
	// Start x off screen (negative coordinate).

    char str[4];
    
    for (coord_t x = -CAR_W; x <= LCD_W; x += OBJ_MOVE){
        lcd_fillScreen(BACKGROUND_CLR);

        lcd_drawString(0, 0, "Excercise 2", TITLE_CLR);
    	
        // Draws location
        sprintf(str, "%3ld", x);
        lcd_drawString(0, LCD_H - FONT_H, str, TITLE_CLR);

        // Draws moving car
        drawCar(x, OBJ_Y);
    }

	// TODO: Exercise 3 - Draw moving car (Method 2), one pass across display.
	// Move by erasing car at old position, then redrawing at new position.
	// Objects that don't change or move are drawn once.

    lcd_fillScreen(BACKGROUND_CLR);
    lcd_drawString(0, 0, "Excercise 3", TITLE_CLR);
    
    for (coord_t x = -CAR_W; x <= LCD_W; x += OBJ_MOVE){
        char old_str[4];

        // Clears spots drawn
        lcd_fillRect2(x - OBJ_MOVE, OBJ_Y, x + CAR_W, OBJ_Y + CAR_H, BACKGROUND_CLR);
        sprintf(old_str, "%3ld", x - OBJ_MOVE);
        lcd_drawString(0, LCD_H - FONT_H, old_str, BACKGROUND_CLR);

        // Draws moving car
        drawCar(x, OBJ_Y);

        // Draws location
        sprintf(str, "%3ld", x);
        lcd_drawString(0, LCD_H - FONT_H, str, TITLE_CLR);

        DELAY_MS(DELAY_EX3);
    }

	// TODO: Exercise 4 - Draw moving car (Method 3), one pass across display.
	// First, draw all objects into a cleared, off-screen frame buffer.
	// Then, transfer the entire frame buffer to the screen.

    lcd_frameEnable();

    for (coord_t x = -CAR_W; x <= LCD_W; x += OBJ_MOVE){
        lcd_fillScreen(BACKGROUND_CLR);
        lcd_setFontSize(FONT_SIZE);   
      	lcd_drawString(0, 0, "Excercise 4", TITLE_CLR);
    	
        // Draws location
        sprintf(str, "%3ld", x);
        lcd_drawString(0, LCD_H - FONT_H, str, TITLE_CLR);

        // Draws moving car
        drawCar(x, OBJ_Y);

        lcd_writeFrame();
    }

	// TODO: Exercise 5 - Draw an animated Pac-Man moving across the display.
	// Use Pac-Man sprites instead of the car object.
	// Cycle through each sprite when moving the Pac-Man character.

    lcd_frameEnable();

    for (;;) {
        uint16_t i = 0;
        const uint8_t pidx[] = {0, 1, 2, 1};

        for (coord_t x = -CAR_W; x <= LCD_W; x += OBJ_MOVE){
            lcd_fillScreen(BACKGROUND_CLR);
            lcd_setFontSize(FONT_SIZE);   
            lcd_drawString(0, 0, "Excercise 5", TITLE_CLR);
            
            // Draws location
            sprintf(str, "%3ld", x);
            lcd_drawString(0, LCD_H - FONT_H, str, TITLE_CLR);

            // Draws moving car
            lcd_drawBitmap(x, OBJ_Y, pac[pidx[i++ % sizeof(pidx)]], PAC_W, PAC_H, YELLOW);

            lcd_writeFrame();
        }
    }
}
