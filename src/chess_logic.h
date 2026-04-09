/*
 * chess_logic.h — Chess rules engine
 * Full standard chess rules: legal moves, check, checkmate, castling,
 * en passant, pawn promotion, stalemate, 50-move rule.
 */
#ifndef CHESS_LOGIC_H
#define CHESS_LOGIC_H

#include <stdint.h>
#include <stdbool.h>

/* ── Piece Types ───────────────────────────────────────────── */
#define PIECE_NONE   0
#define PIECE_PAWN   1
#define PIECE_KNIGHT 2
#define PIECE_BISHOP 3
#define PIECE_ROOK   4
#define PIECE_QUEEN  5
#define PIECE_KING   6

/* ── Colors ────────────────────────────────────────────────── */
#define COLOR_WHITE  1
#define COLOR_BLACK -1

/* ── Move Flags ────────────────────────────────────────────── */
#define MOVE_FLAG_NONE        0x00
#define MOVE_FLAG_CASTLE_K    0x01  /* Kingside castling  */
#define MOVE_FLAG_CASTLE_Q    0x02  /* Queenside castling */
#define MOVE_FLAG_EN_PASSANT  0x04  /* En passant capture */
#define MOVE_FLAG_PROMOTION   0x08  /* Pawn promotion     */
#define MOVE_FLAG_PAWN_DOUBLE 0x10  /* Pawn double push   */

#define MAX_MOVES 256

/* ── Move ──────────────────────────────────────────────────── */
typedef struct {
    int from_row, from_col;
    int to_row, to_col;
    int8_t promotion_piece;   /* Piece type to promote to */
    uint8_t flags;
} Move;

/* ── Undo Info (for make/unmake) ───────────────────────────── */
typedef struct {
    int8_t captured_piece;
    int white_castle_k, white_castle_q;
    int black_castle_k, black_castle_q;
    int en_passant_col;
    int halfmove_clock;
} UndoInfo;

/* ── Game State ────────────────────────────────────────────── */
typedef struct {
    int8_t board[8][8];       /* + = white, − = black, abs = piece type */
    int current_turn;          /* COLOR_WHITE or COLOR_BLACK */
    int white_castle_k;
    int white_castle_q;
    int black_castle_k;
    int black_castle_q;
    int en_passant_col;        /* Column of en-passant target, −1 if none */
    int halfmove_clock;
    int fullmove_number;

    /* Status (updated after each move) */
    bool in_check;
    bool is_checkmate;
    bool is_stalemate;
    bool game_over;
    int  winner;               /* COLOR_WHITE, COLOR_BLACK, or 0 = draw */
} GameState;

/* ── Initialization ────────────────────────────────────────── */
void chess_init(GameState *state);

/* ── Move Generation ───────────────────────────────────────── */
int  chess_generate_legal_moves(const GameState *state, Move moves[MAX_MOVES]);

/* Find a legal move from (fr,fc) to (tr,tc). Returns true and fills *out. */
bool chess_find_legal_move(const GameState *state,
                           int fr, int fc, int tr, int tc, Move *out);

/* ── Make / Unmake ─────────────────────────────────────────── */
void chess_make_move(GameState *state, const Move *move, UndoInfo *undo);
void chess_unmake_move(GameState *state, const Move *move, const UndoInfo *undo);

/* ── Queries ───────────────────────────────────────────────── */
bool chess_is_square_attacked(const GameState *state, int row, int col, int by_color);
bool chess_is_in_check(const GameState *state, int color);
void chess_update_status(GameState *state);

/* ── Helpers ───────────────────────────────────────────────── */
static inline int chess_piece_type(int8_t p)  { return p < 0 ? -p : p; }
static inline int chess_piece_color(int8_t p) { return p > 0 ? COLOR_WHITE : (p < 0 ? COLOR_BLACK : 0); }

#endif /* CHESS_LOGIC_H */
