#include "player.h"
#include "stdlib.h"
#include "config.h"
#include "pin.h"
#include "joy.h"


#define SPAWN_1 (LCD_W/4)
#define SPAWN_2 (3*LCD_W)/4
#define GROUND_Y (LCD_H - 10)
#define JOY_DEADZONE (JOY_MAX_DISP / 4)
#define PUNCH_Y_OFFSET (3/4)
#define PLAYER_LEFT_BOUND (CONFIG_PLAYER_WIDTH_OFFSET + CONFIG_PLAYER_PUNCH_MAX_DISTANCE)
#define PLAYER_RIGHT_BOUND (LCD_W - CONFIG_PLAYER_WIDTH_OFFSET - CONFIG_PLAYER_PUNCH_MAX_DISTANCE)

static const int8_t JUMP_OFFSET[] = {0, 6, 11, 15, 18, 20, 21, 21, 20, 18, 15, 11, 6, 0};
#define JUMP_LEN (sizeof(JUMP_OFFSET)/sizeof(JUMP_OFFSET[0]))

// Tune this
static const int8_t KNOCKBACK_OFFSET[] = {0, 6, 11, 15, 18, 20, 21, 21, 20, 18, 15, 11, 6, 0};
#define KNOCKBACK_LEN (sizeof(KNOCKBACK_OFFSET)/sizeof(KNOCKBACK_OFFSET[0]))

// Tune this
static const int8_t KNOCKOUT_OFFSET[] = {0, 6, 11, 15, 18, 20, 21, 21, 20, 18, 15, 11, 6, 0};
#define KNOCKOUT_LEN (sizeof(KNOCKOUT_OFFSET)/sizeof(KNOCKOUT_OFFSET[0]))

typedef enum {
    standing_st,
    running_st,
    jumping_st,
    knocked_back_st,
    knocked_out_st,
    downed_st
} player_movement_state_t;

typedef enum {
    idle_st,
    punch_extending_st,
    punch_active_st,
    punch_retracting_st
    // I only have two easily accessible buttons, try to add blocking later
    //blocking_st
} player_fighting_state_t;

/******************** Player Init ********************/

/* Initializes all variables for the player */
void player_init(player_t *player, player_num_t player_number){
    player->player_num = player_number;

    player->movementState = standing_st;
    player->fightingState = idle_st;

    player->direction = (player_number == player_1) ? 1 : -1;
    player->moving = false;
    
    player->color = (player_number == player_1) ? CONFIG_COLOR_PLAYER_1 : CONFIG_COLOR_PLAYER_2;

    player->jump_tick = 0;
    player->knockback_tick = 0;
    player->knocked_out_tick = 0;
    player->punch_tick = 0;

    player->x_current = (player_number == player_1) ? SPAWN_1 : SPAWN_2;
    player->y_current = GROUND_Y;

    player->punch_cooldown = 0;

    player->knockback = false;

    player->knocked_out = false;

    player->health = CONFIG_PLAYER_HEALTH;
}

/******************** Player Control & Tick Functions ********************/

/* Sets knockout bool true */
void player_knock_me_out(player_t *player){
    player->knocked_out = true;
}

/* Sets knocked back bool true */
void player_knock_me_back(player_t *player) {
    player->knockback = true;
}

/* Updates movement variables */
void player_check_movement(player_t *player) {
    int32_t dcx, dcy;
    joy_get_displacement(&dcx, &dcy);
    player->moving = (abs(dcx) > JOY_DEADZONE);
    if (player->moving) player->direction = (dcx > 0) ? 1 : -1;
}

/* Updates knocked out and knocked back variables */
bool player_check_knocked(player_t *player) {
    if (player->knocked_out){ 
        player->movementState = knocked_out_st;
        player->fightingState = idle_st; 
        player->knocked_out_tick = 0;
        return true;
    } else if (player->knockback) { 
        player->movementState = knocked_back_st;
        player->fightingState = idle_st; 
        player->knockback_tick = 0;
        return true;
    }
    return false;
}

/* Clamps player's x value withing max values */
void player_clamp_movement(player_t *player){
    if (player->x_current > PLAYER_RIGHT_BOUND){
        player->x_current = PLAYER_RIGHT_BOUND;
    }

    if (player->x_current < PLAYER_LEFT_BOUND){
        player->x_current = PLAYER_LEFT_BOUND;
    }
}

/* Tick the state machine for a player. */
void player_movement_tick(player_t *player){
    /* Transitions logic */
    switch(player->movementState){
        case standing_st:
            if (player_check_knocked(player)){
                break;
            }

            if (!pin_get_level(HW_BTN_A)){
                player->movementState = jumping_st;
                player->jump_tick = 0;
            }

            player_check_movement(player);
            if (player->moving) {
                player->movementState = (player->movementState == jumping_st) ? jumping_st : running_st;
            }
            break;
        case running_st:
            if (player_check_knocked(player)){
                break;
            }
            
            player_check_movement(player);
            if (!player->moving){
                player->movementState = standing_st;
            }

            if (!pin_get_level(HW_BTN_A)){
                player->movementState = jumping_st;
                player->jump_tick = 0;
            }
            break;
        case jumping_st:
            if (player_check_knocked(player)){
                break;
            }

            player_check_movement(player);

            if (player->jump_tick >= JUMP_LEN) {
                player->movementState = standing_st;
                player->y_current = GROUND_Y;
            } 
            break;
        case knocked_back_st:
            // Invincibility frames, cant get knocked back or knocked out while being knocked back
            if (player->knockback_tick >= KNOCKBACK_LEN) {
                player->movementState = standing_st;
                player->y_current = GROUND_Y;
                player->knockback = false;
            }
            break;
        case knocked_out_st:
            if (player->knocked_out_tick >= KNOCKOUT_LEN) {
                player->movementState = downed_st;
                player->y_current = GROUND_Y;
            }
            break;
        case downed_st:
            break;
        default:
            player->movementState = standing_st;
            break;
    }

    /* Action logic */
    switch(player->movementState){
        case standing_st:
            break;
        case running_st:
            player->x_current += (player->direction * CONFIG_PLAYER_DISTANCE_PER_TICK);
            player_clamp_movement(player);
            break;
        case jumping_st:
            player->y_current = GROUND_Y - JUMP_OFFSET[player->jump_tick++];
            if (player->moving) {
                player->x_current += (player->direction * CONFIG_PLAYER_DISTANCE_PER_TICK);
            }
            player_clamp_movement(player);
            break;
        case knocked_back_st:
            player->y_current = GROUND_Y - KNOCKBACK_OFFSET[player->knockback_tick++];
            player->x_current += ((player->direction == 1 ? -1 : 1) * CONFIG_PLAYER_KNOCK_DISTANCE_PER_TICK);
            player_clamp_movement(player);
            break;
        case knocked_out_st:
            player->y_current = GROUND_Y - KNOCKOUT_OFFSET[player->knocked_out_tick++];
            player->x_current += ((player->direction == 1 ? -1 : 1) * CONFIG_PLAYER_KNOCK_DISTANCE_PER_TICK);
            player_clamp_movement(player);
            break;
        default:
            break;
                    
        // All drawing is the same for now, just tracks where the player is. Debugging messages will determine movement state
        lcd_drawRect(player->x_current - CONFIG_PLAYER_WIDTH_OFFSET, player->y_current - CONFIG_PLAYER_HEIGHT, CONFIG_PLAYER_WIDTH, CONFIG_PLAYER_HEIGHT, player->color);
    }
}

void player_fighting_tick(player_t *player){
    /* Transitions logic */
    switch(player->fightingState){
        case idle_st:
            if (player->knocked_out || player->knockback) {
                break;
            }

            if (player->punch_cooldown++ > CONFIG_PLAYER_PUNCH_COOLDOWN_TICKS && !pin_get_level(HW_BTN_B)) {
                player->fightingState = punch_extending_st;
                player->punch_offset = 0;
            }
            break;
        case punch_extending_st:
            if (player->knocked_out || player->knockback) {
                player->fightingState = idle_st;
                player->punch_cooldown = 0;
            }

            if (player->punch_offset >= CONFIG_PLAYER_PUNCH_MAX_DISTANCE){
                player->fightingState = punch_active_st;
                player->punch_tick = 0;
            }

            break;
        case punch_active_st:
            if (player->knocked_out || player->knockback) {
                player->fightingState = idle_st;
                player->punch_cooldown = 0;
            }

            if (player->punch_tick >= CONFIG_PUNCH_ACTIVE_TIME_TICKS){
                player->fightingState = punch_retracting_st;
            }
            break;
        case punch_retracting_st:
            if (player->knocked_out || player->knockback) {
                player->fightingState = idle_st;
                player->punch_cooldown = 0;
            }

            if (player->punch_offset <= 0) {
                player->fightingState = idle_st;
                player->punch_cooldown = 0;
            }
            break;
        default:
            player->fightingState = idle_st;
            player->punch_cooldown = 0;
            break;
    }

    /* Action logic */
    switch(player->fightingState){
        case idle_st:
            break;
        case  punch_extending_st:
            player->punch_offset += (player->direction * CONFIG_PLAYER_PUNCH_DISTANCE_PER_TICK);
        
            lcd_drawRect(player->x_current + (player->direction * player->punch_offset) - CONFIG_PLAYER_PUNCH_HITBOX_WIDTH, player->y_current - CONFIG_PLAYER_PUNCH_Y - CONFIG_PLAYER_PUNCH_HITBOX_HEIGHT, CONFIG_PLAYER_PUNCH_HITBOX_WIDTH, CONFIG_PLAYER_PUNCH_HITBOX_HEIGHT, CONFIG_COLOR_DEBUG_THROWING_PUNCH_HITBOX);
            break;
        case punch_active_st:
            player->punch_tick++;

            lcd_drawRect(player->x_current + (player->direction * player->punch_offset) - CONFIG_PLAYER_PUNCH_HITBOX_WIDTH, player->y_current - CONFIG_PLAYER_PUNCH_Y - CONFIG_PLAYER_PUNCH_HITBOX_HEIGHT, CONFIG_PLAYER_PUNCH_HITBOX_WIDTH, CONFIG_PLAYER_PUNCH_HITBOX_HEIGHT, CONFIG_COLOR_DEBUG_ACTIVE_PUNCH_HITBOX);
            break;
        case punch_retracting_st:
            player->punch_offset -= (player->direction * CONFIG_PLAYER_PUNCH_DISTANCE_PER_TICK);

            lcd_drawRect(player->x_current + (player->direction * player->punch_offset) - CONFIG_PLAYER_PUNCH_HITBOX_WIDTH, player->y_current - CONFIG_PLAYER_PUNCH_Y - CONFIG_PLAYER_PUNCH_HITBOX_HEIGHT, CONFIG_PLAYER_PUNCH_HITBOX_WIDTH, CONFIG_PLAYER_PUNCH_HITBOX_HEIGHT, CONFIG_COLOR_DEBUG_THROWING_PUNCH_HITBOX);
            break;
        default:
            break;
    }
}

/******************** Player Status Functions ********************/

// Return the current player position through the pointers *x,*y.
void player_get_pos(player_t *player, coord_t *x, coord_t *y){
    *x = player->x_current;
    *y = player->y_current;
}

// Returns the current player number
player_num_t player_get_number(player_t *player){
    return player->player_num;
}

// Returns player color
color_t player_get_color(player_t *player){
    return player->color;
}

// Returns true if player is knocked back
bool player_get_knocked_back(player_t *player){
    return player->knockback;
}

// Returns true if player is knocked out
bool player_get_knocked_out(player_t *player){
    return player->knocked_out;
}

// Returns player current state
int8_t player_get_fighting_state(player_t *player){
    return player->fightingState;
}

// Returns player current state
int8_t player_get_movement_state(player_t *player){
    return player->movementState;
}

// Returns true if player is punching
bool player_is_punching(player_t *player){
    return player_get_fighting_state(player) == punch_active_st;
}

// Returns true if punch is colliding with player
bool player_punch_colliding(player_t *player, coord_t x, coord_t y){
    if (!palyer_is_punching(player)){
        return false;
    }

    coord_t punch_x = player->x_current + (player->direction * player->punch_offset);
    coord_t punch_y = player->y_current - CONFIG_PLAYER_PUNCH_Y;

    if (x > punch_x - CONFIG_PLAYER_PUNCH_HITBOX_WIDTH && x < punch_x + CONFIG_PLAYER_PUNCH_HITBOX_WIDTH && y < punch_y + CONFIG_PLAYER_PUNCH_HITBOX_WIDTH && y > punch_y - CONFIG_PLAYER_PUNCH_HITBOX_WIDTH){
        return true;
    }
    return false;
}
