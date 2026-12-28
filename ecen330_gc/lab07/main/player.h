#ifndef PLAYER_H_
#define PLAYER_H_

#include <stdbool.h>
#include <stdint.h>

#include "lcd.h" // coord_t

/* Struct to store player number */
typedef enum player_num_t{
    player_1,
    player_2
} player_num_t;

/* Struct to store rectangle top left corner, width, and heigh */
typedef struct rect_t { 
	coord_t x;
	coord_t y;
	coord_t w;
	coord_t h; 
} rect_t;

/* Stores movement states */
typedef enum player_movement_state_t{
    standing_st,
    running_st,
    jumping_st,
    knocked_back_st,
    knocked_out_st,
    downed_st
} player_movement_state_t;

/* Stores fighting states */
typedef enum player_fighting_state_t{
    idle_st,
    punch_extending_st,
    punch_active_st,
    punch_retracting_st
} player_fighting_state_t;

/* Stores player input variables */
typedef struct player_input_t { 
	int8_t move; // -1 left, 0 none, 1 right
	bool jump;
	bool punch; 
} player_input_t;

// Player info sent over the net each tick
typedef struct __attribute__((packed)) player_net_t {
	int16_t x;
	int16_t y;
	int16_t punch_offset;
	int16_t health;
	int8_t direction;
	int8_t punch_dir;
	uint8_t movementState;
	uint8_t fightingState;
	uint8_t jump_tick;
	uint8_t knockback_tick;
	uint8_t knocked_out_tick;
	uint8_t punch_tick;
	uint8_t punch_combo;
} player_net_t;

/* Contains all information about a player. */
typedef struct player_t{

    // Current player number (player_1 or player_2).
    player_num_t player_num;

	// Current state. The 'enum' is defined in the player.c file.
	int8_t fightingState;
	int8_t movementState;

	// Movement variables
	int8_t direction;
	bool moving;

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

	// Tracks variables of punch
	int16_t punch_offset;	
	int8_t punch_dir;
	uint32_t punch_cooldown;
	uint8_t punch_combo;
	uint8_t combo_timer;

	// Flags to indicate player knock
	bool knockback;
	bool knocked_out;
	int8_t knock_dir;

	// Tracks player's health
	int16_t health;

} player_t;

/******************** Player Init ********************/

/* Initializes all variables for the player */
void player_init(player_t *player, player_num_t player_number);


/******************** Hit handling ********************/

/* Knocks out player and updates necessary variables */
void player_knock_me_out(player_t *player, int8_t dir); 

/* Knocks back player and updates necessary variables */
void player_knock_me_back(player_t *player, int8_t dir);

/* Calculates damage and knocked state for a player */
void player_take_hit(player_t *victim, const player_t *attacker);


/******************** Player Movement State Machine ********************/

/* State machine for player movement */
void player_movement_tick(player_t *player, const player_input_t *in);


/******************** Player Fighting State Machine ********************/

/* State machine for player fighting */
void player_fighting_tick(player_t *player, const player_input_t *in);

/* Calls movement then fighting state machines */
void player_tick(player_t *player, const player_input_t *in);


/******************** Drawing ********************/

/* Gets coords of current player sprite */
rect_t player_get_sprite_rect(const player_t *player);

/* Draws current player */
void player_draw(const player_t *player);

/* Draws debug boxes around player */
void player_draw_debug(const player_t *player);


/******************** Network between controllers ********************/

/* Updates outbound net variables */
void player_pack_net(const player_t *p, player_net_t *out);

/* Takes in remote net variables */
void player_apply_net(player_t *p, const player_net_t *in);    


/******************** Player Status Functions ********************/

/* Returns player x, y coordinates */
void player_get_pos(const player_t *player, coord_t *x, coord_t *y);

/* Returns player number (1 or 2) */
player_num_t player_get_number(const player_t *player);

/* Returns player color */
color_t player_get_color(const player_t *player);

/* Returns fighting state */
int8_t player_get_fighting_state(const player_t *player);

/* Returns movement state */
int8_t player_get_movement_state(const player_t *player);

/* Returns true if player is currently punching */
bool player_is_punching(const player_t *player);     

/* Returns true if player is downed */
bool player_is_downed(const player_t *player);      

/* Returns true if player is down or in a knockback state */
bool player_is_invincible(const player_t *player);

/* Returns x, y, width, and height of player */
rect_t player_get_body_rect(const player_t *p);

/* Returns x, y, width, and height of the player's punch */
rect_t player_get_punch_rect(const player_t *p);

/* Returns true if hitboxes overlap */
bool rects_overlap(rect_t a, rect_t b);

#endif // PLAYER_H_