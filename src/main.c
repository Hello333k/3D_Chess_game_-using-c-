/*
 * main.c — 3D Chess game entry point and game loop
 *
 * Manages the game state machine, coordinates input, AI, rendering,
 * and animation subsystems.
 */
#include <stdio.h>
#include <stdbool.h>
#include <string.h>

#ifdef _WIN32
  #include <windows.h>
#endif
#include <GLFW/glfw3.h>

#include "chess_logic.h"
#include "renderer.h"
#include "ai.h"
#include "input.h"

/* ── Game States ───────────────────────────────────────────── */
typedef enum {
    STATE_MENU,
    STATE_PLAYER_TURN,
    STATE_ANIMATING,
    STATE_AI_THINKING,
    STATE_GAME_OVER,
    STATE_PAUSE
} GameMode;

/* ── Globals ───────────────────────────────────────────────── */
static GameState     game;
static RendererState renderer;
static InputState    input;
static GameMode      mode = STATE_MENU;
static GameMode      previous_mode = STATE_MENU;
static int           ai_depth = AI_MEDIUM;

/* ── Helper: compute valid-moves grid for selected piece ───── */
static void compute_valid_grid(int sel_r, int sel_c, bool grid[8][8]) {
    memset(grid, 0, 64 * sizeof(bool));
    Move moves[MAX_MOVES];
    int cnt = chess_generate_legal_moves(&game, moves);
    for (int i = 0; i < cnt; i++)
        if (moves[i].from_row == sel_r && moves[i].from_col == sel_c)
            grid[moves[i].to_row][moves[i].to_col] = true;
}

/* ── Helper: try to execute a player move ──────────────────── */
static bool try_player_move(int fr, int fc, int tr, int tc) {
    Move mv;
    if (!chess_find_legal_move(&game, fr, fc, tr, tc, &mv))
        return false;

    int8_t moving  = game.board[fr][fc];
    int8_t captured = game.board[tr][tc];

    /* Handle en-passant captured piece for animation */
    if (mv.flags & MOVE_FLAG_EN_PASSANT)
        captured = game.board[fr][tc];

    /* Apply move */
    UndoInfo undo;
    chess_make_move(&game, &mv, &undo);
    chess_update_status(&game);

    /* Start animation */
    renderer_animate_move(&renderer, fr, fc, tr, tc, moving, captured);
    renderer_clear_selection(&renderer);

    mode = STATE_ANIMATING;
    return true;
}

static void restart_game(void) {
    chess_init(&game);
    renderer_clear_selection(&renderer);
    renderer.anim.active = false;
    renderer.game_time = 0;
    renderer.material_score = 0;
    renderer.game_over = false;
    renderer.is_paused = false;
    
    if (renderer.player_color == COLOR_BLACK) {
        mode = STATE_AI_THINKING;
    } else {
        mode = STATE_PLAYER_TURN;
    }
}

/* ── GLFW error callback ──────────────────────────────────── */
static void glfw_error_cb(int error, const char *desc) {
    fprintf(stderr, "GLFW Error %d: %s\n", error, desc);
}

/* ── Window resize callback ───────────────────────────────── */
static void framebuffer_size_cb(GLFWwindow *w, int width, int height) {
    (void)w;
    renderer_set_window_size(&renderer, width, height);
}

/* ══════════════════════════════════════════════════════════════
 *  MAIN
 * ══════════════════════════════════════════════════════════════ */

#ifdef _WIN32
int WINAPI WinMain(HINSTANCE hInst, HINSTANCE hPrev, LPSTR cmd, int show) {
    (void)hInst; (void)hPrev; (void)cmd; (void)show;
#else
int main(int argc, char *argv[]) {
    (void)argc; (void)argv;
#endif

    /* Init GLFW */
    glfwSetErrorCallback(glfw_error_cb);
    if (!glfwInit()) return -1;

    /* Request OpenGL 2.1 compatibility */
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 2);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 1);
    glfwWindowHint(GLFW_SAMPLES, 4);  /* MSAA for smoother edges */

    GLFWwindow *window = glfwCreateWindow(1024, 768, "3D Chess", NULL, NULL);
    if (!window) {
        glfwTerminate();
        return -1;
    }

    glfwMakeContextCurrent(window);
    glfwSwapInterval(1);  /* VSync */
    glfwSetFramebufferSizeCallback(window, framebuffer_size_cb);

    /* Init subsystems */
    chess_init(&game);
    renderer_init(&renderer, window);
    input_init(&input, window);

    double last_time = glfwGetTime();
    double last_mouse_x = 0;
    double last_mouse_y = 0;
    glfwGetCursorPos(window, &last_mouse_x, &last_mouse_y);

    /* ── Main Loop ─────────────────────────────────────────── */
    while (!glfwWindowShouldClose(window)) {
        glfwPollEvents();

        double now = glfwGetTime();
        float dt = (float)(now - last_time);
        last_time = now;
        if (dt > 0.1f) dt = 0.1f;  /* clamp for huge pauses */

        /* Update cursor position and deltas */
        glfwGetCursorPos(window, &input.mouse_x, &input.mouse_y);
        double mx = input.mouse_x;
        double my = input.mouse_y;
        double delta_x = mx - last_mouse_x;
        double delta_y = my - last_mouse_y;
        last_mouse_x = mx;
        last_mouse_y = my;


        /* ── Handle difficulty keys ────────────────────────── */
        if (input.key_1) { ai_depth = AI_EASY;   renderer.ai_difficulty = AI_EASY;   }
        if (input.key_2) { ai_depth = AI_MEDIUM;  renderer.ai_difficulty = AI_MEDIUM; }
        if (input.key_3) { ai_depth = AI_HARD;    renderer.ai_difficulty = AI_HARD;   }

        /* ── Handle zoom ───────────────────────────────────── */
        if (input.scroll_delta != 0) {
            renderer.camera_distance -= input.scroll_delta * 0.8f;
            if (renderer.camera_distance < 8.0f)  renderer.camera_distance = 8.0f;
            if (renderer.camera_distance > 22.0f) renderer.camera_distance = 22.0f;
        }

        /* ── Handle ESC ────────────────────────────────────── */
        if (input.key_escape) {
            if (mode == STATE_MENU) {
                glfwSetWindowShouldClose(window, GLFW_TRUE);
            } else if (mode == STATE_PLAYER_TURN || mode == STATE_AI_THINKING || mode == STATE_ANIMATING) {
                if (renderer.has_selection) {
                    renderer_clear_selection(&renderer);
                }
                previous_mode = mode;
                mode = STATE_PAUSE;
                renderer.is_paused = true;
            } else if (mode == STATE_PAUSE) {
                mode = previous_mode;
                renderer.is_paused = false;
            } else if (mode == STATE_GAME_OVER) {
                mode = STATE_MENU;
                renderer.in_lobby = true;
                renderer.game_over = false;
            }
        }

        /* ── Update Timers & Score ─────────────────────────── */
        if (mode != STATE_MENU && mode != STATE_GAME_OVER && mode != STATE_PAUSE && !game.game_over) {
            renderer.game_time += dt;
            int eval = ai_evaluate(&game);
            renderer.material_score = (renderer.player_color == COLOR_WHITE) ? eval : -eval;
        }
        if (game.game_over) {
            renderer.game_over = true;
        }

        /* ── Handle Camera Drag ────────────────────────────── */
        if (input.right_mouse_down) {
            renderer.camera_yaw += (float)delta_x * 0.005f;
            renderer.camera_pitch += (float)delta_y * 0.005f;
            /* Clamp pitch */
            if (renderer.camera_pitch < 0.1f) renderer.camera_pitch = 0.1f;
            if (renderer.camera_pitch > 1.5f) renderer.camera_pitch = 1.5f;
        }

        /* ── State machine ─────────────────────────────────── */
        switch (mode) {

        case STATE_MENU: {
            renderer.in_lobby = true;
            if (input.left_clicked) {
                float w = (float)renderer.window_width;
                float h = (float)renderer.window_height;
                float cy = h - input.click_y; // flip Y for UI
                
                /* check white */
                if (input.click_x >= w*0.5f - 160 && input.click_x <= w*0.5f - 20 &&
                    cy >= h - 310 && cy <= h - 265) renderer.player_color = COLOR_WHITE;
                /* check black */
                if (input.click_x >= w*0.5f + 20 && input.click_x <= w*0.5f + 160 &&
                    cy >= h - 310 && cy <= h - 265) renderer.player_color = COLOR_BLACK;
                
                /* check easy */
                if (input.click_x >= w*0.5f - 240 && input.click_x <= w*0.5f - 100 &&
                    cy >= h - 470 && cy <= h - 425) { ai_depth = AI_EASY; renderer.ai_difficulty = AI_EASY; }
                /* check med */
                if (input.click_x >= w*0.5f - 70 && input.click_x <= w*0.5f + 70 &&
                    cy >= h - 470 && cy <= h - 425) { ai_depth = AI_MEDIUM; renderer.ai_difficulty = AI_MEDIUM; }
                /* check hard */
                if (input.click_x >= w*0.5f + 100 && input.click_x <= w*0.5f + 240 &&
                    cy >= h - 470 && cy <= h - 425) { ai_depth = AI_HARD; renderer.ai_difficulty = AI_HARD; }

                /* check start (h-550, height 60: top h-550, bot h-490) */
                if (input.click_x >= w*0.5f - 120 && input.click_x <= w*0.5f + 120 &&
                    cy >= h - 550 && cy <= h - 490) {
                    renderer.in_lobby = false;
                    restart_game();
                }

                /* check exit desktop (h-630, height 60) */
                if (input.click_x >= w*0.5f - 120 && input.click_x <= w*0.5f + 120 &&
                    cy >= h - 630 && cy <= h - 570) {
                    glfwSetWindowShouldClose(window, GLFW_TRUE);
                }
            }
            break;
        }

        case STATE_PAUSE: {
            if (input.left_clicked) {
                float w = (float)renderer.window_width;
                float h = (float)renderer.window_height;
                float cy = h - input.click_y;
                
                /* Resume: y=h-350, r=50 */
                if (input.click_x >= w*0.5f - 120 && input.click_x <= w*0.5f + 120 &&
                    cy >= h - 350 && cy <= h - 300) {
                    mode = previous_mode;
                    renderer.is_paused = false;
                }
                
                /* Restart: y=h-430, r=50 */
                if (input.click_x >= w*0.5f - 120 && input.click_x <= w*0.5f + 120 &&
                    cy >= h - 430 && cy <= h - 380) {
                    restart_game();
                }
                
                /* Quit to Lobby: y=h-510, r=50 */
                if (input.click_x >= w*0.5f - 140 && input.click_x <= w*0.5f + 140 &&
                    cy >= h - 510 && cy <= h - 460) {
                    renderer.is_paused = false;
                    mode = STATE_MENU;
                    renderer.in_lobby = true;
                    renderer.game_over = false;
                }
            }
            break;
        }

        case STATE_PLAYER_TURN:
            if (input.left_clicked) {
                int br, bc;
                if (renderer_screen_to_board(&renderer,
                        input.click_x, input.click_y, &br, &bc))
                {
                    if (renderer.has_selection) {
                        /* Try to move to clicked square */
                        if (renderer.valid_moves[br][bc]) {
                            try_player_move(renderer.selected_row,
                                            renderer.selected_col,
                                            br, bc);
                        }
                        /* Clicking same square or invalid = deselect */
                        else if (br == renderer.selected_row &&
                                 bc == renderer.selected_col) {
                            renderer_clear_selection(&renderer);
                        }
                        /* Clicking own piece = reselect */
                        else if (chess_piece_color(game.board[br][bc])
                                 == game.current_turn) {
                            bool grid[8][8];
                            compute_valid_grid(br, bc, grid);
                            renderer_set_selection(&renderer, br, bc, grid);
                        } else {
                            renderer_clear_selection(&renderer);
                        }
                    } else {
                        /* Select own piece */
                        if (chess_piece_color(game.board[br][bc])
                            == game.current_turn) {
                            bool grid[8][8];
                            compute_valid_grid(br, bc, grid);
                            renderer_set_selection(&renderer, br, bc, grid);
                        }
                    }
                }
            }
            if (input.right_clicked) {
                renderer_clear_selection(&renderer);
            }
            break;

        case STATE_ANIMATING:
            renderer_update(&renderer, dt);
            if (!renderer.anim.active) {
                if (game.game_over) {
                    mode = STATE_GAME_OVER;
                } else if (game.current_turn == COLOR_BLACK) {
                    mode = STATE_AI_THINKING;
                } else {
                    mode = STATE_PLAYER_TURN;
                }
            }
            break;

        case STATE_AI_THINKING: {
            /* Find AI move */
            Move ai_move = ai_find_best_move(&game, ai_depth);

            int8_t moving  = game.board[ai_move.from_row][ai_move.from_col];
            int8_t captured = game.board[ai_move.to_row][ai_move.to_col];
            if (ai_move.flags & MOVE_FLAG_EN_PASSANT)
                captured = game.board[ai_move.from_row][ai_move.to_col];

            UndoInfo undo;
            chess_make_move(&game, &ai_move, &undo);
            chess_update_status(&game);

            renderer_animate_move(&renderer,
                ai_move.from_row, ai_move.from_col,
                ai_move.to_row,   ai_move.to_col,
                moving, captured);

            mode = STATE_ANIMATING;
            break;
        }

        case STATE_GAME_OVER:
            if (input.left_clicked) {
                float w = (float)renderer.window_width;
                float h = (float)renderer.window_height;
                float cy = h - input.click_y;
                
                if (input.click_x >= w*0.5f - 140 && input.click_x <= w*0.5f + 140 &&
                    cy >= h - 550 && cy <= h - 490) {
                    mode = STATE_MENU;
                    renderer.in_lobby = true;
                    renderer.game_over = false;
                }
            }
            break;
        }

        /* ── Update & Render ───────────────────────────────── */
        if (mode != STATE_ANIMATING)
            renderer_update(&renderer, dt);

        renderer_render(&renderer, &game);
        glfwSwapBuffers(window);

        /* Clear per-frame input */
        input_end_frame(&input);
    }

    /* ── Cleanup ───────────────────────────────────────────── */
    renderer_cleanup(&renderer);
    glfwDestroyWindow(window);
    glfwTerminate();
    return 0;
}
