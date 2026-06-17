/*
 * ui.h – ncurses‑based terminal interface for the Entertainment Robot.
 * Exposes a singleton UI controller with modular draw / input routines.
 */
#ifndef UI_H
#define UI_H

#include <string>
#include <vector>
#include <functional>
#include <ncurses.h>

#define UI_MAX_CHAT_LINES 200

class UIController {
public:
    /* Initialise ncurses and start the main event loop */
    static void init(const char *socket_path);

    /* Callbacks from socket listener */
    static void onChat(const std::string &msg);
    static void onGrid(int w, int h);
    static void onCell(int x, int y, char owner);
    static void onScore(int p, int a);
    static void onStatus(const std::string &text);
    static void onGameOver(const std::string &result);

private:
    static void drawLayout();
    static void drawBoard();
    static void drawChat();
    static void drawStatus();
    static void processInput(int ch);
    static void sendCommand(const std::string &cmd);

    static int sock_fd;
    static bool running;

    // Windows
    static WINDOW *win_chat, *win_board, *win_status;

    // Board data
    static int board_w, board_h;
    static char grid[20][20];   // hard max same as engine

    // Chat log
    static std::vector<std::string> chat_log;

    // Status message
    static std::string status_line;
};

#endif
