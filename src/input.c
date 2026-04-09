/*
 * input.c — GLFW input callbacks and per-frame state management
 */
#include "input.h"
#include <string.h>

/* Global pointer for GLFW callbacks (single-window app) */
static InputState *g_input = NULL;

/* ── Callbacks ─────────────────────────────────────────────── */
static void mouse_button_cb(GLFWwindow *w, int button, int action, int mods) {
    (void)mods;
    if (!g_input) return;
    if (action == GLFW_PRESS) {
        if (button == GLFW_MOUSE_BUTTON_LEFT) {
            g_input->left_clicked = true;
            glfwGetCursorPos(w, &g_input->click_x, &g_input->click_y);
        }
        if (button == GLFW_MOUSE_BUTTON_RIGHT) {
            g_input->right_clicked = true;
            g_input->right_mouse_down = true;
        }
    } else if (action == GLFW_RELEASE) {
        if (button == GLFW_MOUSE_BUTTON_RIGHT) {
            g_input->right_mouse_down = false;
        }
    }
}

static void scroll_cb(GLFWwindow *w, double xoff, double yoff) {
    (void)w; (void)xoff;
    if (g_input) g_input->scroll_delta += (float)yoff;
}

static void key_cb(GLFWwindow *w, int key, int scancode, int action, int mods) {
    (void)w; (void)scancode; (void)mods;
    if (!g_input || action != GLFW_PRESS) return;

    switch (key) {
        case GLFW_KEY_R:      g_input->key_r      = true; break;
        case GLFW_KEY_ESCAPE: g_input->key_escape  = true; break;
        case GLFW_KEY_1:      g_input->key_1       = true; break;
        case GLFW_KEY_2:      g_input->key_2       = true; break;
        case GLFW_KEY_3:      g_input->key_3       = true; break;
        case GLFW_KEY_SPACE:  g_input->key_space   = true; break;
        default: break;
    }
}

/* ── Init ──────────────────────────────────────────────────── */
void input_init(InputState *state, GLFWwindow *window) {
    memset(state, 0, sizeof(*state));
    g_input = state;
    glfwSetMouseButtonCallback(window, mouse_button_cb);
    glfwSetScrollCallback(window, scroll_cb);
    glfwSetKeyCallback(window, key_cb);
}

/* ── End of frame — clear per-frame flags ──────────────────── */
void input_end_frame(InputState *state) {
    state->left_clicked  = false;
    state->right_clicked = false;
    state->scroll_delta  = 0.0f;
    state->key_r         = false;
    state->key_escape    = false;
    state->key_1         = false;
    state->key_2         = false;
    state->key_3         = false;
    state->key_space     = false;
}
