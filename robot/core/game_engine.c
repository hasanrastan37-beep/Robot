/*
 * game_engine.c – Full implementation of the entertainment robot's
 * turn‑based territory capture game.  Communicates via stdin/stdout.
 */
#include "game_engine.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

static GameState gs;

/* Internal helpers */
static void place_obstacles(void);
static void ai_smart_move(void);
static void ai_random_move(void);

/* ------------------------------------------------------------------ */
int engine_init(int level) {
    if (level < 1 || level > 5) {
        printf("ERR Invalid level (1-5)\n");
        fflush(stdout);
        return 0;
    }

    engine_reset();
    gs.level = level;
    gs.grid_w = 5 + level * 2;
    gs.grid_h = 5 + level * 2;
    if (gs.grid_w > MAX_GRID_W) gs.grid_w = MAX_GRID_W;
    if (gs.grid_h > MAX_GRID_H) gs.grid_h = MAX_GRID_H;

    /* Fill empty */
    for (int y = 0; y < gs.grid_h; y++)
        for (int x = 0; x < gs.grid_w; x++)
            gs.cells[y][x] = CELL_EMPTY;

    /* Starting positions */
    gs.cells[0][0] = CELL_PLAYER;
    gs.cells[gs.grid_h-1][gs.grid_w-1] = CELL_AI;

    /* Obstacles */
    place_obstacles();

    /* Send initial view */
    engine_send_grid();
    printf("OK\n");
    fflush(stdout);
    return 1;
}

void engine_reset(void) {
    memset(&gs, 0, sizeof(gs));
    gs.turn = 0;
}

static void place_obstacles(void) {
    /* Obstacles increase with level but never block start cells */
    int num = (gs.grid_w * gs.grid_h) / (6 - gs.level); /* level 1 -> 1/5, 5 -> 1 */
    if (num < 2) num = 2;
    if (num > MAX_CELLS / 2) num = MAX_CELLS / 2;

    srand((unsigned)time(NULL));
    int placed = 0;
    while (placed < num) {
        int x = rand() % gs.grid_w;
        int y = rand() % gs.grid_h;
        if ((x == 0 && y == 0) || (x == gs.grid_w-1 && y == gs.grid_h-1))
            continue;   /* preserve starting cells */
        if (gs.cells[y][x] == CELL_EMPTY) {
            gs.cells[y][x] = CELL_OBSTACLE;
            placed++;
        }
    }
}

int engine_apply_move(int x, int y) {
    if (x < 0 || x >= gs.grid_w || y < 0 || y >= gs.grid_h) return 0;
    if (gs.cells[y][x] == CELL_OBSTACLE) return 0;
    if (gs.cells[y][x] == (gs.turn ? CELL_PLAYER : CELL_AI)) return 0;

    /* Score: capturing opponent = 2 pts, empty = 1 pt */
    if (gs.cells[y][x] == (gs.turn ? CELL_PLAYER : CELL_AI))
        (gs.turn ? (gs.score_a += 2) : (gs.score_p += 2));
    else
        (gs.turn ? (gs.score_a += 1) : (gs.score_p += 1));

    gs.cells[y][x] = (gs.turn == 0) ? CELL_PLAYER : CELL_AI;
    gs.turn = 1 - gs.turn;   /* switch turn */
    return 1;
}

void engine_ai_move(void) {
    if (gs.game_over) return;
    if (gs.level <= 2)
        ai_random_move();
    else
        ai_smart_move();
}

static void ai_random_move(void) {
    int moves[MAX_CELLS][2];
    int nm = 0;
    for (int y = 0; y < gs.grid_h; y++)
        for (int x = 0; x < gs.grid_w; x++)
            if (gs.cells[y][x] != CELL_OBSTACLE && gs.cells[y][x] != CELL_AI) {
                moves[nm][0] = x; moves[nm][1] = y; nm++;
            }
    if (nm == 0) return;
    int idx = rand() % nm;
    engine_apply_move(moves[idx][0], moves[idx][1]);
}

static void ai_smart_move(void) {
    /* Prefer capturing player cells, then empty ones with strategic bias */
    int best_x = -1, best_y = -1, best_score = -1;
    for (int y = 0; y < gs.grid_h; y++) {
        for (int x = 0; x < gs.grid_w; x++) {
            if (gs.cells[y][x] == CELL_OBSTACLE || gs.cells[y][x] == CELL_AI)
                continue;
            int sc = 0;
            if (gs.cells[y][x] == CELL_PLAYER) sc = 5;
            else {
                /* prefer cells near centre */
                int cx = gs.grid_w/2, cy = gs.grid_h/2;
                sc = 1 + (10 - (abs(x-cx) + abs(y-cy)));
            }
            if (sc > best_score) {
                best_score = sc;
                best_x = x; best_y = y;
            }
        }
    }
    if (best_x >= 0)
        engine_apply_move(best_x, best_y);
}

int engine_check_win(void) {
    int p_cnt = 0, a_cnt = 0, cap = 0;
    for (int y = 0; y < gs.grid_h; y++)
        for (int x = 0; x < gs.grid_w; x++) {
            if (gs.cells[y][x] != CELL_OBSTACLE) cap++;
            if (gs.cells[y][x] == CELL_PLAYER) p_cnt++;
            if (gs.cells[y][x] == CELL_AI) a_cnt++;
        }
    if (p_cnt > cap / 2) return 1;
    if (a_cnt > cap / 2) return 2;
    return 0;
}

void engine_send_grid(void) {
    printf("GRID %d %d\n", gs.grid_w, gs.grid_h);
    for (int y = 0; y < gs.grid_h; y++)
        for (int x = 0; x < gs.grid_w; x++)
            printf("CELL %d %d %c\n", x, y, gs.cells[y][x]);
    printf("SCORE %d %d\n", gs.score_p, gs.score_a);
    fflush(stdout);
}

void engine_process_command(const char *cmd) {
    char token[32];
    if (sscanf(cmd, "%31s", token) != 1) return;

    if (strcmp(token, "NEW") == 0) {
        int lvl;
        if (sscanf(cmd, "%*s %d", &lvl) == 1)
            engine_init(lvl);
        else {
            printf("ERR Usage: NEW <level>\n");
            fflush(stdout);
        }
    }
    else if (strcmp(token, "MOVE") == 0) {
        if (gs.game_over) {
            printf("ERR Game already over. Start NEW.\n");
            fflush(stdout);
            return;
        }
        if (gs.turn != 0) {
            printf("ERR Not your turn.\n");
            fflush(stdout);
            return;
        }
        int x, y;
        if (sscanf(cmd, "%*s %d %d", &x, &y) == 2) {
            if (engine_apply_move(x, y)) {
                int w = engine_check_win();
                if (w) {
                    gs.game_over = w;
                    printf("%s\n", w == 1 ? "WIN Player" : "LOSE AI");
                } else {
                    engine_ai_move();
                    w = engine_check_win();
                    if (w) {
                        gs.game_over = w;
                        printf("%s\n", w == 1 ? "WIN Player" : "LOSE AI");
                    }
                }
                engine_send_grid();
                printf("OK\n");
            } else {
                printf("ERR Invalid move.\n");
            }
        } else {
            printf("ERR Usage: MOVE <x> <y>\n");
        }
        fflush(stdout);
    }
    else if (strcmp(token, "STATUS") == 0) {
        engine_send_grid();
        printf("OK\n");
        fflush(stdout);
    }
    else if (strcmp(token, "QUIT") == 0) {
        printf("QUIT\n");
        fflush(stdout);
        gs.game_over = 2;   /* force exit */
    }
    else {
        printf("ERR Unknown command.\n");
        fflush(stdout);
    }
}

GameState *engine_get_state(void) {
    return &gs;
}
