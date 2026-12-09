#include "player.h"
#include <stdlib.h>
#include "config.h"
#include "hw.h"
#include "esp_timer.h"
#include "sprites.h"

#define SPAWN_1 (LCD_W/4)
#define SPAWN_2 (3*LCD_W)/4
#define GROUND_Y (LCD_H - 10)
#define PLAYER_LEFT_BOUND (PLAYER_WIDTH_OFFSET + PUNCH_MAX_DISTANCE)
#define PLAYER_RIGHT_BOUND (LCD_W - PLAYER_WIDTH_OFFSET - PUNCH_MAX_DISTANCE)

static const int8_t JUMP_OFFSET[] = {0, 16, 30, 40, 40, 30, 16, 0};
#define JUMP_LEN ((int)(sizeof(JUMP_OFFSET)/sizeof(JUMP_OFFSET[0])))

#ifndef KNOCKBACK_LEN
static const int8_t KNOCKBACK_OFFSET[] = {0, 8, 16, 20, 20, 16, 12, 8, 4, 0};
#define KNOCKBACK_LEN ((int)(sizeof(KNOCKBACK_OFFSET)/sizeof(KNOCKBACK_OFFSET[0])))
static const int8_t KNOCKOUT_OFFSET[] = {0, 10, 24, 30, 32, 30, 24, 18, 10, 4, 0, 2, 2, 0};
#define KNOCKOUT_LEN ((int)(sizeof(KNOCKOUT_OFFSET)/sizeof(KNOCKOUT_OFFSET[0])))
#endif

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
    player->punch_cooldown = 0;
    player->punch_combo = 0;
    player->combo_timer = 0;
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
    int16_t dmg = PUNCH_DAMAGE + (PUNCH_DAMAGE * attacker->punch_combo) / 2;
    victim->health -= dmg;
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
            player->punch_combo = 0;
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

    if (player->combo_timer && --player->combo_timer == 0) {
        player->punch_combo = 0;
    }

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

#define ANIM_MS 100

/* Gets coords of current player sprite */
rect_t player_get_sprite_rect(const player_t *player) {
    return (rect_t){ player->x_current - SPRITE_ANCHOR_X - 2, player->y_current - SPRITE_H - 2, SPRITE_W + 4, SPRITE_H + 4 };
}

/* Frame counter to sync remote and local */
static uint8_t loop_frame(uint8_t n, uint32_t ms_per_frame) {
    return (uint8_t)((esp_timer_get_time() / 1000 / ms_per_frame) % n);
}

/* Map a progress counter (1..len) onto frames 0..frames-1 */
static uint8_t scale_frame(uint8_t tick, uint8_t len, uint8_t frames) {
    uint8_t t = tick ? tick - 1 : 0;
    uint8_t idx = (uint8_t)((t * frames) / len);
    return idx >= frames ? frames - 1 : idx;
}

/* Chooses which sprite to show */
static const uint8_t *pick_sprite(const player_t *p) {
    /* Hit reactions win over everything else */
    switch (p->movementState) {
        case knocked_back_st:
            return hurt_sprites[scale_frame(p->knockback_tick, KNOCKBACK_LEN, HURT_FRAMES)];
        case knocked_out_st:
            return death_sprites[scale_frame(p->knocked_out_tick, KNOCKOUT_LEN, DEATH_FRAMES)];
        case downed_st:
            return death_sprites[DEATH_FRAMES - 1];
        default:
            break;
    }

    /* Punch (also while running/jumping): 0-2 extending, 3 active, 4-6 retracting */
    switch (p->fightingState) {
        case punch_extending_st: {
            int i = (p->punch_offset * 3) / PUNCH_MAX_DISTANCE;
            return punch_sprites[i > 2 ? 2 : i];
        }
        case punch_active_st:
            return punch_sprites[3];
        case punch_retracting_st: {
            int i = (p->punch_offset * 3) / PUNCH_MAX_DISTANCE;
            return punch_sprites[6 - (i > 2 ? 2 : i)];
        }
        default:
            break;
    }

    if (p->movementState == jumping_st) {
        return jump_sprites[scale_frame(p->jump_tick, JUMP_LEN, JUMP_FRAMES)];
    }
    if (p->movementState == running_st) {
        return run_sprites[loop_frame(RUN_FRAMES, ANIM_MS)];
    }
    return idle_sprites[loop_frame(IDLE_FRAMES, 2 * ANIM_MS)];
}

/* Buffer to store flipped array */
static uint8_t flip_buf[SPRITE_H * SPRITE_ROW_BYTES];

/* Reverses bits in a buffer */
static uint8_t reverse_bits(uint8_t b) {
    b = (b & 0xF0) >> 4 | (b & 0x0F) << 4;
    b = (b & 0xCC) >> 2 | (b & 0x33) << 2;
    b = (b & 0xAA) >> 1 | (b & 0x55) << 1;
    return b;
}

/* Sprites face right; flip mirrors them via a scratch buffer */
static void draw_sprite(const uint8_t *mask, coord_t x, coord_t y, bool flip, color_t color) {
    if (flip) {
        for (int row = 0; row < SPRITE_H; row++) {
            for (int b = 0; b < SPRITE_ROW_BYTES; b++) {
                flip_buf[row * SPRITE_ROW_BYTES + b] =
                    reverse_bits(mask[row * SPRITE_ROW_BYTES + (SPRITE_ROW_BYTES - 1 - b)]);
            }
        }
        mask = flip_buf;
    }
    lcd_drawBitmap(x, y, mask, SPRITE_W, SPRITE_H, color);
}

/* Draws current player */
void player_draw(const player_t *player) {
    /* Face the way the punch hitbox faces while punching, else move direction */
    int8_t facing = (player->fightingState != idle_st) ? player->punch_dir : player->direction;

    draw_sprite(pick_sprite(player),
                player->x_current - SPRITE_ANCHOR_X,   /* anchor column = x_current */
                player->y_current - SPRITE_H,          /* last row      = y_current */
                facing < 0, player->color);

#if DEBUG_HITBOXES
    player_draw_debug(player);
#endif
}

void player_draw_debug(const player_t *player) {
    /* Sprite canvas (checks the anchor / alignment) */
    lcd_drawRect(player->x_current - SPRITE_ANCHOR_X, player->y_current - SPRITE_H,
                 SPRITE_W, SPRITE_H, COLOR_DEBUG_SPRITE_BOX);

    /* Body hitbox */
    if (player->movementState == downed_st) {
        lcd_drawRect(player->x_current - PLAYER_HEIGHT_OFFSET, player->y_current - PLAYER_WIDTH,
                     PLAYER_HEIGHT, PLAYER_WIDTH, COLOR_DEBUG_BODY_HITBOX);
    } else {
        rect_t b = player_get_body_rect(player);
        lcd_drawRect(b.x, b.y, b.w, b.h, COLOR_DEBUG_BODY_HITBOX);
    }

    /* Punch hitbox: yellow while throwing, green while it can actually hit */
    if (player->fightingState != idle_st) {
        rect_t fist = player_get_punch_rect(player);
        color_t c = (player->fightingState == punch_active_st)
                        ? COLOR_DEBUG_ACTIVE_PUNCH_HITBOX : COLOR_DEBUG_THROWING_PUNCH_HITBOX;
        lcd_fillRect(fist.x, fist.y, fist.w, fist.h, c);
    }

    /* Origin marker: (x_current, y_current) = feet centre */
    lcd_fillRect(player->x_current - 2, player->y_current - 1, 5, 1, WHITE);
    lcd_fillRect(player->x_current,     player->y_current - 3, 1, 5, WHITE);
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
    out->jump_tick = (uint8_t)player->jump_tick;
    out->knockback_tick = (uint8_t)player->knockback_tick;
    out->knocked_out_tick = (uint8_t)player->knocked_out_tick;
    out->punch_tick = (uint8_t)player->punch_tick;
    out->punch_combo = player->punch_combo;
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
    player->jump_tick = in->jump_tick;
    player->knockback_tick = in->knockback_tick;
    player->knocked_out_tick = in->knocked_out_tick;
    player->punch_tick = in->punch_tick;
    player->punch_combo = in->punch_combo;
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