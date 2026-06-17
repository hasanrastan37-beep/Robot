/*
 * ui.cpp – Implementation of the ncurses UI controller.
 * Connect to Python via Unix socket, render game state, handle user input.
 */
#include "ui.h"
#include <panel.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>
#include <cstring>
#include <sstream>
#include <thread>
#include <algorithm>

/* Static member definitions */
int UIController::sock_fd = -1;
bool UIController::running = true;
WINDOW *UIController::win_chat = nullptr;
WINDOW *UIController::win_board = nullptr;
WINDOW *UIController::win_status = nullptr;
int UIController::board_w = 0;
int UIController::board_h = 0;
char UIController::grid[20][20];
std::vector<std::string> UIController::chat_log;
std::string UIController::status_line = "Entertainment Robot | F1 Chat  F2 Game  F3 Quit";

/* ------------------------------------------------------------------ */
void UIController::init(const char *sock_path) {
    /* Create Unix socket and connect to Python orchestrator */
    struct sockaddr_un addr;
    memset(&addr, 0, sizeof(addr));
    addr.sun_family = AF_UNIX;
    strncpy(addr.sun_path, sock_path, sizeof(addr.sun_path)-1);

    sock_fd = socket(AF_UNIX, SOCK_STREAM, 0);
    if (sock_fd < 0) { perror("ui socket"); exit(1); }

    /* Retry connection (Python creates socket after UI start) */
    for (int i = 0; i < 30; i++) {
        if (connect(sock_fd, (struct sockaddr*)&addr, sizeof(addr)) == 0)
            break;
        usleep(200000);   // 200 ms
    }

    /* ncurses initialisation */
    initscr();
    cbreak();
    noecho();
    keypad(stdscr, TRUE);
    curs_set(0);
    start_color();
    init_pair(1, COLOR_CYAN, COLOR_BLACK);      // chat
    init_pair(2, COLOR_GREEN, COLOR_BLACK);     // board
    init_pair(3, COLOR_YELLOW, COLOR_BLACK);    // status
    init_pair(4, COLOR_RED, COLOR_BLACK);       // opponent

    drawLayout();
    running = true;

    /* Start socket listener thread */
    std::thread([]{
        char buf[1024];
        while (running) {
            ssize_t n = recv(sock_fd, buf, sizeof(buf)-1, 0);
            if (n <= 0) { running = false; break; }
            buf[n] = '\0';
            std::string line(buf);
            if (!line.empty() && line.back() == '\n') line.pop_back();

            /* Parse server command */
            std::istringstream iss(line);
            std::string cmd; iss >> cmd;
            if (cmd == "CHAT") { std::string rest; std::getline(iss, rest); if(!rest.empty()&&rest[0]==' ')rest.erase(0,1); onChat(rest); }
            else if (cmd == "GRID") { int w,h; iss >> w >> h; onGrid(w,h); }
            else if (cmd == "CELL") { int x,y; char c; iss >> x >> y >> c; onCell(x,y,c); }
            else if (cmd == "SCORE") { int p,a; iss >> p >> a; onScore(p,a); }
            else if (cmd == "MODE") { std::string m; iss >> m; status_line = "Mode: "+m+" | F1/F2/F3"; drawStatus(); }
            else if (cmd == "GAMEOVER") { std::string r; std::getline(iss, r); onGameOver(r); }
            else if (cmd == "ERROR") { std::string e; std::getline(iss, e); onChat("Error:"+e); }
        }
    }).detach();
}

void UIController::drawLayout() {
    int max_y, max_x;
    getmaxyx(stdscr, max_y, max_x);
    /* 3-line status bar at bottom, rest split vertically */
    int status_h = 1;
    int main_h = max_y - status_h;
    int chat_w = max_x * 0.35;
    int board_w_ = max_x - chat_w;

    win_board = newwin(main_h, board_w_, 0, 0);
    win_chat  = newwin(main_h, chat_w, 0, board_w_);
    win_status = newwin(status_h, max_x, max_y-1, 0);

    scrollok(win_chat, TRUE);
    wbkgd(win_board, COLOR_PAIR(2));
    wbkgd(win_chat, COLOR_PAIR(1));
    wbkgd(win_status, COLOR_PAIR(3));
    drawBoard();
    drawChat();
    drawStatus();
}

void UIController::drawBoard() {
    werase(win_board);
    if (board_w == 0) {
        mvwprintw(win_board, 1, 1, "No game running.");
    } else {
        for (int y = 0; y < board_h; y++) {
            for (int x = 0; x < board_w; x++) {
                char c = grid[y][x];
                int attr = (c == 'P') ? A_BOLD | COLOR_PAIR(2) :
                           (c == 'A') ? A_BOLD | COLOR_PAIR(4) :
                           COLOR_PAIR(2);
                wattron(win_board, attr);
                mvwprintw(win_board, y+1, x*2 + 1, "%c ", c);
                wattroff(win_board, attr);
            }
        }
        box(win_board, 0, 0);
        mvwprintw(win_board, 0, 2, " Board ");
    }
    wrefresh(win_board);
}

void UIController::drawChat() {
    werase(win_chat);
    int start = std::max(0, (int)chat_log.size() - (int)getmaxy(win_chat));
    for (size_t i = start; i < chat_log.size(); i++)
        mvwprintw(win_chat, i-start, 1, "%s", chat_log[i].c_str());
    box(win_chat, 0, 0);
    mvwprintw(win_chat, 0, 2, " Chat ");
    wrefresh(win_chat);
}

void UIController::drawStatus() {
    werase(win_status);
    mvwprintw(win_status, 0, 0, "%s", status_line.c_str());
    wrefresh(win_status);
}

void UIController::sendCommand(const std::string &cmd) {
    std::string msg = cmd + "\n";
    send(sock_fd, msg.c_str(), msg.size(), 0);
}

void UIController::onChat(const std::string &msg) {
    chat_log.push_back(msg);
    if (chat_log.size() > UI_MAX_CHAT_LINES) chat_log.erase(chat_log.begin());
    drawChat();
}

void UIController::onGrid(int w, int h) {
    board_w = w; board_h = h;
    memset(grid, '.', sizeof(grid));
    drawBoard();
}

void UIController::onCell(int x, int y, char owner) {
    if (y < 20 && x < 20) grid[y][x] = owner;
    drawBoard();
}

void UIController::onScore(int p, int a) {
    status_line = "Score: You " + std::to_string(p) + " - AI " + std::to_string(a) + " | F1/F2/F3";
    drawStatus();
}

void UIController::onStatus(const std::string &text) {
    status_line = text;
    drawStatus();
}

void UIController::onGameOver(const std::string &result) {
    onChat("Game Over: " + result);
}
