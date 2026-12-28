#include "plane.h"
#include "config.h"


typedef enum {
    idle_st,
    flying_st
} plane_state_t;

// Current state.
static int32_t plane_current_state;

// Origin & destination x,y of plane.
static coord_t plane_x_origin = LCD_W;
static coord_t plane_y = LCD_H / 4;
static coord_t plane_x_dest = 0;

// Tracks the current x,y of plane;
static coord_t plane_x_current;

// Stores value where plane should launch missile
static coord_t missile_launch_x;

// A flag to indicate the plane should be detonated when moving.
static bool plane_explode_me;

// ticks passed
static uint32_t plane_idle_ticks_passed;

// Plane missile
static missile_t *plane_missile;
static bool missile_launched;

/******************** Plane Init Function ********************/

// Initialize the plane state machine. Pass a pointer to the missile
// that will be (re)launched by the plane. It will only have one missile.
static missile_t *plane_missile;
static bool missile_launched;

void plane_init(missile_t *missile){
    plane_missile = missile;
    missile_init(plane_missile);
    plane_current_state = idle_st;
    plane_x_current = plane_x_origin;
    plane_explode_me = false;
    missile_launched = false;
    plane_idle_ticks_passed = 0;
}

/******************** Plane Control & Tick Functions ********************/

// Trigger the plane to explode.
void plane_explode(void){
    plane_explode_me = true;
}

// State machine tick function.
void plane_tick(void){
    // TRANSITIONS
    switch (plane_current_state) {
        case idle_st:
            if (plane_idle_ticks_passed >= CONFIG_PLANE_IDLE_TIME_TICKS){
                plane_x_current = plane_x_origin;
                plane_explode_me = false;
                missile_launched = false;
                missile_launch_x = LCD_W/2;
                plane_current_state = flying_st;
            }
            break;
        case flying_st:
            if (plane_explode_me || (plane_x_current + CONFIG_PLANE_WIDTH) <= plane_x_dest){
                plane_idle_ticks_passed = 0;
                plane_current_state = idle_st;
            }
            break;
        default:
            plane_current_state = idle_st;
            break;
    }

    // ACTIONS
    switch (plane_current_state) {
        case idle_st:
            plane_idle_ticks_passed++;
            break;
        case flying_st:
            if (!missile_launched && plane_x_current <= missile_launch_x){
                missile_launch_plane(plane_missile, plane_x_current, plane_y);
                missile_launched = true;
            }
            plane_x_current -= CONFIG_PLANE_DISTANCE_PER_TICK;
            lcd_fillTriangle(plane_x_current, plane_y,
                plane_x_current + CONFIG_PLANE_WIDTH, plane_y + (CONFIG_PLANE_HEIGHT / 2),
                plane_x_current + CONFIG_PLANE_WIDTH, plane_y - (CONFIG_PLANE_HEIGHT / 2),
                CONFIG_COLOR_PLANE);
            break;
        default:
            break;
    }
}

/******************** Plane Status Functions ********************/

// Return the current plane position through the pointers *x,*y.
void plane_get_pos(coord_t *x, coord_t *y){
    *x = plane_x_current;
    *y = plane_y;
}

// Return whether the plane is flying.
bool plane_is_flying(void){
    return plane_current_state == flying_st;
}