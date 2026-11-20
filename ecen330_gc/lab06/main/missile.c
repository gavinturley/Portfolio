#include "missile.h"
#include "math.h"
#include "stdlib.h"
#include "config.h"


#define LAUNCH_1 LCD_W/4
#define LAUNCH_2 LCD_W/2
#define LAUNCH_3 (3*LCD_W)/4
#define FIRST_THIRD LCD_W/3
#define SECOND_THIRD (2*LCD_W)/3

typedef enum {
    idle_st,
    moving_st,
    exploding_growing_st,
    exploding_shrinking_st,
    impacted_st
} missile_state_t;

/******************** Missile Init & Launch Functions ********************/

// Initializes all other variables that don't depend on missile type
static void missile_finalize_launch(missile_t *missile){
    missile->length = 0;
    missile->launch = true;
    missile->explode_me = false;
    coord_t dx = missile->x_dest - missile->x_origin;
    coord_t dy = missile->y_dest - missile->y_origin;
    missile->total_length = sqrtf((dy * dy) + (dx * dx));
    missile->x_current = missile->x_origin;
    missile->y_current = missile->y_origin;
}

// Different _launch_ functions are used depending on the missile type.

// Initialize the missile as an idle missile. When initialized to the idle
// state, a missile doesn't appear nor does it move. The launch flag should
// also be set to false. Other missile_t members will be set up at launch.
void missile_init(missile_t *missile){
    missile->currentState = idle_st;
    missile->launch = false;
}

// Launch the missile as a player missile. This function takes an (x, y)
// destination of the missile (as specified by the user). The origin is the
// closest "firing location" to the destination (there are three firing
// locations evenly spaced along the bottom of the screen).
void missile_launch_player(missile_t *missile, coord_t x_dest, coord_t y_dest){
    missile->type = MISSILE_TYPE_PLAYER;
    missile->color = CONFIG_COLOR_PLAYER_MISSILE;
    missile->x_dest = x_dest;
    missile->y_dest = y_dest;

    // Set x,y origin to closest missile launch site
    // x,y destination is parameter (cursor position)
    if (x_dest < FIRST_THIRD){
        missile->x_origin = LAUNCH_1;
    } else if (x_dest < SECOND_THIRD){
        missile->x_origin = LAUNCH_2;
    } else {
        missile->x_origin = LAUNCH_3;
    }
    missile->y_origin = LCD_H;

    // Finalize launch setup
    missile_finalize_launch(missile);
}

// Launch the missile as an enemy missile. This will randomly choose the
// origin and destination of the missile. The origin is somewhere near the
// top of the screen, and the destination is the very bottom of the screen.
void missile_launch_enemy(missile_t *missile){
    missile->type = MISSILE_TYPE_ENEMY;
    missile->color = CONFIG_COLOR_ENEMY_MISSILE;

    // Set x,y origin to random place near the top
    // of the screen (top quarter? – you choose!)
    missile->x_origin = rand() % LCD_W;
    missile->y_origin = rand() % (LCD_H / 4);
    
    // Set x,y destination to random location along
    // the bottom of the screen
    missile->x_dest = rand() % LCD_W;
    missile->y_dest = LCD_H;

    // Finalize launch setup
    missile_finalize_launch(missile);
}

// Launch the missile as a plane missile. This function takes the (x, y)
// location of the plane as an argument and uses it as the missile origin.
// The destination is randomly chosen along the bottom of the screen.
void missile_launch_plane(missile_t *missile, coord_t x_orig, coord_t y_orig){
    missile->type = MISSILE_TYPE_PLANE;
    missile->color = CONFIG_COLOR_PLANE_MISSILE;

    // x,y origin provided (plane location)
    missile->x_origin = x_orig;
    missile->y_origin = y_orig;

    // x,y destination chosen randomly along the bottom
    missile->x_dest = rand() % LCD_W;
    missile->y_dest = LCD_H;

    // Finalize launch setup
    missile_finalize_launch(missile);
}

/******************** Missile Control & Tick Functions ********************/

// Used to indicate that a moving missile should be detonated. This occurs
// when an enemy or a plane missile is located within an explosion zone.
void missile_explode(missile_t *missile){
    missile->explode_me = true;
}

// Tick the state machine for a single missile.
void missile_tick(missile_t *missile){
    // TRANSITIONS
    switch (missile->currentState) {
        case idle_st:
            if (missile->launch){
                missile->launch = false;
                missile->currentState = moving_st;
            }
            break;
        case moving_st:
            if (missile->length >= missile->total_length){
                if (missile->type == MISSILE_TYPE_PLAYER){
                    missile_explode(missile);
                } else {
                    missile->currentState = impacted_st;
                }
            }
            if (missile->explode_me && missile->currentState == moving_st){
                missile->radius = 0;
                missile->currentState = exploding_growing_st;
            }
            break;
        case exploding_growing_st:
            if (missile->radius >= CONFIG_EXPLOSION_MAX_RADIUS){
                missile->currentState = exploding_shrinking_st;
            }
            break;
        case exploding_shrinking_st:
            if (missile->radius == 0){
                missile->currentState = idle_st;
            }
            break;
        case impacted_st:
            missile->currentState = idle_st;
            break;
        default:
            missile->currentState = idle_st;
            break;
    }

    // ACTIONS
    switch (missile->currentState) {
        case idle_st:
            break;
        case moving_st:
            //• Update length based on distance (pixels) traveled per tick
            switch (missile->type){
                case MISSILE_TYPE_PLAYER:
                    missile->length += CONFIG_PLAYER_MISSILE_DISTANCE_PER_TICK;
                    break;
                case MISSILE_TYPE_ENEMY:
                    missile->length += CONFIG_ENEMY_MISSILE_DISTANCE_PER_TICK;
                    break;
                case MISSILE_TYPE_PLANE:
                    missile->length += CONFIG_ENEMY_MISSILE_DISTANCE_PER_TICK;
                    break;
            }

            //• Update the current x,y
            //• First, calculate the fraction (0 to 1) of path traveled
            float fraction = missile->length / missile->total_length;
            if (fraction > 1){
                fraction = 1;
            }

            //• Then, calculate the x,y
            missile->x_current = missile->x_origin + fraction * (missile->x_dest - missile->x_origin);
            missile->y_current = missile->y_origin + fraction * (missile->y_dest - missile->y_origin);

            //• Draw the new missile line
            lcd_drawLine(missile->x_origin, missile->y_origin, missile->x_current, missile->y_current, missile->color);
            break;
        case exploding_growing_st:
            //• Increase radius
            missile->radius += CONFIG_EXPLOSION_RADIUS_CHANGE_PER_TICK;
            //• Draw circle
            lcd_fillCircle(missile->x_current, missile->y_current, missile->radius, missile->color);
            break;
        case exploding_shrinking_st:
            //• Decrease radius
            missile->radius -= CONFIG_EXPLOSION_RADIUS_CHANGE_PER_TICK;
            if (missile->radius < 0){
                missile->radius = 0;
            }
            //• Draw circle
            lcd_fillCircle(missile->x_current, missile->y_current, missile->radius, missile->color);
            break;
        case impacted_st:
            break;
        default:
            break;
    }
}


/******************** Missile Status Functions ********************/

// Return the current missile position through the pointers *x,*y.
void missile_get_pos(missile_t *missile, coord_t *x, coord_t *y){
    *x = missile->x_current;
    *y = missile->y_current;
}

// Return the missile type.
missile_type_t missile_get_type(missile_t *missile){
    return missile->type;
}

// Return whether the given missile is moving.
bool missile_is_moving(missile_t *missile){
    return missile->currentState == moving_st;
}

// Return whether the given missile is exploding. If this missile
// is exploding, it can explode another intersecting missile.
bool missile_is_exploding(missile_t *missile){
    return missile->currentState == exploding_growing_st || missile->currentState == exploding_shrinking_st;
}

// Return whether the given missile is idle.
bool missile_is_idle(missile_t *missile){
    return missile->currentState == idle_st;
}

// Return whether the given missile is impacted.
bool missile_is_impacted(missile_t *missile){
    return missile->currentState == impacted_st;
}

// Return whether an object (e.g., missile or plane) at the specified
// (x,y) position is colliding with the given missile. For a collision
// to occur, the missile needs to be exploding and the specified
// position needs to be within the explosion radius.
bool missile_is_colliding(missile_t *missile, coord_t x, coord_t y){
    if (!missile_is_exploding(missile)){
        return false;
    }

    coord_t dx = abs(x - missile->x_current);
    coord_t dy = abs(y - missile->y_current);
    coord_t r = missile->radius;

    return (dy*dy) + (dx*dx) <= (r*r);
}