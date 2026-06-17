/*
 * main_ui.cpp – Entry point for the UI binary.
 * Expects socket path as first argument.
 */
#include "ui.h"
#include <cstdlib>

int main(int argc, char *argv[]) {
    if (argc < 2) {
        fprintf(stderr, "Usage: %s <socket_path>\n", argv[0]);
        return 1;
    }
    UIController::init(argv[1]);

    /* Main input loop */
    while (UIController::running) {
        int ch = getch();
        switch (ch) {
            case KEY_F(1):
                UIController::sendCommand("CMD F1");
                break;
            case KEY_F(2):
                UIController::sendCommand("CMD F2");
                break;
            case KEY_F(3):
                UIController::sendCommand("CMD F3");
                UIController::running = false;
                break;
            case 10: /* Enter alone - ignore */ break;
            default:
                if (isprint(ch)) {
                    /* Simple line editor for chat */
                    char input[256] = {0};
                    int pos = 0;
                    input[pos++] = ch;
                    echo();
                    curs_set(1);
                    while (pos < 255) {
                        int c = getch();
                        if (c == '\n') break;
                        if (c == KEY_BACKSPACE || c == 127) {
                            if (pos > 0) pos--;
                        } else if (isprint(c)) {
                            input[pos++] = c;
                        }
                        input[pos] = '\0';
                    }
                    noecho();
                    curs_set(0);
                    UIController::sendCommand("CMD " + std::string(input));
                }
                break;
        }
    }

    endwin();
    close(UIController::sock_fd);
    return 0;
}
