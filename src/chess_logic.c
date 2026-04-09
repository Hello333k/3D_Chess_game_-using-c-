/*
 * chess_logic.c — Full chess rules implementation
 */
#include "chess_logic.h"
#include <stdlib.h>
#include <string.h>

/* ── Helpers ───────────────────────────────────────────────── */
static inline bool in_bounds(int r, int c) {
    return r >= 0 && r < 8 && c >= 0 && c < 8;
};

static void add_move(Move moves[], int *cnt,
                     int fr, int fc, int tr, int tc,
                     int8_t promo, uint8_t flags)
{
    if (*cnt >= MAX_MOVES) return;
    Move *m  = &moves[*cnt];
    m->from_row = fr;  m->from_col = fc;
    m->to_row   = tr;  m->to_col   = tc;
    m->promotion_piece = promo;
    m->flags    = flags;
    (*cnt)++;
}

/* ── Initialization ────────────────────────────────────────── */
void chess_init(GameState *s) {
    memset(s, 0, sizeof(*s));

    static const int8_t back[8] = {
        PIECE_ROOK, PIECE_KNIGHT, PIECE_BISHOP, PIECE_QUEEN,
        PIECE_KING, PIECE_BISHOP, PIECE_KNIGHT, PIECE_ROOK
    };

    for (int c = 0; c < 8; c++) {
        s->board[0][c] =  back[c];           /* White back rank */
        s->board[1][c] =  PIECE_PAWN;        /* White pawns     */
        s->board[6][c] = -PIECE_PAWN;        /* Black pawns     */
        s->board[7][c] = -back[c];           /* Black back rank */
    }

    s->current_turn     = COLOR_WHITE;
    s->white_castle_k   = 1;
    s->white_castle_q   = 1;
    s->black_castle_k   = 1;
    s->black_castle_q   = 1;
    s->en_passant_col   = -1;
    s->fullmove_number  = 1;
}

/* ── Attack Detection ──────────────────────────────────────── */
bool chess_is_square_attacked(const GameState *s, int row, int col, int by) {
    /* Knight attacks */
    static const int kn[8][2] = {
        {-2,-1},{-2,1},{-1,-2},{-1,2},{1,-2},{1,2},{2,-1},{2,1}
    };
    for (int i = 0; i < 8; i++) {
        int r = row + kn[i][0], c = col + kn[i][1];
        if (in_bounds(r, c) &&
            chess_piece_color(s->board[r][c]) == by &&
            chess_piece_type(s->board[r][c])  == PIECE_KNIGHT)
            return true;
    }

    /* Pawn attacks */
    int pr = (by == COLOR_WHITE) ? row - 1 : row + 1;
    for (int dc = -1; dc <= 1; dc += 2) {
        int pc = col + dc;
        if (in_bounds(pr, pc) &&
            chess_piece_color(s->board[pr][pc]) == by &&
            chess_piece_type(s->board[pr][pc])  == PIECE_PAWN)
            return true;
    }

    /* King attacks */
    static const int kd[8][2] = {
        {-1,-1},{-1,0},{-1,1},{0,-1},{0,1},{1,-1},{1,0},{1,1}
    };
    for (int i = 0; i < 8; i++) {
        int r = row + kd[i][0], c = col + kd[i][1];
        if (in_bounds(r, c) &&
            chess_piece_color(s->board[r][c]) == by &&
            chess_piece_type(s->board[r][c])  == PIECE_KING)
            return true;
    }

    /* Diagonal sliders (bishop, queen) */
    static const int dd[4][2] = {{-1,-1},{-1,1},{1,-1},{1,1}};
    for (int d = 0; d < 4; d++) {
        for (int dist = 1; dist < 8; dist++) {
            int r = row + dd[d][0]*dist, c = col + dd[d][1]*dist;
            if (!in_bounds(r, c)) break;
            int8_t p = s->board[r][c];
            if (p != PIECE_NONE) {
                if (chess_piece_color(p) == by) {
                    int t = chess_piece_type(p);
                    if (t == PIECE_BISHOP || t == PIECE_QUEEN) return true;
                }
                break;
            }
        }
    }

    /* Straight sliders (rook, queen) */
    static const int sd[4][2] = {{-1,0},{1,0},{0,-1},{0,1}};
    for (int d = 0; d < 4; d++) {
        for (int dist = 1; dist < 8; dist++) {
            int r = row + sd[d][0]*dist, c = col + sd[d][1]*dist;
            if (!in_bounds(r, c)) break;
            int8_t p = s->board[r][c];
            if (p != PIECE_NONE) {
                if (chess_piece_color(p) == by) {
                    int t = chess_piece_type(p);
                    if (t == PIECE_ROOK || t == PIECE_QUEEN) return true;
                }
                break;
            }
        }
    }

    return false;
}

bool chess_is_in_check(const GameState *s, int color) {
    for (int r = 0; r < 8; r++)
        for (int c = 0; c < 8; c++)
            if (s->board[r][c] == PIECE_KING * color)
                return chess_is_square_attacked(s, r, c, -color);
    return false;
}

/* ── Pseudo-legal Move Generation ──────────────────────────── */
static int gen_pseudo(const GameState *s, Move moves[MAX_MOVES]) {
    int cnt = 0;
    int col = s->current_turn;

    for (int r = 0; r < 8; r++) {
        for (int c = 0; c < 8; c++) {
            int8_t piece = s->board[r][c];
            if (chess_piece_color(piece) != col) continue;
            int type = chess_piece_type(piece);

            switch (type) {

            /* ── Pawn ─────────────────────────────── */
            case PIECE_PAWN: {
                int dir    = (col == COLOR_WHITE) ? 1 : -1;
                int start  = (col == COLOR_WHITE) ? 1 : 6;
                int promo  = (col == COLOR_WHITE) ? 7 : 0;
                int nr     = r + dir;

                /* Forward one */
                if (in_bounds(nr, c) && s->board[nr][c] == PIECE_NONE) {
                    if (nr == promo) {
                        add_move(moves,&cnt,r,c,nr,c,PIECE_QUEEN, MOVE_FLAG_PROMOTION);
                        add_move(moves,&cnt,r,c,nr,c,PIECE_ROOK,  MOVE_FLAG_PROMOTION);
                        add_move(moves,&cnt,r,c,nr,c,PIECE_BISHOP,MOVE_FLAG_PROMOTION);
                        add_move(moves,&cnt,r,c,nr,c,PIECE_KNIGHT,MOVE_FLAG_PROMOTION);
                    } else {
                        add_move(moves,&cnt,r,c,nr,c,0,MOVE_FLAG_NONE);
                    }
                    /* Forward two */
                    if (r == start) {
                        int nr2 = r + 2*dir;
                        if (s->board[nr2][c] == PIECE_NONE)
                            add_move(moves,&cnt,r,c,nr2,c,0,MOVE_FLAG_PAWN_DOUBLE);
                    }
                }

                /* Diagonal captures + en passant */
                for (int dc = -1; dc <= 1; dc += 2) {
                    int nc = c + dc;
                    if (!in_bounds(nr, nc)) continue;

                    int8_t tgt = s->board[nr][nc];
                    if (tgt != PIECE_NONE && chess_piece_color(tgt) != col) {
                        if (nr == promo) {
                            add_move(moves,&cnt,r,c,nr,nc,PIECE_QUEEN, MOVE_FLAG_PROMOTION);
                            add_move(moves,&cnt,r,c,nr,nc,PIECE_ROOK,  MOVE_FLAG_PROMOTION);
                            add_move(moves,&cnt,r,c,nr,nc,PIECE_BISHOP,MOVE_FLAG_PROMOTION);
                            add_move(moves,&cnt,r,c,nr,nc,PIECE_KNIGHT,MOVE_FLAG_PROMOTION);
                        } else {
                            add_move(moves,&cnt,r,c,nr,nc,0,MOVE_FLAG_NONE);
                        }
                    }
                    /* En passant */
                    else if (s->en_passant_col == nc) {
                        int ep_row = (col == COLOR_WHITE) ? 4 : 3;
                        if (r == ep_row)
                            add_move(moves,&cnt,r,c,nr,nc,0,MOVE_FLAG_EN_PASSANT);
                    }
                }
                break;
            }

            /* ── Knight ───────────────────────────── */
            case PIECE_KNIGHT: {
                static const int km[8][2] = {
                    {-2,-1},{-2,1},{-1,-2},{-1,2},
                    {1,-2},{1,2},{2,-1},{2,1}
                };
                for (int i = 0; i < 8; i++) {
                    int nr = r+km[i][0], nc = c+km[i][1];
                    if (!in_bounds(nr,nc)) continue;
                    int8_t t = s->board[nr][nc];
                    if (t == PIECE_NONE || chess_piece_color(t) != col)
                        add_move(moves,&cnt,r,c,nr,nc,0,MOVE_FLAG_NONE);
                }
                break;
            }

            /* ── Bishop ───────────────────────────── */
            case PIECE_BISHOP: {
                static const int bd[4][2] = {{-1,-1},{-1,1},{1,-1},{1,1}};
                for (int d = 0; d < 4; d++)
                    for (int dist = 1; dist < 8; dist++) {
                        int nr = r+bd[d][0]*dist, nc = c+bd[d][1]*dist;
                        if (!in_bounds(nr,nc)) break;
                        int8_t t = s->board[nr][nc];
                        if (t == PIECE_NONE) {
                            add_move(moves,&cnt,r,c,nr,nc,0,MOVE_FLAG_NONE);
                        } else {
                            if (chess_piece_color(t) != col)
                                add_move(moves,&cnt,r,c,nr,nc,0,MOVE_FLAG_NONE);
                            break;
                        }
                    }
                break;
            }

            /* ── Rook ─────────────────────────────── */
            case PIECE_ROOK: {
                static const int rd[4][2] = {{-1,0},{1,0},{0,-1},{0,1}};
                for (int d = 0; d < 4; d++)
                    for (int dist = 1; dist < 8; dist++) {
                        int nr = r+rd[d][0]*dist, nc = c+rd[d][1]*dist;
                        if (!in_bounds(nr,nc)) break;
                        int8_t t = s->board[nr][nc];
                        if (t == PIECE_NONE) {
                            add_move(moves,&cnt,r,c,nr,nc,0,MOVE_FLAG_NONE);
                        } else {
                            if (chess_piece_color(t) != col)
                                add_move(moves,&cnt,r,c,nr,nc,0,MOVE_FLAG_NONE);
                            break;
                        }
                    }
                break;
            }

            /* ── Queen ────────────────────────────── */
            case PIECE_QUEEN: {
                static const int qd[8][2] = {
                    {-1,-1},{-1,0},{-1,1},{0,-1},
                    {0,1},{1,-1},{1,0},{1,1}
                };
                for (int d = 0; d < 8; d++)
                    for (int dist = 1; dist < 8; dist++) {
                        int nr = r+qd[d][0]*dist, nc = c+qd[d][1]*dist;
                        if (!in_bounds(nr,nc)) break;
                        int8_t t = s->board[nr][nc];
                        if (t == PIECE_NONE) {
                            add_move(moves,&cnt,r,c,nr,nc,0,MOVE_FLAG_NONE);
                        } else {
                            if (chess_piece_color(t) != col)
                                add_move(moves,&cnt,r,c,nr,nc,0,MOVE_FLAG_NONE);
                            break;
                        }
                    }
                break;
            }

            /* ── King ─────────────────────────────── */
            case PIECE_KING: {
                static const int kd[8][2] = {
                    {-1,-1},{-1,0},{-1,1},{0,-1},
                    {0,1},{1,-1},{1,0},{1,1}
                };
                for (int i = 0; i < 8; i++) {
                    int nr = r+kd[i][0], nc = c+kd[i][1];
                    if (!in_bounds(nr,nc)) continue;
                    int8_t t = s->board[nr][nc];
                    if (t == PIECE_NONE || chess_piece_color(t) != col)
                        add_move(moves,&cnt,r,c,nr,nc,0,MOVE_FLAG_NONE);
                }

                /* Castling */
                if (col == COLOR_WHITE && r == 0 && c == 4) {
                    /* Kingside */
                    if (s->white_castle_k &&
                        s->board[0][5] == PIECE_NONE &&
                        s->board[0][6] == PIECE_NONE &&
                        chess_piece_type(s->board[0][7]) == PIECE_ROOK &&
                        chess_piece_color(s->board[0][7]) == COLOR_WHITE &&
                        !chess_is_square_attacked(s,0,4,COLOR_BLACK) &&
                        !chess_is_square_attacked(s,0,5,COLOR_BLACK) &&
                        !chess_is_square_attacked(s,0,6,COLOR_BLACK))
                        add_move(moves,&cnt,0,4,0,6,0,MOVE_FLAG_CASTLE_K);
                    /* Queenside */
                    if (s->white_castle_q &&
                        s->board[0][3] == PIECE_NONE &&
                        s->board[0][2] == PIECE_NONE &&
                        s->board[0][1] == PIECE_NONE &&
                        chess_piece_type(s->board[0][0]) == PIECE_ROOK &&
                        chess_piece_color(s->board[0][0]) == COLOR_WHITE &&
                        !chess_is_square_attacked(s,0,4,COLOR_BLACK) &&
                        !chess_is_square_attacked(s,0,3,COLOR_BLACK) &&
                        !chess_is_square_attacked(s,0,2,COLOR_BLACK))
                        add_move(moves,&cnt,0,4,0,2,0,MOVE_FLAG_CASTLE_Q);
                }
                if (col == COLOR_BLACK && r == 7 && c == 4) {
                    if (s->black_castle_k &&
                        s->board[7][5] == PIECE_NONE &&
                        s->board[7][6] == PIECE_NONE &&
                        chess_piece_type(s->board[7][7]) == PIECE_ROOK &&
                        chess_piece_color(s->board[7][7]) == COLOR_BLACK &&
                        !chess_is_square_attacked(s,7,4,COLOR_WHITE) &&
                        !chess_is_square_attacked(s,7,5,COLOR_WHITE) &&
                        !chess_is_square_attacked(s,7,6,COLOR_WHITE))
                        add_move(moves,&cnt,7,4,7,6,0,MOVE_FLAG_CASTLE_K);
                    if (s->black_castle_q &&
                        s->board[7][3] == PIECE_NONE &&
                        s->board[7][2] == PIECE_NONE &&
                        s->board[7][1] == PIECE_NONE &&
                        chess_piece_type(s->board[7][0]) == PIECE_ROOK &&
                        chess_piece_color(s->board[7][0]) == COLOR_BLACK &&
                        !chess_is_square_attacked(s,7,4,COLOR_WHITE) &&
                        !chess_is_square_attacked(s,7,3,COLOR_WHITE) &&
                        !chess_is_square_attacked(s,7,2,COLOR_WHITE))
                        add_move(moves,&cnt,7,4,7,2,0,MOVE_FLAG_CASTLE_Q);
                }
                break;
            }

            default: break;
            }
        }
    }
    return cnt;
}

/* ── Legal Move Generation ─────────────────────────────────── */
int chess_generate_legal_moves(const GameState *s, Move moves[MAX_MOVES]) {
    Move pseudo[MAX_MOVES];
    int pcnt = gen_pseudo(s, pseudo);
    int lcnt = 0;

    /* Use a mutable copy for make/unmake */
    GameState tmp;
    memcpy(&tmp, s, sizeof(GameState));

    for (int i = 0; i < pcnt; i++) {
        UndoInfo undo;
        chess_make_move(&tmp, &pseudo[i], &undo);
        if (!chess_is_in_check(&tmp, s->current_turn))
            moves[lcnt++] = pseudo[i];
        chess_unmake_move(&tmp, &pseudo[i], &undo);
    }
    return lcnt;
}

bool chess_find_legal_move(const GameState *s,
                           int fr, int fc, int tr, int tc, Move *out)
{
    Move moves[MAX_MOVES];
    int cnt = chess_generate_legal_moves(s, moves);
    for (int i = 0; i < cnt; i++) {
        if (moves[i].from_row == fr && moves[i].from_col == fc &&
            moves[i].to_row   == tr && moves[i].to_col   == tc) {
            *out = moves[i];
            return true;
        }
    }
    return false;
}

/* ── Make Move ─────────────────────────────────────────────── */
void chess_make_move(GameState *s, const Move *m, UndoInfo *u) {
    /* Save undo state */
    u->white_castle_k = s->white_castle_k;
    u->white_castle_q = s->white_castle_q;
    u->black_castle_k = s->black_castle_k;
    u->black_castle_q = s->black_castle_q;
    u->en_passant_col = s->en_passant_col;
    u->halfmove_clock = s->halfmove_clock;

    int8_t piece = s->board[m->from_row][m->from_col];
    int color = chess_piece_color(piece);
    int type  = chess_piece_type(piece);

    /* En passant capture: captured pawn is on same row as moving pawn */
    if (m->flags & MOVE_FLAG_EN_PASSANT) {
        u->captured_piece = s->board[m->from_row][m->to_col];
        s->board[m->from_row][m->to_col] = PIECE_NONE;
    } else {
        u->captured_piece = s->board[m->to_row][m->to_col];
    }

    /* Move the piece */
    s->board[m->to_row][m->to_col]     = piece;
    s->board[m->from_row][m->from_col] = PIECE_NONE;

    /* Promotion */
    if (m->flags & MOVE_FLAG_PROMOTION)
        s->board[m->to_row][m->to_col] = m->promotion_piece * color;

    /* Castling — move the rook */
    if (m->flags & MOVE_FLAG_CASTLE_K) {
        int row = m->from_row;
        s->board[row][5] = s->board[row][7];
        s->board[row][7] = PIECE_NONE;
    } else if (m->flags & MOVE_FLAG_CASTLE_Q) {
        int row = m->from_row;
        s->board[row][3] = s->board[row][0];
        s->board[row][0] = PIECE_NONE;
    }

    /* Update en passant column */
    s->en_passant_col = (m->flags & MOVE_FLAG_PAWN_DOUBLE) ? m->to_col : -1;

    /* Update castling rights */
    if (type == PIECE_KING) {
        if (color == COLOR_WHITE) { s->white_castle_k = 0; s->white_castle_q = 0; }
        else                      { s->black_castle_k = 0; s->black_castle_q = 0; }
    }
    if (type == PIECE_ROOK) {
        if (color == COLOR_WHITE) {
            if (m->from_row == 0 && m->from_col == 0) s->white_castle_q = 0;
            if (m->from_row == 0 && m->from_col == 7) s->white_castle_k = 0;
        } else {
            if (m->from_row == 7 && m->from_col == 0) s->black_castle_q = 0;
            if (m->from_row == 7 && m->from_col == 7) s->black_castle_k = 0;
        }
    }
    /* Capturing a rook removes that side's castling right */
    if (m->to_row == 0 && m->to_col == 0) s->white_castle_q = 0;
    if (m->to_row == 0 && m->to_col == 7) s->white_castle_k = 0;
    if (m->to_row == 7 && m->to_col == 0) s->black_castle_q = 0;
    if (m->to_row == 7 && m->to_col == 7) s->black_castle_k = 0;

    /* Half-move clock */
    s->halfmove_clock = (type == PIECE_PAWN || u->captured_piece != PIECE_NONE)
                         ? 0 : s->halfmove_clock + 1;

    /* Full move number */
    if (color == COLOR_BLACK) s->fullmove_number++;

    /* Switch turn */
    s->current_turn = -color;
}

/* ── Unmake Move ───────────────────────────────────────────── */
void chess_unmake_move(GameState *s, const Move *m, const UndoInfo *u) {
    int8_t piece = s->board[m->to_row][m->to_col];
    int color = chess_piece_color(piece);

    /* Undo promotion */
    if (m->flags & MOVE_FLAG_PROMOTION)
        piece = PIECE_PAWN * color;

    /* Move piece back */
    s->board[m->from_row][m->from_col] = piece;

    /* Restore captured piece */
    if (m->flags & MOVE_FLAG_EN_PASSANT) {
        s->board[m->to_row][m->to_col] = PIECE_NONE;
        s->board[m->from_row][m->to_col] = u->captured_piece;
    } else {
        s->board[m->to_row][m->to_col] = u->captured_piece;
    }

    /* Undo castling rook move */
    if (m->flags & MOVE_FLAG_CASTLE_K) {
        int row = m->from_row;
        s->board[row][7] = s->board[row][5];
        s->board[row][5] = PIECE_NONE;
    } else if (m->flags & MOVE_FLAG_CASTLE_Q) {
        int row = m->from_row;
        s->board[row][0] = s->board[row][3];
        s->board[row][3] = PIECE_NONE;
    }

    /* Restore saved state */
    s->white_castle_k = u->white_castle_k;
    s->white_castle_q = u->white_castle_q;
    s->black_castle_k = u->black_castle_k;
    s->black_castle_q = u->black_castle_q;
    s->en_passant_col = u->en_passant_col;
    s->halfmove_clock = u->halfmove_clock;
    s->current_turn   = color;

    if (color == COLOR_BLACK) s->fullmove_number--;
}

/* ── Update Status ─────────────────────────────────────────── */
void chess_update_status(GameState *s) {
    s->in_check = chess_is_in_check(s, s->current_turn);

    Move moves[MAX_MOVES];
    int cnt = chess_generate_legal_moves(s, moves);

    if (cnt == 0) {
        s->game_over = true;
        if (s->in_check) {
            s->is_checkmate = true;
            s->winner = -s->current_turn;
        } else {
            s->is_stalemate = true;
            s->winner = 0;
        }
    }

    /* 50-move rule */
    if (s->halfmove_clock >= 100) {
        s->game_over    = true;
        s->is_stalemate = true;
        s->winner       = 0;
    }
}
