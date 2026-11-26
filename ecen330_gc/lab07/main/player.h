#ifndef PLAYER_H_
#define PLAYER_H_

#include <stdbool.h>
#include <stdint.h>

#include "lcd.h" // coord_t

typedef enum {
    player_1,
    player_2
} player_num_t;

// This struct contains all information about a player.
typedef struct {

    // Current player number (player_1 or player_2).
    player_num_t player_num;

	// Current state. The 'enum' is defined in the player.c file.
	int8_t fightingState;
	int8_t movementState;

	// Movement variables
	int8_t direction;
	bool moving;
	int32_t dcx;
	int32_t dcy;

	// Color of player
	color_t color;

	// Tick trackers
	uint8_t jump_tick;
	uint8_t knockback_tick;
	uint8_t knocked_out_tick;
	uint8_t punch_tick;

	// Tracks the current x,y of player.
	coord_t x_current;
	coord_t y_current;

	// Tracks distance of punch
	int16_t punch_offset;	

	// Punch cooldown time
	int16_t punch_cooldown;

	// A flag to indicate the player should proceed to knockback.
	bool knockback;

	// A flag to indicate the player is knocked out.
	bool knocked_out;

	// Tracks player's health
	uint16_t health;

} player_t;

/* Sets knockout bool true */
void player_knock_me_out(player_t *player);

/* Sets knocked back bool true */
void player_knock_me_back(player_t *player);

/* Updates movement variables */
void player_check_movement(player_t *player);

/* Updates knocked out and knocked back variables */
bool player_check_knocked(player_t *player);

/* Clamps player's x value withing max values */
void player_clamp_movement(player_t *player);

/* Tick the state machine for a players movement . */
void player_movement_tick(player_t *player);

/* Tick the state machine for a players fighting action */
void player_fighting_tick(player_t *player);

/* Initializes all variables for the player */
void player_init(player_t *player, player_num_t player_number);

// Return the current player position through the pointers *x,*y.
void player_get_pos(player_t *player, coord_t *x, coord_t *y);

// Returns the current player number
player_num_t player_get_number(player_t *player);

// Returns player color
color_t player_get_color(player_t *player);

// Returns true if player is knocked back
bool player_get_knocked_back(player_t *player);

// Returns true if player is knocked out
bool player_get_knocked_out(player_t *player);

// Returns player fighting state
int8_t player_get_fighting_state(player_t *player);

// Returns player movement state
int8_t player_get_movement_state(player_t *player);

// Returns true if player is punching
bool player_is_punching(player_t *player);

// Returns true if punch is colliding with player
bool player_punch_colliding(player_t *player, coord_t x, coord_t y);

#endif // PLAYER_H_
