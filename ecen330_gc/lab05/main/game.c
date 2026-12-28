#include <stdint.h>
#include <stdbool.h>

#include "config.h"
#include "board.h"
#include "nav.h"
#include "com.h"
#include "game.h"
#include "hw.h"
#include "lcd.h"
#include "joy.h"
#include "pin.h"
#include "graphics.h"

enum TikTak_st {
    init_st,
    new_game_st,
    wait_mark_st,
    mark_st,
    wait_restart_st
};

static enum TikTak_st current_st;
static mark_t current_mark;

static int8_t row_loc, col_loc;
static int8_t row_last, col_last;

void game_init(void) {
    current_st = init_st;
}

void game_tick(void) {
    // Transition switch
    switch (current_st) {
        case init_st:
            current_st = new_game_st;
            break;
        case new_game_st:
            current_st = wait_mark_st;
            graphics_drawMessage("Next: X", CONFIG_MESS_CLR, CONFIG_BACK_CLR);
            break;
        case wait_mark_st: {
            bool has_move = false;
            uint8_t byte;

            if (com_read(&byte, sizeof(byte)) == sizeof(byte)){
                uint8_t r = byte >> 4;
                uint8_t c = byte & 0x0F;

                if (r < CONFIG_BOARD_R && c < CONFIG_BOARD_C){
                    row_loc = r;
                    col_loc = c;
                    has_move = true;
                }
            }

            if (!has_move && !pin_get_level(HW_BTN_A)) {
                nav_get_loc(&row_loc, &col_loc);
                byte = (uint8_t)((row_loc << 4) | (col_loc & 0x0F));
                com_write(&byte, 1);     
                has_move = true;
            }

            if (board_get(row_loc, col_loc) == no_m && has_move) {
                current_st = mark_st;
            }
            break;
        }
        case mark_st:
            if (board_winner(current_mark)) {
                if (current_mark == X_m) {
                    graphics_drawMessage("Winner: X", CONFIG_MESS_CLR, CONFIG_BACK_CLR);
                } else {
                    graphics_drawMessage("Winner: O", CONFIG_MESS_CLR, CONFIG_BACK_CLR);
                }
                current_st = wait_restart_st;
            } else if (board_mark_count() == CONFIG_BOARD_SPACES) {
                graphics_drawMessage("Draw!", CONFIG_MESS_CLR, CONFIG_BACK_CLR);
                current_st = wait_restart_st;
            } else {
                if (current_mark == X_m) {
                    current_mark = O_m;
                    graphics_drawMessage("Next: O", CONFIG_MESS_CLR, CONFIG_BACK_CLR);
                } else {
                    current_mark = X_m;
                    graphics_drawMessage("Next: X", CONFIG_MESS_CLR, CONFIG_BACK_CLR);
                }
                current_st = wait_mark_st;
            }
            break;
        case wait_restart_st:
            if (pin_get_level(HW_BTN_START) == 0) {
                current_st = new_game_st;
            }
            break;
        default:
            current_st = init_st;
            break;
    }

    // Action switch
    switch (current_st) {
        case init_st:
            break;
        case new_game_st: {
            lcd_fillScreen(CONFIG_BACK_CLR);
            graphics_drawGrid(CONFIG_GRID_CLR);
            board_clear();

            nav_set_loc(CONFIG_BOARD_R / 2, CONFIG_BOARD_C / 2);
            nav_get_loc(&row_last, &col_last);

            uint8_t junk;
            while (com_read(&junk, 1) > 0) {}

            current_mark = X_m;
            break;
        }
        case wait_mark_st:
            nav_get_loc(&row_loc, &col_loc);

            if ((row_loc != row_last) || (col_loc != col_last)) {
                graphics_drawHighlight(row_last, col_last, CONFIG_BACK_CLR);
                mark_t old_mark = board_get(row_last, col_last);
                if (old_mark == X_m) {
                    graphics_drawX(row_last, col_last, CONFIG_MARK_CLR);
                } else if (old_mark == O_m) {
                    graphics_drawO(row_last, col_last, CONFIG_MARK_CLR);
                }

                graphics_drawHighlight(row_loc, col_loc, CONFIG_HIGH_CLR);

                row_last = row_loc;
                col_last = col_loc;    
            }
            break;
        case mark_st:
            board_set(row_loc, col_loc, current_mark);

            if (current_mark == X_m) {
                graphics_drawX(row_loc, col_loc, CONFIG_MARK_CLR);
            } else {
                graphics_drawO(row_loc, col_loc, CONFIG_MARK_CLR);
            }
            break;
        case wait_restart_st:
            break;
        default:
            break;
    }
}