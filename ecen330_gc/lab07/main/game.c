
#include <stdint.h>
#include <stdbool.h>
#include <string.h>

#include "esp_mac.h"
#include "config.h"
#include "game.h"
#include "player.h"
#include "com.h"
#include "hw.h"
#include "lcd.h"
#include "joy.h"
#include "pin.h"

/* Holds game states (similar to TikTakToe) */
typedef enum game_st_t {
    init_st,
	handshake_st,
    new_game_st,
    play_st,
    game_over_st,
    wait_restart_st
} game_st_t;

/* Holds message types*/
typedef enum msg_type_t {
	MSG_HELLO = 1, // Used to verify connection
	MSG_STATE, // Used to send and receive states
	MSG_RESTART // Used to request restart
} msg_type_t;

/* Private defines */
#define MAC_ADDRESS_SIZE 6


/* Net communication variables */
#define GAME_MAGIC 0xF7
#define RESTART_RESENDS 5
#define PEER_TIMEOUT_TICKS 50

/* Defines joystick deadzone to prevent stick drift */
#define JOY_DEADZONE_GAME (JOY_MAX_DISP / 4)

/* Holds packet info for connections */
typedef struct __attribute__((packed)) packet_t {
	uint8_t magic;
	uint8_t type;
	uint8_t round;
	uint8_t mac[MAC_ADDRESS_SIZE];
	player_net_t state;
} packet_t;

/* Player and game variables*/
static game_st_t current_st;
static player_t players[MAX_TOTAL_PLAYERS];
static player_t *local, *remote;
static bool remote_punch_latched;
static bool restart_requested;

/* Connection and net variables */
static uint8_t my_mac[MAC_ADDRESS_SIZE], peer_mac[MAC_ADDRESS_SIZE];
static bool have_peer;
static uint8_t round_num;
static uint8_t restart_resends;
static uint32_t ticks_since_rx;
static int16_t last_remote_health;

/* LCD printing variables */
static rect_t prev_box[MAX_TOTAL_PLAYERS];
static int16_t shown_hp[MAX_TOTAL_PLAYERS];
static bool full_refresh = true;
static bool waiting_prev;

/* Reads buttons and returns updated variables */
static player_input_t read_local_input(void){
	player_input_t in = {0};
	int32_t dx, dy;
	joy_get_displacement(&dx, &dy);
	if (dx > JOY_DEADZONE_GAME) {
		in.move = LEFT_MOVEMENT;
	}
	if (dx < -JOY_DEADZONE_GAME) {
		in.move = RIGHT_MOVEMENT;
	}
	in.jump = !pin_get_level(HW_BTN_A);
	in.punch = !pin_get_level(HW_BTN_B);
	return in;
}

/* Sends relevant variables to remote player */
static void send_packet(uint8_t type) {
	packet_t packet = { .magic = GAME_MAGIC, .type = type, .round = round_num };
	memcpy(packet.mac, my_mac, sizeof(my_mac));
	if (type == MSG_STATE && local) {
		player_pack_net(local, &packet.state);
	}
	com_write(&packet, sizeof(packet));
}

/* Receives relevant variables from remote player */
static void receive_all(void) {
	packet_t packet;
	while (com_read(&packet, sizeof(packet)) == (int32_t)sizeof(packet)) {
		if (packet.magic != GAME_MAGIC || memcmp(packet.mac, my_mac, MAC_ADDRESS_SIZE) == 0) {
			continue;
		}

		if (!have_peer) {
			memcpy(peer_mac, packet.mac, MAC_ADDRESS_SIZE);
			have_peer = true;
		} else if (memcmp(packet.mac, peer_mac, MAC_ADDRESS_SIZE) != 0) {
			continue;
		}

		ticks_since_rx = 0;
		if (!remote) {
			continue;
		}

		if (packet.type == MSG_STATE && packet.round == round_num) {
			player_apply_net(remote, &packet.state);
		} else if (packet.type == MSG_RESTART && packet.round != round_num && (current_st == game_over_st || current_st == wait_restart_st)) {
			round_num = packet.round;
			restart_requested = true;
		}
	}
}

/* Resends connection request and updates variables */
static void resend_restart(void) {
	if (restart_resends) {
		send_packet(MSG_RESTART);
		restart_resends--;
	}
}

/* Updates local hit variables and checks for hit */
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

/* Flushes current lcd frame buffer */
static void flush(rect_t r) { 
	lcd_writeRect(r.x, r.y, r.w, r.h); 
}

/* Draws full frame, player hp, and players */
static void draw_frame(bool waiting) {
	lcd_fillScreen(COLOR_BACKGROUND);
	for (int i = 0; i < MAX_TOTAL_PLAYERS; i++) {
		player_draw(&players[i]);
	}
	lcd_fillRect(PLAYER_1_HEALTH_BAR_X, PLAYER_1_HEALTH_BAR_Y, players[0].health, HEALTH_BAR_HEIGHT, COLOR_PLAYER_1);
	lcd_fillRect(PLAYER_2_HEALTH_BAR_X - players[1].health, HEALTH_BAR_Y, players[1].health, HEALTH_BAR_HEIGHT, COLOR_PLAYER_2);
	if (waiting) {
		lcd_drawString(WAITING_TEXT_X, WAITING_TEXT_Y, "Waiting for opponent", COLOR_STRING);
	}

	if (full_refresh) {
		lcd_writeFrame();
		full_refresh = false;
		shown_hp[0] = players[0].health;
		shown_hp[1] = players[1].health;
	} else {
		for (int i = 0; i < MAX_TOTAL_PLAYERS; i++) {
			flush(prev_box[i]);                     
			flush(player_get_sprite_rect(&players[i]));
		}
		if (players[0].health != shown_hp[0]) {
			lcd_writeRect(PLAYER_1_HEALTH_BAR_X, HEALTH_BAR_Y, PLAYER_HEALTH, HEALTH_BAR_HEIGHT);
			shown_hp[0] = players[0].health;
		}
		if (players[1].health != shown_hp[1]) {
			lcd_writeRect(PLAYER_2_HEALTH_BAR_X - PLAYER_HEALTH, HEALTH_BAR_Y, PLAYER_HEALTH, HEALTH_BAR_HEIGHT);
			shown_hp[1] = players[1].health;
		}
		if (waiting || waiting_prev) {        
			lcd_writeRect(WAITING_TEXT_X, WAITING_TEXT_Y, WAITING_TEXT_WIDTH, LCD_CHAR_H);
		}
	}
	waiting_prev = waiting;
	for (int i = 0; i < MAX_TOTAL_PLAYERS; i++) {
		prev_box[i] = player_get_sprite_rect(&players[i]);
	}
}


// Initialize the game control logic.
void game_init(void)
{
	esp_read_mac(my_mac, ESP_MAC_WIFI_STA);
	have_peer = false;
	local = remote = NULL;
	round_num = 0;
	restart_resends = 0;
	current_st = init_st;
}

// Update the game control logic.
// This function calls the missile & plane tick functions, relaunches
// idle enemy missiles, handles button presses, launches player missiles,
// detects collisions, and updates statistics.
void game_tick(void) {
    /* Transitions */
    switch (current_st) {
        case init_st:
            current_st = handshake_st;
            break;
        case handshake_st:
            send_packet(MSG_HELLO);
            receive_all();
            if (have_peer) {
                player_num_t id = (memcmp(my_mac, peer_mac, 6) < 0) ? player_1 : player_2;
                local  = &players[id];
                remote = &players[id == player_1 ? player_2 : player_1];
                current_st = new_game_st;
            }
            break;
        case new_game_st:
            current_st = play_st;
            break;
        case play_st:
            if (player_is_downed(&players[0]) || player_is_downed(&players[1])) {
                current_st = game_over_st;
            }
            break;
        case game_over_st:
            current_st = wait_restart_st;
            break;
        case wait_restart_st:
            receive_all();
            if (!pin_get_level(HW_BTN_START)) {
                round_num++;                 
                restart_resends = RESTART_RESENDS;
                current_st = new_game_st;
            } else if (restart_requested) {
                current_st = new_game_st;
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
        case handshake_st:
            lcd_drawString(HANDSHAKE_TEXT_X, HANDSHAKE_TEXT_Y, "Finding opponent...", COLOR_STRING);
            break;
        case new_game_st: {
            for (int i = 0; i < MAX_TOTAL_PLAYERS; i++) {
                player_init(&players[i], (player_num_t)i);
            }
            remote_punch_latched = false;
            restart_requested = false;
            ticks_since_rx = 0;
            full_refresh = true; 

            packet_t junk;
            while (com_read(&junk, sizeof(junk)) > 0) {}
            resend_restart();
            last_remote_health = PLAYER_HEALTH;
            break;
        }
        case play_st: {
            player_input_t in = read_local_input();
            player_tick(local, &in);
            receive_all();
            if (remote->health < last_remote_health && local->punch_combo < PUNCH_COMBO_MAX) {
                local->punch_combo++;
                local->combo_timer = PUNCH_COMBO_WINDOW_TICKS;
            }
            last_remote_health = remote->health;
            check_hit_on_local();
            resend_restart();
            send_packet(MSG_STATE);
            draw_frame(++ticks_since_rx > PEER_TIMEOUT_TICKS);
            break;
        }
        case game_over_st:
            lcd_drawString(GAME_OVER_TEXT_X, GAME_OVER_TEXT_Y, player_is_downed(&players[0]) ? "P2 wins!" : "P1 wins!", COLOR_STRING);
            lcd_drawString(WAITING_TEXT_X, RESTART_TEXT_Y, "Press START", COLOR_STRING);
            break;
        case wait_restart_st:
            send_packet(MSG_STATE);   // keeps re-sending the final "downed" state so the winner can't miss it
            break;
        default:
            break;
    }

    static game_st_t last_pushed = (game_st_t)-1;
    if (current_st != play_st && current_st != last_pushed) {
        lcd_writeFrame();
    }
    last_pushed = current_st;
}