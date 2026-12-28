#ifndef GAME_H_
#define GAME_H_

// Initialize the game control logic.
// This function initializes players, stats etc.
void game_init(void);

// Update the game control logic.
// This function calls the player tick functions, reinitializes
// handles button presses, detects punches and hits, and updates statistics.
void game_tick(void);

#endif // GAME_H_
