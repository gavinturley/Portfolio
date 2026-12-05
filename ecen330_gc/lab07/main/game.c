
#include <stdint.h>
#include <stdbool.h>

#include "config.h"
#include "game.h"
#include "player.h"
#include "com.h"
#include "hw.h"
#include "lcd.h"
#include "joy.h"
#include "pin.h"

typedef enum game_st_t {
    init_st,
    new_game_st,
    play_st,
    game_over_st,
    wait_restart_st
} game_st_t;

typedef enum msg_type_t {
	MSG_STATE = 1,
	MSG_RESTART = 2
} msg_type_t;

typedef struct packet_t {
	uint8_t type;
	player_net_t state;
} packet_t;

#define JOY_DEADZONE_GAME (JOY_MAX_DISP / 4)

static game_st_t current_st;
static player_t players[MAX_TOTAL_PLAYERS];
static player_num_t local_id;
static player_t *local, *remote;
static bool remote_punch_latched;
static bool restart_requested;

static player_num_t choose_local_id(void) {
#ifdef LOCAL_IS_PLAYER_2
	return player_2;
#else 
	return player_1;
#endif
}

static player_input_t read_local_input(void){
	player_input_t in = {0};
	int32_t dx, dy;
	joy_get_displacement(&dx, &dy);
	if (dx > JOY_DEADZONE_GAME) {
		in.move = 1;
	}
	if (dx < -JOY_DEADZONE_GAME) {
		in.move = -1;
	}
	in.jump = !pin_get_level(HW_BTN_A);
	in.punch = !pin_get_level(HW_BTN_B);
	return in;
}

static void receive_all(void) {
	packet_t packet;
	while (com_read(&packet, sizeof(packet)) == (int32_t)sizeof(packet)) {
		if (packet.type == MSG_STATE) {
			player_apply_net(remote, &packet.state);
		} else if (packet.type == MSG_RESTART) {
			restart_requested = true;
		}
	}
}

static void send_state(void) {
	packet_t packet = { .type = MSG_STATE };
	player_pack_net(local, &packet.state);
	com_write(&packet, sizeof(packet));
}

static void check_hit_on_local(void) {
	if (!player_is_punching(remote)) {
		remote_punch_latched = false;
		return;
	}
	if (remote_punch_latched || player_is_invincible(local)) {
		return;
	}
	if (rects_overlap(player_get_punch_rect(remote), player_get_body_rect(local))) {
		remote_punch_latched = true;
		player_take_hit(local, remote);
	}
}

static void draw_frame(void) {
	lcd_fillScreen(COLOR_BACKGROUND);
	for (int i = 0; i < MAX_TOTAL_PLAYERS; i++) {
		player_draw(&players[i]);
	}
    lcd_fillRect(5, 5, players[0].health, 6, COLOR_PLAYER_1);
    lcd_fillRect(LCD_W - 5 - players[1].health, 5, players[1].health, 6, COLOR_PLAYER_2);
}


// Initialize the game control logic.
void game_init(void)
{
	current_st = init_st;
}

// Update the game control logic.
// This function calls the missile & plane tick functions, relaunches
// idle enemy missiles, handles button presses, launches player missiles,
// detects collisions, and updates statistics.
void game_tick(void)
{
	/* Transitions */
	switch (current_st) {
		case init_st:
			current_st = new_game_st;
			break;
		case new_game_st:
			current_st = play_st;
			break;
		case play_st:
			if (player_is_downed(&players[0]) || player_is_downed(&players[1])){
				current_st = game_over_st;
			}
			break;
		case game_over_st:
			current_st = wait_restart_st;
			break;
		case wait_restart_st:
			if (!pin_get_level(HW_BTN_START)) {
				packet_t packet = { .type = MSG_RESTART };
				com_write(&packet, sizeof(packet));
				current_st = new_game_st;
			} else {
				receive_all();
				if (restart_requested) {
					current_st = new_game_st;
				}
			}
			break;
		default:
			current_st = init_st;
			break;
	}

	/* Actions */
	switch (current_st) {
		case init_st:
			break;
		case new_game_st: {
			for (int i = 0; i < MAX_TOTAL_PLAYERS; i++) {
				player_init(&players[i], (player_num_t)i);
			}
			local_id = choose_local_id();
			local = &players[local_id];
			remote = &players[local_id == player_1 ? player_2 : player_1];
			remote_punch_latched = false;
			restart_requested = false;
			packet_t junk;

			while (com_read(&junk, sizeof(junk)) > 0) {}
			break;
		}
		case play_st: {
			player_input_t in = read_local_input();
			player_tick(local, &in);
			receive_all();
			check_hit_on_local();
			send_state();
			draw_frame();
			break;
		}
		case game_over_st: {
			lcd_drawString(LCD_W / 2 - 40, LCD_H / 2, player_is_downed(&players[0]) ? "P2 wins!" : "P1 wins!", COLOR_STRING);
            lcd_drawString(LCD_W / 2 - 60, LCD_H / 2 + 16, "Press START", COLOR_STRING);	
			break;
		}
		case wait_restart_st:
			break;
		default:
			break;
	}
}
