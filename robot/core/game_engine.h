/*
 * game_engine.h - Core data types and API for the strategy game engine.
 * Provides grid management, move resolution, AI opponent, and win detection.
 */
#ifndef GAME_ENGINE_H
#define GAME_ENGINE_H

#include <stddef.h>

/* Grid dimensions and limits */
#define MAX_GRID_W 20
#define MAX_GRID_H 20
#define MAX_CELLS  (MAX_GRID_W * MAX_GRID_H)

/* Cell contents */
typedef enum {
    CELL_EMPTY = '.',
    CELL_PLAYER = 'P',
    CELL_AI = 'A',
    CELL_OBSTACLE = 'X'
} Cell;

/* Game state structure */
typedef struct {
    int grid_w;                /* current grid width */
    int grid_h;                /* current grid height */
    Cell cells[MAX_GRID_H][MAX_GRID_W]; /* grid matrix */
    int turn;                  /* 0 = player, 1 = AI */
    int score_p;               /* player score */
    int score_a;               /* AI score */
    int level;                 /* difficulty level 1-5 */
    int game_over;             /* 0 = active, 1 = win, 2 = lose */
} GameState;

/* Initialise the engine with a level (1-5). Returns 0 on success. */
int engine_init(int level);

/* Process one line command from Python. Writes response to stdout. */
void engine_process_command(const char *cmd);

/* Make an AI move according to current difficulty. Updates state. */
void engine_ai_move(void);

/* Check win condition: returns 0=none, 1=player wins, 2=AI wins */
int engine_check_win(void);

/* Output the current grid + scores to stdout */
void engine_send_grid(void);

/* Apply a player move. Returns non-zero if valid. */
int engine_apply_move(int x, int y);

/* Reset the engine for a new game */
void engine_reset(void);

/* Get a pointer to the global game state (for testing) */
GameState *engine_get_state(void);

#endif /* GAME_ENGINE_H */
