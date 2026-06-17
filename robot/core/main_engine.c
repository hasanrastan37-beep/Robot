/*
 * main_engine.c – Entry point for the game engine binary.
 * Reads commands from stdin, writes responses to stdout.
 */
#include "game_engine.h"
#include <stdio.h>
#include <string.h>

#define MAX_LINE 256

int main(void) {
    char line[MAX_LINE];
    printf("READY\n");
    fflush(stdout);

    while (1) {
        if (!fgets(line, sizeof(line), stdin)) break;
        line[strcspn(line, "\n")] = '\0';
        if (strlen(line) == 0) continue;

        engine_process_command(line);
        if (engine_get_state()->game_over) {
            if (strncmp(line, "QUIT", 4) == 0) break;
            /* keep alive until QUIT */
        }
    }
    return 0;
}
