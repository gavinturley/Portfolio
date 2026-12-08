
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

typedef enum game_st_t {
    init_st,
	handshake_st,
    new_game_st,
    play_st,
    game_over_st,
    wait_restart_st
} game_st_t;

typedef enum msg_type_t {
	MSG_HELLO = 1
	MSG_STATE,
	MSG_RESTART
} msg_type_t;

#define GAME_MAGIC 0xF7
#define RESTART_RESENDS 5
#define PEER_TIMEOUT_TICKS 50
#define JOY_DEADZONE_GAME (JOY_MAX_DISP / 4)

typedef struct __attribute__((packed)) packet_t {
	uint8_t magic;
	uint8_t type;
	uint8_t round;
	uint8_t mac[6];
	player_net_t state;
} packet_t;

static game_st_t current_st;
static player_t players[MAX_TOTAL_PLAYERS];
static player_num_t *local_id, *remote_id;
static player_t *local, *remote;
static bool remote_punch_latched;
static bool restart_requested;

static uint8_t my_mac[6], peer_mac[6];
static bool have_peer;
static uint8_t round_num;
static uint8_t restart_resends;
static uint32_t ticks_since_rx;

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

static void send_packet(uint8_t type) {
	packet_t packet = { .magic = GAME_MAGIC, .type = type, .round = round_num };
	memcpy(packet.mac, my_mac, sizeof(my_mac));
	if (type == MSG_STATE && local) {
		player_pack_net(local, &packet.state);
	}
	com_write(&packet, sizeof(packet));
}

static void receive_all(void) {
	packet_t packet;
	while (com_read(&packet, sizeof(packet)) == (int32_t)sizeof(packet)) {
		if (packet.magic != GAME_MAGIC || memcmp(packet.mac, my_mac, 6) == 0) {
			continue;
		}

		if (!have_peer) {
			memcpy(peer_mac, packet.mac, 6);
			have_peer = true;
		} else if (memcmp(p.mac, peer_mac, 6) != 0) {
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

static void resend_restart(void) {
	if (restart_resends) {
		send_packet(MSG_RESTART);
		restart_resends--;
	}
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
                round_num++;                    // new round invalidates stale packets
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
            lcd_drawString(LCD_W / 2 - 57, LCD_H / 2, "Finding opponent...", COLOR_STRING);
            break;
        case new_game_st: {
            for (int i = 0; i < MAX_TOTAL_PLAYERS; i++) {
                player_init(&players[i], (player_num_t)i);
            }
            remote_punch_latched = false;
            restart_requested = false;
            ticks_since_rx = 0;

            packet_t junk;
            while (com_read(&junk, sizeof(junk)) > 0) {}
            resend_restart();
            break;
        }
        case play_st: {
            player_input_t in = read_local_input();
            player_tick(local, &in);
            receive_all();
            check_hit_on_local();
            resend_restart();
            send_packet(MSG_STATE);
            draw_frame();
            if (++ticks_since_rx > PEER_TIMEOUT_TICKS) {
                lcd_drawString(LCD_W / 2 - 60, 20, "Waiting for opponent", COLOR_STRING);
            }
            break;
        }
        case game_over_st:
            lcd_drawString(LCD_W / 2 - 40, LCD_H / 2,
                           player_is_downed(&players[0]) ? "P2 wins!" : "P1 wins!", COLOR_STRING);
            lcd_drawString(LCD_W / 2 - 60, LCD_H / 2 + 16, "Press START", COLOR_STRING);
            break;
        case wait_restart_st:
            send_packet(MSG_STATE);   // keeps re-sending the final "downed" state so the winner can't miss it
            break;
        default:
            break;
    }
}