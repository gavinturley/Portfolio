#include "player.h"
#include <stdlib.h>
#include "config.h"
#include "hw.h"

#define SPAWN_1 (LCD_W/4)
#define SPAWN_2 (3*LCD_W)/4
#define GROUND_Y (LCD_H - 10)
#define PLAYER_LEFT_BOUND (PLAYER_WIDTH_OFFSET + PUNCH_MAX_DISTANCE)
#define PLAYER_RIGHT_BOUND (LCD_W - PLAYER_WIDTH_OFFSET - PUNCH_MAX_DISTANCE)

static const int8_t JUMP_OFFSET[] = {0, 6, 11, 15, 18, 20, 21, 21, 20, 18, 15, 11, 6, 0};
#define JUMP_LEN ((int)(sizeof(JUMP_OFFSET)/sizeof(JUMP_OFFSET[0])))

// Tune this
static const int8_t KNOCKBACK_OFFSET[] = {0, 6, 11, 15, 18, 20, 21, 21, 20, 18, 15, 11, 6, 0};
#define KNOCKBACK_LEN ((int)(sizeof(KNOCKBACK_OFFSET)/sizeof(KNOCKBACK_OFFSET[0])))

// Tune this
static const int8_t KNOCKOUT_OFFSET[] = {0, 6, 11, 15, 18, 20, 21, 21, 20, 18, 15, 11, 6, 0};
#define KNOCKOUT_LEN ((int)(sizeof(KNOCKOUT_OFFSET)/sizeof(KNOCKOUT_OFFSET[0])))

#define PUNCH_COOLDONW_TICKS ((int16_t)CONFIG_PLAYER_PUNCH_COOLDOWN_TICKS)

/******************** Player Init ********************/

/* Initializes all variables for the player */
void player_init(player_t *player, player_num_t player_number){
    player->player_num = player_number;
    player->movementState = standing_st;
    player->fightingState = idle_st;
    player->direction = (player_number == player_1) ? 1 : -1;
    player->moving = false;
    player->color = (player_number == player_1) ? COLOR_PLAYER_1 : COLOR_PLAYER_2;
    player->jump_tick = 0;
    player->knockback_tick = 0;
    player->knocked_out_tick = 0;
    player->punch_tick = 0;
    player->x_current = (player_number == player_1) ? SPAWN_1 : SPAWN_2;
    player->y_current = GROUND_Y;
    player->punch_offset = 0;
    player->punch_dir = player->direction;
    player->punch_cooldown = 0;
    player->knockback = false;
    player->knocked_out = false;
    player->knock_dir = 0;
    player->health = PLAYER_HEALTH;
}

/******************** Helper functions ********************/

static void clamp_movement(player_t *player) {
    if (player->x_current > PLAYER_RIGHT_BOUND) {
        player->x_current = PLAYER_RIGHT_BOUND;
    }
    if (player->x_current < PLAYER_LEFT_BOUND) {
        player->x_current = PLAYER_LEFT_BOUND;
    }
}

static void check_movement(player_t *player, const player_input_t *input) {
    player->moving = (input->move != 0);
    if (player->moving) {
        player->direction = input->move;
    }
}

static bool check_knocked(player_t *player) {
    if (player->knocked_out) {
        player->movementState = knocked_back_st;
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

/******************** Hit handling ********************/

void player_knock_me_out(player_t *player, int8_t dir) {
    player->knocked_out = true;
    player->knock_dir = dir;
}

void player_knock_me_back(player_t *player, int8_t dir) {
    player->knockback = true;
    player->knock_dir = dir;
}

void player_take_hit(player_t *victim, const player_t *attacker) {
    victim->health -= PUNCH_DAMAGE;
    if (victim->health <= 0) {
        victim->health = 0;
        player_knock_me_out(victim, attacker->punch_dir);
    } else {
        player_knock_me_back(victim, attacker->punch_dir);
    }
}

/******************** Player Movement State Machine ********************/

/* Tick the state machine for a player. */
void player_movement_tick(player_t *player, const player_input_t *in) {
    /* Transitions */
    switch (player->movementState) {
        case standing_st:
            if (check_knocked(player)) {
                break;
            }

            check_movement(player, in);
            if (in->jump) {
                player->movementState = jumping_st;
                player->jump_tick = 0;
            } else if (player->moving) {
                player->movementState = running_st;
            }
            break;
        case running_st:
            if (check_knocked(player)) {
                break;
            }

            check_movement(player, in);
            if (in->jump) {
                player->movementState = jumping_st;
                player->jump_tick = 0;
            } else if (!player->moving) {
                player->movementState = standing_st;
            }
            break;
        case jumping_st:
            if (check_knocked(player)) {
                break;
            }
            
            check_movement(player, in);
            if (player->jump_tick >= JUMP_LEN) {
                player->movementState = standing_st;
                player->y_current = GROUND_Y;
            }
            break;
        case knocked_back_st:
            // Invincibility frames: ignores new knockback/knockout until finished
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

    /* Actions */
    switch (player->movementState) {
        case running_st:
            player->x_current += player->direction * PLAYER_DISTANCE_PER_TICK;
            clamp_movement(player);
            break;
        case jumping_st:
            if (player->jump_tick < JUMP_LEN) {
                player->y_current = GROUND_Y - JUMP_OFFSET[player->jump_tick++];
            }
            if (player->moving) {
                player->x_current += player->direction * PLAYER_DISTANCE_PER_TICK;
            }
            clamp_movement(player);
            break;
        case knocked_back_st:
            if (player->knockback_tick < KNOCKBACK_LEN) {
                player->y_current = GROUND_Y - KNOCKBACK_OFFSET[player->knockback_tick++];
            }
            player->x_current += player->knock_dir * PLAYER_KNOCK_DISTANCE_PER_TICK;
            clamp_movement(player);
            break;
        case knocked_out_st:
            if (player->knocked_out_tick < KNOCKOUT_LEN) {
                player->y_current = GROUND_Y - KNOCKOUT_OFFSET[player->knocked_out_tick++];
            }
            player->x_current += player->knock_dir * PLAYER_KNOCK_DISTANCE_PER_TICK;
            clamp_movement(player);
            break;
        default:
            break;
    }
}

/******************** Player Movement State Machine ********************/

static void cancel_punch(player_t *player) {
    player->fightingState = idle_st;
    player->punch_offset = 0;
    player->punch_cooldown = 0;
}

void player_fighting_tick(player_t *player, const player_input_t *in) {
    bool knocked = player->knocked_out || player->knockback;

    /* Transitions */
    switch (player->fightingState) {
        case idle_st:
            if (knocked) break;
            if (player->punch_cooldown < PUNCH_COOLDOWN_TICKS) {
                player->punch_cooldown++;
            } else if (in->punch) {
                player->fightingState = punch_extending_st;
                player->punch_offset = 0;
                player->punch_dir = player->direction;
            }
            break;
        case punch_extending_st:
            if (knocked) { 
                cancel_punch(player); 
                break; 
            } 
            if (player->punch_offset >= PUNCH_MAX_DISTANCE) {
                player->fightingState = punch_active_st;
                player->punch_tick = 0;
            }
            break;
        case punch_active_st:
            if (knocked) { 
                cancel_punch(player); 
                break; 
            }
            if (player->punch_tick >= PUNCH_ACTIVE_TIME_TICKS) {
                player->fightingState = punch_retracting_st;
            }
            break;
        case punch_retracting_st:
            if (knocked) { 
                cancel_punch(player); 
                break; 
            }
            if (player->punch_offset <= 0) {
                cancel_punch(player);
            }
            break;
        default:
            cancel_punch(player);
            break;
    }

    /* Actions */
    switch (player->fightingState) {
        case punch_extending_st:
            player->punch_offset += PUNCH_DISTANCE_PER_TICK;
            if (player->punch_offset > PUNCH_MAX_DISTANCE){
                player->punch_offset = PUNCH_MAX_DISTANCE;
            }
            break;
        case punch_active_st:
            player->punch_tick++;
            break;
        case punch_retracting_st:
            player->punch_offset -= PUNCH_DISTANCE_PER_TICK;
            if (player->punch_offset < 0) {
                player->punch_offset = 0;
            }
            break;
        default:
            break;
    }
}

void player_tick(player_t *player, const player_input_t *in) {
    player_movement_tick(player, in);
    player_fighting_tick(player, in);
}

/******************** Drawing ********************/

void player_draw(const player_t *player) {
    rect_t body = player_get_body_rect(player);
    if (player->movementState == downed_st) {
        lcd_fillRect(player->x_current - PLAYER_HEIGHT_OFFSET, player->y_current - PLAYER_WIDTH, PLAYER_HEIGHT, PLAYER_WIDTH, player->color);
        return;
    }

    lcd_fillRect(body.x, body.y, body.w, body.h, player->color);

    if (player->fightingState != idle_st) {
        rect_t fist = player_get_punch_rect(player);
        color_t color = (player->fightingState == punch_active_st) ? COLOR_DEBUG_ACTIVE_PUNCH_HITBOX : COLOR_DEBUG_THROWING_PUNCH_HITBOX;
        lcd_fillRect(fist.x, fist.y, fist.w, fist.h, color);
    }
}

/******************** Network between controllers ********************/

void player_pack_net(const player_t *player, player_net_t *out) {
    out->x = player->x_current;
    out->y = player->y_current;
    out->punch_offset = player->punch_offset;
    out->health = player->health;
    out->direction = player->direction;
    out->punch_dir = player->punch_dir;
    out->movementState = (uint8_t)player->movementState;
    out->fightingState = (uint8_t)player->fightingState;
}

void player_apply_net(player_t *player, const player_net_t *in) {
    player->x_current = in->x;
    player->y_current = in->y;
    player->punch_offset = in->punch_offset;
    player->health = in->health;
    player->direction = in->direction;
    player->punch_dir = in->punch_dir;
    player->movementState = in->movementState;
    player->fightingState = in->fightingState;
}

/******************** Player Status Functions ********************/

void player_get_pos(const player_t *player, coord_t *x, coord_t *y) { 
    *x = player->x_current; 
    *y = player->y_current; 
}

player_num_t player_get_number(const player_t *player) { 
    return player->player_num; 
}

color_t player_get_color(const player_t *player) { 
    return player->color; 
}

int8_t player_get_fighting_state(const player_t *player) { 
    return player->fightingState; 
}

int8_t player_get_movement_state(const player_t *player) { 
    return player->movementState; 
}

bool player_is_punching(const player_t *player) { 
    return player->fightingState == punch_active_st; 
}

bool player_is_downed(const player_t *player) { 
    return player->movementState == downed_st; 
}

bool player_is_invincible(const player_t *player) {
    return player->knockback || player->knocked_out ||
           player->movementState == knocked_back_st ||
           player->movementState == knocked_out_st ||
           player->movementState == downed_st;
}

rect_t player_get_body_rect(const player_t *player) {
    return (rect_t){ player->x_current - PLAYER_WIDTH_OFFSET,
                     player->y_current - PLAYER_HEIGHT,
                     PLAYER_WIDTH, PLAYER_HEIGHT };
}

rect_t player_get_punch_rect(const player_t *player) {
    coord_t reach = PLAYER_WIDTH_OFFSET + player->punch_offset;
    coord_t x = (player->punch_dir > 0) ? player->x_current + reach - PUNCH_HITBOX_WIDTH : player->x_current - reach;
    return (rect_t){ x, player->y_current - PUNCH_Y - PUNCH_HITBOX_HEIGHT, PUNCH_HITBOX_WIDTH, PUNCH_HITBOX_HEIGHT };
}

bool rects_overlap(rect_t a, rect_t b) {
    return a.x < b.x + b.w && b.x < a.x + a.w && a.y < b.y + b.h && b.y < a.y + a.h;
}