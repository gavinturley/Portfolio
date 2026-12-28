
#include <stdio.h>
#include <stdlib.h> // rand

#include "hw.h"
#include "lcd.h"
#include "cursor.h"
#include "sound.h"
#include "pin.h"
#include "missile.h"
#include "plane.h"
#include "game.h"
#include "config.h"

// sound support
#include "missileLaunch.h"

// M2: Define stats constants
#define SIZE_OF_STATS_BUFFER 50
#define VOLUME_50_PERCENT 50

// All missiles
missile_t missiles[CONFIG_MAX_TOTAL_MISSILES];

// Alias into missiles array
missile_t *enemy_missiles = missiles+0;
missile_t *player_missiles = missiles+CONFIG_MAX_ENEMY_MISSILES;
missile_t *plane_missile = missiles+CONFIG_MAX_ENEMY_MISSILES+
									CONFIG_MAX_PLAYER_MISSILES;

// M2: Declare stats variables
uint16_t shots;
uint16_t impacted;

// Initialize the game control logic.
// This function initializes all missiles, planes, stats, etc.
void game_init(void)
{
	// Initialize missiles
	for (uint32_t i = 0; i < CONFIG_MAX_TOTAL_MISSILES; i++)
		missile_init(missiles+i);

	// Initialize plane
	plane_init(plane_missile);

	// M2: Initialize stats
	shots = 0;
	impacted = 0;

	// M2: Set sound volume
	sound_set_volume(VOLUME_50_PERCENT);
}

// Update the game control logic.
// This function calls the missile & plane tick functions, relaunches
// idle enemy missiles, handles button presses, launches player missiles,
// detects collisions, and updates statistics.
void game_tick(void)
{
	// Tick missiles in one batch
	for (uint32_t i = 0; i < CONFIG_MAX_TOTAL_MISSILES; i++)
		missile_tick(missiles+i);

	// Tick plane
	plane_tick(); // Move plane and launch plane missile

	// Relaunch idle enemy missiles
	for (uint32_t i = 0; i < CONFIG_MAX_ENEMY_MISSILES; i++)
		if (missile_is_idle(enemy_missiles+i))
			missile_launch_enemy(enemy_missiles+i);


	// Latch system to check for button presses between fires.
	static int wasPressed = 0;            
	int isPressed = (!pin_get_level(HW_BTN_A)); 

	// M2: Check for button press. If so, launch a free player missile.
	if (isPressed && !wasPressed) {
		for (uint32_t i = 0; i < CONFIG_MAX_PLAYER_MISSILES; i++){
			if (missile_is_idle(player_missiles+i)){
				coord_t x;
				coord_t y;
				cursor_get_pos(&x, &y);
				missile_launch_player(player_missiles+i, x, y);
				shots++;
				sound_start(missileLaunch, sizeof(missileLaunch), 0);
				break;
			}
		}
	}

	wasPressed = isPressed;              


	// M2: Check for moving non-player missile collision with an explosion.
	for (uint32_t i = 0; i < CONFIG_MAX_TOTAL_MISSILES; i++){
		if (missile_get_type(enemy_missiles+i) == MISSILE_TYPE_PLAYER){
			continue;
		} else {
			if (missile_is_moving(enemy_missiles+i)){
				coord_t x;
				coord_t y;
				missile_get_pos(enemy_missiles+i, &x, &y);
				for (uint32_t j = 0; j < CONFIG_MAX_TOTAL_MISSILES; j++){
					if (missile_is_exploding(enemy_missiles+j) && missile_is_colliding(enemy_missiles+j, x, y)){
						missile_explode(enemy_missiles+i);
						break;
					}
				}		
			}
		}
	}

	// M2: Check for flying plane collision with an explosion.
	if (plane_is_flying()){
		coord_t x;
		coord_t y;
		plane_get_pos(&x, &y);
		for (uint32_t j = 0; j < CONFIG_MAX_TOTAL_MISSILES; j++){
			if (missile_is_exploding(enemy_missiles+j) && missile_is_colliding(enemy_missiles+j, x, y)){
				plane_explode();
				break;
			}
		}	
	}

	// M2: Count non-player impacted missiles
	for (uint32_t i = 0; i < CONFIG_MAX_TOTAL_MISSILES; i++){
		if (missile_get_type(enemy_missiles+i) == MISSILE_TYPE_PLAYER){
			continue;
		} else {
			if (missile_is_impacted(enemy_missiles+i)){
				impacted++;
			}
		}
	}

	// M2: Draw stats
	char stats_buf[SIZE_OF_STATS_BUFFER];
	sprintf(stats_buf, "Shots %d | Impacted %d", shots, impacted);
	lcd_drawString(0, 0, stats_buf, CONFIG_COLOR_STATUS);
}
