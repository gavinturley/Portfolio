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
	bool facingRight;

	// Color of player
	color_t color;

	// Tick trackers
	uint8_t jump_tick;
	uint8_t knockback_tick;
	uint8_t knocked_out_tick;

	// Tracks the current x,y of player.
	coord_t x_current;
	coord_t y_current;

	// A flag to indicate the player should proceed to knockback.
	bool knockback;

	// A flag to indicate the player is knocked out.
	bool knocked_out;

	uint16_t health;

} player_t;

// Holds buffer links to different frames
// typedef struct {

// } player_buffer_t;

/* Sets knockout bool true */
void player_knock_me_out(player_t *player);

/* Sets knocked back bool true */
void player_knock_me_back(player_t *player);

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

// Fills buffer with current player frame
void player_fill_buffer(uint16_t *buffer, uint8_t index);

#endif // PLAYER_H_
