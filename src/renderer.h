/*
 * renderer.h — OpenGL legacy rendering for 3D chess
 */
#ifndef RENDERER_H
#define RENDERER_H

#include "chess_logic.h"

#ifdef _WIN32
  #include <windows.h>
#endif
#include <GL/gl.h>
#include <GL/glu.h>
#include <GLFW/glfw3.h>
#include <stdbool.h>

/* ── Piece Animation ───────────────────────────────────────── */
typedef struct {
    bool  active;
    int   from_row, from_col;
    int   to_row,   to_col;
    int8_t piece;            /* The piece being moved */
    int8_t captured;         /* Piece that was captured (for visual) */
    float progress;          /* 0.0 → 1.0 */
    float duration;          /* Total animation time (seconds) */
} PieceAnimation;

/* ── Renderer State ────────────────────────────────────────── */
typedef struct {
    GLFWwindow *window;
    int window_width, window_height;

    /* Display lists */
    GLuint piece_lists[7];   /* Index by piece type (1–6), 0 unused */
    GLuint board_list;
    GLuint board_frame_list;

    /* Camera */
    float camera_distance;
    float camera_pitch;      /* Vertical angle in radians */
    float camera_yaw;        /* Horizontal angle in radians */

    /* Picking matrices */
    GLdouble modelview[16];
    GLdouble projection[16];
    GLint    viewport[4];

    /* Selection */
    int  selected_row, selected_col;
    bool has_selection;
    bool valid_moves[8][8];

    /* Animation */
    PieceAnimation anim;

    /* UI state */
    int  ai_difficulty;      /* AI_EASY / AI_MEDIUM / AI_HARD */
    int  player_color;       /* COLOR_WHITE / COLOR_BLACK */
    double game_time;
    int    material_score;
    bool   in_lobby;
    bool   is_paused;
    bool   game_over;
    bool   show_title;
    float  title_timer;
} RendererState;

/* ── API ───────────────────────────────────────────────────── */
void renderer_init(RendererState *rs, GLFWwindow *window);
void renderer_cleanup(RendererState *rs);
void renderer_render(RendererState *rs, const GameState *game);
void renderer_update(RendererState *rs, float dt);

void renderer_animate_move(RendererState *rs,
                           int fr, int fc, int tr, int tc,
                           int8_t piece, int8_t captured);

void renderer_set_selection(RendererState *rs, int row, int col,
                            const bool valid[8][8]);
void renderer_clear_selection(RendererState *rs);

bool renderer_screen_to_board(const RendererState *rs,
                              double sx, double sy,
                              int *out_row, int *out_col);

void renderer_set_window_size(RendererState *rs, int w, int h);

#endif /* RENDERER_H */
