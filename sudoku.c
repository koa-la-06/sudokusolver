#include <ncurses.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define N 9
#define BOX 3

/* ============================================================
   SUDOKU GENERATOR + SOLVER
   The generation and solving logic is kept separate from ncurses.
   ============================================================ */

static void shuffle(int *arr, int len) {
    for (int i = len - 1; i > 0; --i) {
        int j = rand() % (i + 1);
        int tmp = arr[i];
        arr[i] = arr[j];
        arr[j] = tmp;
    }
}

static int used_in_row(int board[N][N], int row, int num) {
    for (int c = 0; c < N; ++c)
        if (board[row][c] == num) return 1;
    return 0;
}

static int used_in_col(int board[N][N], int col, int num) {
    for (int r = 0; r < N; ++r)
        if (board[r][col] == num) return 1;
    return 0;
}

static int used_in_box(int board[N][N], int box_row, int box_col, int num) {
    for (int r = 0; r < BOX; ++r)
        for (int c = 0; c < BOX; ++c)
            if (board[box_row + r][box_col + c] == num) return 1;
    return 0;
}

static int is_safe(int board[N][N], int row, int col, int num) {
    return !used_in_row(board, row, num) &&
           !used_in_col(board, col, num) &&
           !used_in_box(board, row - row % BOX,
                        col - col % BOX, num);
}

static int find_empty(int board[N][N], int *row_out, int *col_out) {
    for (int r = 0; r < N; ++r) {
        for (int c = 0; c < N; ++c) {
            if (board[r][c] == 0) {
                *row_out = r;
                *col_out = c;
                return 1;
            }
        }
    }
    return 0;
}

static int solve_backtrack(int board[N][N]) {
    int row, col;
    if (!find_empty(board, &row, &col)) return 1;

    for (int num = 1; num <= N; ++num) {
        if (is_safe(board, row, col, num)) {
            board[row][col] = num;
            if (solve_backtrack(board)) return 1;
            board[row][col] = 0;
        }
    }
    return 0;
}

static int fill_board_randomized(int board[N][N]) {
    int row, col;
    if (!find_empty(board, &row, &col)) return 1;

    int nums[N];
    for (int i = 0; i < N; ++i) nums[i] = i + 1;
    shuffle(nums, N);

    for (int i = 0; i < N; ++i) {
        int num = nums[i];
        if (is_safe(board, row, col, num)) {
            board[row][col] = num;
            if (fill_board_randomized(board)) return 1;
            board[row][col] = 0;
        }
    }
    return 0;
}

static int count_solutions_limit(int board[N][N], int limit) {
    int row, col;
    if (!find_empty(board, &row, &col)) return 1;

    int total = 0;
    for (int num = 1; num <= N; ++num) {
        if (is_safe(board, row, col, num)) {
            board[row][col] = num;
            total += count_solutions_limit(board, limit);
            board[row][col] = 0;
            if (total >= limit) return total;
        }
    }
    return total;
}

static void copy_board(int src[N][N], int dst[N][N]) {
    for (int r = 0; r < N; ++r)
        for (int c = 0; c < N; ++c)
            dst[r][c] = src[r][c];
}

static void generate_full_board(int board[N][N]) {
    memset(board, 0, sizeof(int) * N * N);
    fill_board_randomized(board);
}

static void make_puzzle_keep_unique(int full[N][N],
                                    int puzzle[N][N],
                                    int clues_target) {
    copy_board(full, puzzle);

    int cells[N * N];
    for (int i = 0; i < N * N; ++i) cells[i] = i;
    shuffle(cells, N * N);

    int current_clues = N * N;
    if (clues_target < 17) clues_target = 17;
    if (clues_target > N * N) clues_target = N * N;

    for (int i = 0; i < N * N && current_clues > clues_target; ++i) {
        int idx = cells[i];
        int r = idx / N;
        int c = idx % N;
        int backup = puzzle[r][c];

        puzzle[r][c] = 0;
        int board_copy[N][N];
        copy_board(puzzle, board_copy);

        if (count_solutions_limit(board_copy, 2) != 1) {
            puzzle[r][c] = backup;
        } else {
            --current_clues;
        }
    }
}

static int board_complete(int board[N][N]) {
    for (int r = 0; r < N; ++r)
        for (int c = 0; c < N; ++c)
            if (board[r][c] == 0) return 0;
    return 1;
}

static int boards_equal(int a[N][N], int b[N][N]) {
    for (int r = 0; r < N; ++r)
        for (int c = 0; c < N; ++c)
            if (a[r][c] != b[r][c]) return 0;
    return 1;
}

/* ============================================================
   NCURSES USER INTERFACE
   ============================================================ */

enum {
    COLOR_CLUE = 1,
    COLOR_USER,
    COLOR_SELECTED,
    COLOR_ERROR,
    COLOR_SUCCESS,
    COLOR_MUTED,
    COLOR_TITLE
};

static const int CELL_H = 2;
static const int CELL_W = 4;
static const int BOARD_TOP = 4;
static const int BOARD_LEFT = 5;

static void init_colors(void) {
    if (!has_colors()) return;

    start_color();
    use_default_colors();

    init_pair(COLOR_CLUE,     COLOR_WHITE,   -1);
    init_pair(COLOR_USER,     COLOR_CYAN,    -1);
    init_pair(COLOR_SELECTED, COLOR_BLACK,   COLOR_YELLOW);
    init_pair(COLOR_ERROR,    COLOR_RED,     -1);
    init_pair(COLOR_SUCCESS,  COLOR_GREEN,   -1);
    init_pair(COLOR_MUTED,    COLOR_WHITE,   -1);
    init_pair(COLOR_TITLE,    COLOR_MAGENTA, -1);
}

static void center_text(int row, const char *text, int pair, int bold) {
    int width = getmaxx(stdscr);
    int len = (int)strlen(text);
    int col = (width - len) / 2;

    if (col < 0) col = 0;
    if (pair) attron(COLOR_PAIR(pair));
    if (bold) attron(A_BOLD);
    mvaddnstr(row, col, text, width);
    if (bold) attroff(A_BOLD);
    if (pair) attroff(COLOR_PAIR(pair));
}

static void show_message(const char *message, int pair) {
    int row = BOARD_TOP + 2 * N + 7;
    move(row, 2);
    clrtoeol();
    if (pair) attron(COLOR_PAIR(pair));
    mvprintw(row, 2, "%s", message);
    if (pair) attroff(COLOR_PAIR(pair));
    refresh();
}

/* Convert terminal coordinates into a Sudoku cell. */
static int mouse_to_cell(int mouse_y, int mouse_x, int *row, int *col) {
    for (int r = 0; r < N; ++r) {
        int cell_y = BOARD_TOP + r * CELL_H + 1;
        if (mouse_y != cell_y) continue;

        for (int c = 0; c < N; ++c) {
            int cell_left = BOARD_LEFT + c * CELL_W + 1;
            if (mouse_x >= cell_left && mouse_x < cell_left + 3) {
                *row = r;
                *col = c;
                return 1;
            }
        }
    }
    return 0;
}

static void draw_board(int board[N][N],
                       int fixed[N][N],
                       int selected_row,
                       int selected_col,
                       int error_row,
                       int error_col) {
    const int top = BOARD_TOP;
    const int left = BOARD_LEFT;
    const int inner_width = N * CELL_W + 1;

    /* Board border and title */
    attron(A_BOLD);
    mvprintw(top - 2, left, "      1       2       3       4       5       6       7       8       9");
    attroff(A_BOLD);

    /* Horizontal lines: thick separators after every 3 rows. */
    for (int r = 0; r <= N; ++r) {
        int y = top + r * CELL_H;
        int is_box_line = (r % BOX == 0);

        for (int x = 0; x < inner_width; ++x) {
            int is_box_col = (x % (BOX * CELL_W) == 0);
            if (is_box_line)
                mvaddch(y, left + x, is_box_col ? '+' : '-');
            else if (is_box_col)
                mvaddch(y, left + x, '|');
        }
    }

    for (int r = 0; r < N; ++r) {
        int y = top + r * CELL_H + 1;
        mvprintw(y, left - 3, "%d", r + 1);

        /* Vertical separators continue through each cell row. */
        for (int c = 0; c <= N; ++c)
            mvaddch(y, left + c * CELL_W, '|');

        for (int c = 0; c < N; ++c) {
            int x = left + c * CELL_W + 1;
            int value = board[r][c];

            if (r == selected_row && c == selected_col) {
                attron(COLOR_PAIR(COLOR_SELECTED) | A_BOLD);
                mvprintw(y, x, " %c ", value ? ('0' + value) : '.');
                attroff(COLOR_PAIR(COLOR_SELECTED) | A_BOLD);
            } else if (r == error_row && c == error_col) {
                attron(COLOR_PAIR(COLOR_ERROR) | A_BOLD);
                mvprintw(y, x, " %c ", value ? ('0' + value) : '.');
                attroff(COLOR_PAIR(COLOR_ERROR) | A_BOLD);
            } else if (value != 0 && fixed[r][c] == 1) {
                attron(COLOR_PAIR(COLOR_CLUE) | A_BOLD);
                mvprintw(y, x, " %d ", value);
                attroff(COLOR_PAIR(COLOR_CLUE) | A_BOLD);
            } else if (value != 0) {
                attron(COLOR_PAIR(COLOR_USER) | A_BOLD);
                mvprintw(y, x, " %d ", value);
                attroff(COLOR_PAIR(COLOR_USER) | A_BOLD);
            } else {
                attron(COLOR_PAIR(COLOR_MUTED));
                mvprintw(y, x, " . ");
                attroff(COLOR_PAIR(COLOR_MUTED));
            }
        }
    }
}

static void draw_controls(void) {
    int y = BOARD_TOP + 2 * N + 2;
    attron(A_BOLD);
    mvprintw(y, BOARD_LEFT, "CONTROLS");
    attroff(A_BOLD);

    mvprintw(y + 1, BOARD_LEFT, "Mouse: Hover/click cell   Arrow keys: Move   1-9: Enter number");
    mvprintw(y + 2, BOARD_LEFT, "Backspace: Clear   H: Hint   S: Show solution   N: New game   Q: Quit");
    mvprintw(y + 3, BOARD_LEFT, "Clues: white   Your entries: cyan   Selected cell: yellow");
}

static void draw_game(int board[N][N],
                      int fixed[N][N],
                      int selected_row,
                      int selected_col,
                      int error_row,
                      int error_col,
                      const char *difficulty,
                      int hints_used) {
    erase();
    center_text(1, "S U D O K U", COLOR_TITLE, 1);
    mvprintw(3, BOARD_LEFT, "Difficulty: %s", difficulty);
    mvprintw(3, BOARD_LEFT + 30, "Hints used: %d", hints_used);

    draw_board(board, fixed, selected_row, selected_col,
               error_row, error_col);
    draw_controls();
    refresh();
}

static int choose_difficulty(void) {
    int choice = 0;
    const char *options[] = {"Easy", "Medium", "Hard", "Quit"};
    const int count = 4;

    keypad(stdscr, TRUE);
    curs_set(0);
    mousemask(ALL_MOUSE_EVENTS | REPORT_MOUSE_POSITION, NULL);

    /* Enable mouse-motion reporting while the menu is displayed. */
    printf("\033[?1003h");
    fflush(stdout);

    while (1) {
        erase();
        center_text(3, "S U D O K U", COLOR_TITLE, 1);
        center_text(5, "Choose your difficulty", COLOR_CLUE, 1);

        for (int i = 0; i < count; ++i) {
            char line[64];
            snprintf(line, sizeof(line), "%s%s",
                     i == choice ? "> " : "  ", options[i]);
            center_text(8 + i * 2, line,
                        i == choice ? COLOR_SELECTED : COLOR_MUTED,
                        i == choice);
        }

        center_text(18, "Hover/click an option, or use UP/DOWN and ENTER",
                    COLOR_MUTED, 0);
        refresh();

        int ch = getch();
        if (ch == KEY_MOUSE) {
            MEVENT event;
            if (getmouse(&event) == OK) {
                for (int i = 0; i < count; ++i) {
                    int option_y = 8 + i * 2;
                    int option_width = (int)strlen(options[i]) + 2;
                    int option_x = (COLS - option_width) / 2;

                    if (event.y == option_y &&
                        event.x >= option_x &&
                        event.x < option_x + option_width) {
                        choice = i;

                        if (event.bstate & (BUTTON1_CLICKED | BUTTON1_PRESSED)) {
                            printf("\033[?1003l");
                            fflush(stdout);
                            return choice;
                        }
                    }
                }
            }
        } else if (ch == KEY_UP || ch == 'k') {
            choice = (choice - 1 + count) % count;
        } else if (ch == KEY_DOWN || ch == 'j') {
            choice = (choice + 1) % count;
        } else if (ch == '\n' || ch == KEY_ENTER || ch == ' ') {
            printf("\033[?1003l");
            fflush(stdout);
            return choice;
        } else if (ch == 'q' || ch == 'Q') {
            printf("\033[?1003l");
            fflush(stdout);
            return 3;
        }
    }
}

static void make_new_game(int full[N][N],
                          int puzzle[N][N],
                          int game[N][N],
                          int fixed[N][N],
                          int difficulty_choice,
                          const char **difficulty_name) {
    int clues_target;

    if (difficulty_choice == 0) {
        *difficulty_name = "Easy";
        clues_target = 42 + rand() % 5;
    } else if (difficulty_choice == 2) {
        *difficulty_name = "Hard";
        clues_target = 27 + rand() % 4;
    } else {
        *difficulty_name = "Medium";
        clues_target = 34 + rand() % 5;
    }

    generate_full_board(full);
    make_puzzle_keep_unique(full, puzzle, clues_target);

    for (int r = 0; r < N; ++r) {
        for (int c = 0; c < N; ++c) {
            game[r][c] = puzzle[r][c];
            fixed[r][c] = puzzle[r][c] != 0;
        }
    }
}

static int give_hint(int game[N][N],
                     int solution[N][N],
                     int fixed[N][N]) {
    /* Prefer the currently selected empty cell, then find another empty one. */
    for (int r = 0; r < N; ++r) {
        for (int c = 0; c < N; ++c) {
            if (game[r][c] == 0) {
                game[r][c] = solution[r][c];
                fixed[r][c] = 2; /* 2 marks a hint, not an original clue. */
                return 1;
            }
        }
    }
    return 0;
}

static void reveal_solution(int board[N][N], int fixed[N][N],
                            int solution[N][N]) {
    copy_board(solution, board);
    for (int r = 0; r < N; ++r)
        for (int c = 0; c < N; ++c)
            fixed[r][c] = 1;
}

static void show_end_message(const char *title, const char *subtitle,
                             int pair) {
    erase();
    center_text(8, title, pair, 1);
    center_text(11, subtitle, COLOR_MUTED, 0);
    center_text(14, "Press any key to continue", COLOR_MUTED, 0);
    refresh();
    getch();
}

static void show_solution_screen(int board[N][N], int fixed[N][N],
                                 int selected_row, int selected_col,
                                 const char *difficulty, int hints_used) {
    draw_game(board, fixed, selected_row, selected_col,
              -1, -1, difficulty, hints_used);
    show_message("SOLUTION REVEALED - Press any key to return to the menu.",
                 COLOR_SUCCESS);
    /* Ignore mouse-motion events; keep the solution visible until a key/click. */
    flushinp();
    while (1) {
        int ch = getch();
        if (ch == KEY_MOUSE) {
            MEVENT event;
            if (getmouse(&event) == OK &&
                (event.bstate & (BUTTON1_CLICKED | BUTTON1_PRESSED)))
                break;
            continue;
        }
        break;
    }
}

static void play_game(int difficulty_choice) {
    int full[N][N], puzzle[N][N], game[N][N], fixed[N][N];
    const char *difficulty_name = "Medium";

    make_new_game(full, puzzle, game, fixed,
                  difficulty_choice, &difficulty_name);

    int selected_row = 0, selected_col = 0;
    int error_row = -1, error_col = -1;
    int hints_used = 0;
    char message[160] = "Select a cell and press 1-9 to enter a number.";

    keypad(stdscr, TRUE);
    nodelay(stdscr, FALSE);
    curs_set(0);

    /* Enable click + mouse-motion events (supported by xterm-compatible terminals). */
    mousemask(ALL_MOUSE_EVENTS | REPORT_MOUSE_POSITION, NULL);
    printf("\033[?1003h");
    fflush(stdout);

    while (1) {
        draw_game(game, fixed, selected_row, selected_col,
                  error_row, error_col, difficulty_name, hints_used);
        show_message(message, COLOR_MUTED);

        int ch = getch();
        error_row = error_col = -1;

        if (ch == KEY_UP) {
            selected_row = (selected_row + N - 1) % N;
        } else if (ch == KEY_DOWN) {
            selected_row = (selected_row + 1) % N;
        } else if (ch == KEY_LEFT) {
            selected_col = (selected_col + N - 1) % N;
        } else if (ch == KEY_RIGHT) {
            selected_col = (selected_col + 1) % N;
        } else if (ch == KEY_MOUSE) {
            MEVENT event;
            if (getmouse(&event) == OK) {
                int mouse_row, mouse_col;
                if (mouse_to_cell(event.y, event.x, &mouse_row, &mouse_col)) {
                    /* Hover highlights the cell; clicking also selects it. */
                    selected_row = mouse_row;
                    selected_col = mouse_col;
                }
            }
        } else if (ch >= '1' && ch <= '9') {
            int value = ch - '0';
            int r = selected_row, c = selected_col;

            if (fixed[r][c] != 0) {
                snprintf(message, sizeof(message),
                         "Clues and hint-filled cells are locked; you cannot change them.");
            } else {
                int old = game[r][c];
                game[r][c] = 0;

                if (!is_safe(game, r, c, value)) {
                    game[r][c] = old;
                    error_row = r;
                    error_col = c;
                    snprintf(message, sizeof(message),
                             "Invalid move: %d conflicts with its row, column, or 3x3 box.",
                             value);
                } else {
                    game[r][c] = value;
                    fixed[r][c] = 0;
                    snprintf(message, sizeof(message),
                             "Placed %d at row %d, column %d.", value, r + 1, c + 1);
                }
            }
        } else if (ch == KEY_BACKSPACE || ch == 127 || ch == 8 || ch == KEY_DC) {
            int r = selected_row, c = selected_col;
            if (fixed[r][c] == 1) {
                snprintf(message, sizeof(message),
                         "That is an original clue; you cannot clear it.");
            } else if (fixed[r][c] == 2) {
                snprintf(message, sizeof(message),
                         "Hints are locked and cannot be cleared.");
            } else {
                game[r][c] = 0;
                snprintf(message, sizeof(message),
                         "Cleared row %d, column %d.", r + 1, c + 1);
            }
        } else if (ch == 'h' || ch == 'H') {
            if (give_hint(game, full, fixed)) {
                ++hints_used;
                snprintf(message, sizeof(message), "Hint added. Hints used: %d.", hints_used);
            } else {
                snprintf(message, sizeof(message), "There are no empty cells left.");
            }
        } else if (ch == 's' || ch == 'S') {
            reveal_solution(game, fixed, full);
            show_solution_screen(game, fixed, selected_row, selected_col,
                                 difficulty_name, hints_used);
            printf("\033[?1003l");
            fflush(stdout);
            return;
        } else if (ch == 'n' || ch == 'N') {
            printf("\033[?1003l");
            fflush(stdout);
            return; /* Return to difficulty selection for a new game. */
        } else if (ch == 'q' || ch == 'Q') {
            show_end_message("GAME ENDED", "Thanks for playing Sudoku!", COLOR_TITLE);
            printf("\033[?1003l");
            fflush(stdout);
            endwin();
            exit(EXIT_SUCCESS);
        }

        if (board_complete(game)) {
            if (boards_equal(game, full)) {
                draw_game(game, fixed, selected_row, selected_col,
                          -1, -1, difficulty_name, hints_used);
                show_end_message("CONGRATULATIONS!",
                                 "You solved the Sudoku correctly!", COLOR_SUCCESS);
                printf("\033[?1003l");
                fflush(stdout);
                return;
            } else {
                snprintf(message, sizeof(message),
                         "Board is full, but it is not the solution. You can still edit cells.");
            }
        }
    }
}

int main(void) {
    srand((unsigned int)time(NULL));

    initscr();
    cbreak();
    noecho();
    keypad(stdscr, TRUE);
    curs_set(0);
    init_colors();

    while (1) {
        int choice = choose_difficulty();
        if (choice == 3) break;
        play_game(choice);
    }

    endwin();
    return 0;
}
