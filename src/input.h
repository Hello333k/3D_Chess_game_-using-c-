/*
 * input.h — Keyboard, mouse, and scroll input handling via GLFW
 */
#ifndef INPUT_H
#define INPUT_H

#include <GLFW/glfw3.h>
#include <stdbool.h>

/* ── Per-frame input state ─────────────────────────────────── */
typedef struct {
    /* Mouse */
    bool   left_clicked;
    bool   right_clicked;
    bool   right_mouse_down;
    double click_x, click_y;
    double mouse_x, mouse_y;
    float  scroll_delta;

    /* Keys (set on press, cleared each frame) */
    bool key_r;        /* Restart */
    bool key_escape;   /* Quit / deselect */
    bool key_1;        /* Difficulty Easy */
    bool key_2;        /* Difficulty Medium */
    bool key_3;        /* Difficulty Hard */
    bool key_space;    /* Start game / confirm */
} InputState;

/* Set up GLFW callbacks. Call once after window creation. */
void input_init(InputState *state, GLFWwindow *window);

/* Call at the END of each frame to reset per-frame flags. */
void input_end_frame(InputState *state);

#endif /* INPUT_H */
