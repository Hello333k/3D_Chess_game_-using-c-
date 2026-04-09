/*
 * ai.c — Minimax AI with Alpha-Beta Pruning
 */
#include "ai.h"
#include <limits.h>
#include <stdlib.h>
#include <string.h>

/* ── Piece values (centipawns) ─────────────────────────────── */
static const int PIECE_VAL[7] = {
    0, 100, 320, 330, 500, 900, 20000
};

/* ── Piece-Square Tables (from White's perspective, row 0=rank1) */

static const int PST_PAWN[8][8] = {
    { 0,  0,  0,  0,  0,  0,  0,  0},
    { 5, 10, 10,-20,-20, 10, 10,  5},
    { 5, -5,-10,  0,  0,-10, -5,  5},
    { 0,  0,  0, 20, 20,  0,  0,  0},
    { 5,  5, 10, 25, 25, 10,  5,  5},
    {10, 10, 20, 30, 30, 20, 10, 10},
    {50, 50, 50, 50, 50, 50, 50, 50},
    { 0,  0,  0,  0,  0,  0,  0,  0}
};

static const int PST_KNIGHT[8][8] = {
    {-50,-40,-30,-30,-30,-30,-40,-50},
    {-40,-20,  0,  5,  5,  0,-20,-40},
    {-30,  5, 10, 15, 15, 10,  5,-30},
    {-30,  0, 15, 20, 20, 15,  0,-30},
    {-30,  5, 15, 20, 20, 15,  5,-30},
    {-30,  0, 10, 15, 15, 10,  0,-30},
    {-40,-20,  0,  0,  0,  0,-20,-40},
    {-50,-40,-30,-30,-30,-30,-40,-50}
};

static const int PST_BISHOP[8][8] = {
    {-20,-10,-10,-10,-10,-10,-10,-20},
    {-10,  5,  0,  0,  0,  0,  5,-10},
    {-10, 10, 10, 10, 10, 10, 10,-10},
    {-10,  0, 10, 10, 10, 10,  0,-10},
    {-10,  5,  5, 10, 10,  5,  5,-10},
    {-10,  0,  5, 10, 10,  5,  0,-10},
    {-10,  0,  0,  0,  0,  0,  0,-10},
    {-20,-10,-10,-10,-10,-10,-10,-20}
};

static const int PST_ROOK[8][8] = {
    { 0,  0,  0,  5,  5,  0,  0,  0},
    {-5,  0,  0,  0,  0,  0,  0, -5},
    {-5,  0,  0,  0,  0,  0,  0, -5},
    {-5,  0,  0,  0,  0,  0,  0, -5},
    {-5,  0,  0,  0,  0,  0,  0, -5},
    {-5,  0,  0,  0,  0,  0,  0, -5},
    { 5, 10, 10, 10, 10, 10, 10,  5},
    { 0,  0,  0,  0,  0,  0,  0,  0}
};

static const int PST_QUEEN[8][8] = {
    {-20,-10,-10, -5, -5,-10,-10,-20},
    {-10,  0,  5,  0,  0,  0,  0,-10},
    {-10,  5,  5,  5,  5,  5,  0,-10},
    {  0,  0,  5,  5,  5,  5,  0, -5},
    { -5,  0,  5,  5,  5,  5,  0, -5},
    {-10,  0,  5,  5,  5,  5,  0,-10},
    {-10,  0,  0,  0,  0,  0,  0,-10},
    {-20,-10,-10, -5, -5,-10,-10,-20}
};

static const int PST_KING[8][8] = {
    { 20, 30, 10,  0,  0, 10, 30, 20},
    { 20, 20,  0,  0,  0,  0, 20, 20},
    {-10,-20,-20,-20,-20,-20,-20,-10},
    {-20,-30,-30,-40,-40,-30,-30,-20},
    {-30,-40,-40,-50,-50,-40,-40,-30},
    {-30,-40,-40,-50,-50,-40,-40,-30},
    {-30,-40,-40,-50,-50,-40,-40,-30},
    {-30,-40,-40,-50,-50,-40,-40,-30}
};

/* ── Positional score for a piece at (r,c) ─────────────────── */
static int pst_score(int type, int color, int r, int c) {
    /* For black, mirror the row */
    int row = (color == COLOR_WHITE) ? r : (7 - r);
    switch (type) {
        case PIECE_PAWN:   return PST_PAWN[row][c];
        case PIECE_KNIGHT: return PST_KNIGHT[row][c];
        case PIECE_BISHOP: return PST_BISHOP[row][c];
        case PIECE_ROOK:   return PST_ROOK[row][c];
        case PIECE_QUEEN:  return PST_QUEEN[row][c];
        case PIECE_KING:   return PST_KING[row][c];
        default: return 0;
    }
}

/* ── Evaluate position (positive = white advantage) ────────── */
int ai_evaluate(const GameState *s) {
    int score = 0;
    for (int r = 0; r < 8; r++) {
        for (int c = 0; c < 8; c++) {
            int8_t p = s->board[r][c];
            if (p == PIECE_NONE) continue;
            int type  = chess_piece_type(p);
            int color = chess_piece_color(p);
            int sign  = (color == COLOR_WHITE) ? 1 : -1;

            score += sign * (PIECE_VAL[type] + pst_score(type, color, r, c));
        }
    }
    return score;
}

/* ── Move ordering score (MVV-LVA) ─────────────────────────── */
static int move_score(const GameState *s, const Move *m) {
    int8_t captured;
    if (m->flags & MOVE_FLAG_EN_PASSANT)
        captured = PIECE_PAWN;
    else {
        int8_t t = s->board[m->to_row][m->to_col];
        captured = chess_piece_type(t);
    }
    if (captured == PIECE_NONE) return 0;

    int attacker = chess_piece_type(s->board[m->from_row][m->from_col]);
    return PIECE_VAL[captured] * 10 - PIECE_VAL[attacker];
}

/* Simple insertion sort for move ordering (small arrays) */
static void sort_moves(const GameState *s, Move moves[], int count) {
    int scores[MAX_MOVES];
    for (int i = 0; i < count; i++)
        scores[i] = move_score(s, &moves[i]);

    for (int i = 1; i < count; i++) {
        Move key_m = moves[i];
        int  key_s = scores[i];
        int j = i - 1;
        while (j >= 0 && scores[j] < key_s) {
            moves[j+1]  = moves[j];
            scores[j+1] = scores[j];
            j--;
        }
        moves[j+1]  = key_m;
        scores[j+1] = key_s;
    }
}

/* ── Alpha-Beta Minimax ────────────────────────────────────── */
static int alpha_beta(GameState *s, int depth, int alpha, int beta, bool maximizing) {
    if (depth == 0)
        return ai_evaluate(s);

    Move moves[MAX_MOVES];
    int count = chess_generate_legal_moves(s, moves);

    /* Terminal: checkmate or stalemate */
    if (count == 0) {
        if (chess_is_in_check(s, s->current_turn))
            return maximizing ? (-100000 + (100 - depth))
                              : ( 100000 - (100 - depth));
        return 0; /* stalemate */
    }

    /* Order moves for better pruning */
    sort_moves(s, moves, count);

    if (maximizing) {
        int best = -999999;
        for (int i = 0; i < count; i++) {
            UndoInfo undo;
            chess_make_move(s, &moves[i], &undo);
            int val = alpha_beta(s, depth - 1, alpha, beta, false);
            chess_unmake_move(s, &moves[i], &undo);

            if (val > best) best = val;
            if (val > alpha) alpha = val;
            if (beta <= alpha) break;
        }
        return best;
    } else {
        int best = 999999;
        for (int i = 0; i < count; i++) {
            UndoInfo undo;
            chess_make_move(s, &moves[i], &undo);
            int val = alpha_beta(s, depth - 1, alpha, beta, true);
            chess_unmake_move(s, &moves[i], &undo);

            if (val < best) best = val;
            if (val < beta) beta = val;
            if (beta <= alpha) break;
        }
        return best;
    }
}

/* ── Find Best Move ────────────────────────────────────────── */
Move ai_find_best_move(GameState *s, int depth) {
    Move moves[MAX_MOVES];
    int count = chess_generate_legal_moves(s, moves);
    sort_moves(s, moves, count);

    bool maximizing = (s->current_turn == COLOR_WHITE);
    int best_score = maximizing ? -999999 : 999999;
    int best_idx = 0;

    for (int i = 0; i < count; i++) {
        UndoInfo undo;
        chess_make_move(s, &moves[i], &undo);
        int val = alpha_beta(s, depth - 1, -999999, 999999, !maximizing);
        chess_unmake_move(s, &moves[i], &undo);

        if (maximizing ? (val > best_score) : (val < best_score)) {
            best_score = val;
            best_idx = i;
        }
    }

    return moves[best_idx];
}
