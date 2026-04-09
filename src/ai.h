/*
 * ai.h — Chess AI using Minimax with Alpha-Beta Pruning
 */
#ifndef AI_H
#define AI_H

#include "chess_logic.h"

/* ── Difficulty Levels (search depth in plies) ─────────────── */
#define AI_EASY   2
#define AI_MEDIUM 3
#define AI_HARD   4

/* Find the best move for the current player at the given depth. */
Move ai_find_best_move(GameState *state, int depth);

/* Evaluate a position. Positive = white advantage. */
int ai_evaluate(const GameState *state);

#endif /* AI_H */
