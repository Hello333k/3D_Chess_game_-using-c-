/*
 * renderer.c — OpenGL legacy pipeline renderer for 3D chess
 *
 * Uses fixed-function pipeline with display lists for optimal
 * performance on integrated GPUs. All piece geometry is procedurally
 * generated via surfaces of revolution.
 */
#include "renderer.h"
#include "ai.h"
#include <math.h>
#include <string.h>
#include <stdio.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

#define LATHE_SEGMENTS 20

/* ══════════════════════════════════════════════════════════════
 *  BITMAP FONT (5×7 pixels, ASCII 32–90)
 * ══════════════════════════════════════════════════════════════ */
static const unsigned char font5x7[][7] = {
    /* 32 SPC */ {0x00,0x00,0x00,0x00,0x00,0x00,0x00},
    /* 33 !   */ {0x04,0x04,0x04,0x04,0x04,0x00,0x04},
    /* 34 "   */ {0x0A,0x0A,0x00,0x00,0x00,0x00,0x00},
    /* 35 #   */ {0x0A,0x1F,0x0A,0x0A,0x1F,0x0A,0x00},
    /* 36 $   */ {0x04,0x0F,0x14,0x0E,0x05,0x1E,0x04},
    /* 37 %   */ {0x18,0x19,0x02,0x04,0x08,0x13,0x03},
    /* 38 &   */ {0x0C,0x12,0x14,0x08,0x15,0x12,0x0D},
    /* 39 '   */ {0x04,0x04,0x00,0x00,0x00,0x00,0x00},
    /* 40 (   */ {0x02,0x04,0x08,0x08,0x08,0x04,0x02},
    /* 41 )   */ {0x08,0x04,0x02,0x02,0x02,0x04,0x08},
    /* 42 *   */ {0x04,0x15,0x0E,0x1F,0x0E,0x15,0x04},
    /* 43 +   */ {0x00,0x04,0x04,0x1F,0x04,0x04,0x00},
    /* 44 ,   */ {0x00,0x00,0x00,0x00,0x00,0x04,0x08},
    /* 45 -   */ {0x00,0x00,0x00,0x1F,0x00,0x00,0x00},
    /* 46 .   */ {0x00,0x00,0x00,0x00,0x00,0x00,0x04},
    /* 47 /   */ {0x01,0x02,0x04,0x08,0x10,0x00,0x00},
    /* 48 0   */ {0x0E,0x11,0x13,0x15,0x19,0x11,0x0E},
    /* 49 1   */ {0x04,0x0C,0x04,0x04,0x04,0x04,0x0E},
    /* 50 2   */ {0x0E,0x11,0x01,0x06,0x08,0x10,0x1F},
    /* 51 3   */ {0x0E,0x11,0x01,0x06,0x01,0x11,0x0E},
    /* 52 4   */ {0x02,0x06,0x0A,0x12,0x1F,0x02,0x02},
    /* 53 5   */ {0x1F,0x10,0x1E,0x01,0x01,0x11,0x0E},
    /* 54 6   */ {0x06,0x08,0x10,0x1E,0x11,0x11,0x0E},
    /* 55 7   */ {0x1F,0x01,0x02,0x04,0x08,0x08,0x08},
    /* 56 8   */ {0x0E,0x11,0x11,0x0E,0x11,0x11,0x0E},
    /* 57 9   */ {0x0E,0x11,0x11,0x0F,0x01,0x02,0x0C},
    /* 58 :   */ {0x00,0x00,0x04,0x00,0x04,0x00,0x00},
    /* 59 ;   */ {0x00,0x00,0x04,0x00,0x04,0x04,0x08},
    /* 60 <   */ {0x02,0x04,0x08,0x10,0x08,0x04,0x02},
    /* 61 =   */ {0x00,0x00,0x1F,0x00,0x1F,0x00,0x00},
    /* 62 >   */ {0x08,0x04,0x02,0x01,0x02,0x04,0x08},
    /* 63 ?   */ {0x0E,0x11,0x01,0x02,0x04,0x00,0x04},
    /* 64 @   */ {0x0E,0x11,0x17,0x15,0x17,0x10,0x0E},
    /* 65 A   */ {0x0E,0x11,0x11,0x1F,0x11,0x11,0x11},
    /* 66 B   */ {0x1E,0x11,0x11,0x1E,0x11,0x11,0x1E},
    /* 67 C   */ {0x0E,0x11,0x10,0x10,0x10,0x11,0x0E},
    /* 68 D   */ {0x1C,0x12,0x11,0x11,0x11,0x12,0x1C},
    /* 69 E   */ {0x1F,0x10,0x10,0x1E,0x10,0x10,0x1F},
    /* 70 F   */ {0x1F,0x10,0x10,0x1E,0x10,0x10,0x10},
    /* 71 G   */ {0x0E,0x11,0x10,0x17,0x11,0x11,0x0F},
    /* 72 H   */ {0x11,0x11,0x11,0x1F,0x11,0x11,0x11},
    /* 73 I   */ {0x0E,0x04,0x04,0x04,0x04,0x04,0x0E},
    /* 74 J   */ {0x07,0x02,0x02,0x02,0x02,0x12,0x0C},
    /* 75 K   */ {0x11,0x12,0x14,0x18,0x14,0x12,0x11},
    /* 76 L   */ {0x10,0x10,0x10,0x10,0x10,0x10,0x1F},
    /* 77 M   */ {0x11,0x1B,0x15,0x15,0x11,0x11,0x11},
    /* 78 N   */ {0x11,0x19,0x15,0x13,0x11,0x11,0x11},
    /* 79 O   */ {0x0E,0x11,0x11,0x11,0x11,0x11,0x0E},
    /* 80 P   */ {0x1E,0x11,0x11,0x1E,0x10,0x10,0x10},
    /* 81 Q   */ {0x0E,0x11,0x11,0x11,0x15,0x12,0x0D},
    /* 82 R   */ {0x1E,0x11,0x11,0x1E,0x14,0x12,0x11},
    /* 83 S   */ {0x0E,0x11,0x10,0x0E,0x01,0x11,0x0E},
    /* 84 T   */ {0x1F,0x04,0x04,0x04,0x04,0x04,0x04},
    /* 85 U   */ {0x11,0x11,0x11,0x11,0x11,0x11,0x0E},
    /* 86 V   */ {0x11,0x11,0x11,0x11,0x0A,0x0A,0x04},
    /* 87 W   */ {0x11,0x11,0x11,0x15,0x15,0x1B,0x11},
    /* 88 X   */ {0x11,0x11,0x0A,0x04,0x0A,0x11,0x11},
    /* 89 Y   */ {0x11,0x11,0x0A,0x04,0x04,0x04,0x04},
    /* 90 Z   */ {0x1F,0x01,0x02,0x04,0x08,0x10,0x1F},
};
#define FONT_FIRST 32
#define FONT_LAST  90

/* ── Draw a text string in screen coordinates (ortho) ──────── */
static void draw_text(const char *text, float x, float y,
                      float scale, float r, float g, float b)
{
    glColor3f(r, g, b);
    float cw = 6.0f * scale;   /* char cell width  */
    int len = (int)strlen(text);
    float sx = x - (len * cw) * 0.5f;   /* center horizontally */

    for (int i = 0; i < len; i++) {
        int ch = (unsigned char)text[i];
        if (ch < FONT_FIRST || ch > FONT_LAST) { continue; }
        const unsigned char *glyph = font5x7[ch - FONT_FIRST];
        float cx = sx + i * cw;

        for (int row = 0; row < 7; row++) {
            unsigned char bits = glyph[row];
            for (int col = 0; col < 5; col++) {
                if (bits & (0x10 >> col)) {
                    float px = cx + col * scale;
                    float py = y + (6 - row) * scale;
                    glBegin(GL_QUADS);
                    glVertex2f(px,         py);
                    glVertex2f(px + scale, py);
                    glVertex2f(px + scale, py + scale);
                    glVertex2f(px,         py + scale);
                    glEnd();
                }
            }
        }
    }
}

/* ══════════════════════════════════════════════════════════════
 *  PROCEDURAL GEOMETRY
 * ══════════════════════════════════════════════════════════════ */

/* Generate a surface of revolution from a 2D profile.
 * profile[i] = {radius, height}.  Rotated around Y axis. */
static void lathe(const float prof[][2], int n, int segs) {
    for (int i = 0; i < n - 1; i++) {
        float r0 = prof[i][0],   y0 = prof[i][1];
        float r1 = prof[i+1][0], y1 = prof[i+1][1];
        float dr = r1 - r0, dy = y1 - y0;
        float len = sqrtf(dr*dr + dy*dy);
        if (len < 1e-6f) continue;
        float nr = dy / len, ny = -dr / len;

        glBegin(GL_TRIANGLE_STRIP);
        for (int j = 0; j <= segs; j++) {
            float a = (float)j / segs * 2.0f * (float)M_PI;
            float ca = cosf(a), sa = sinf(a);
            glNormal3f(nr*ca, ny, nr*sa);
            glVertex3f(r1*ca, y1, r1*sa);
            glVertex3f(r0*ca, y0, r0*sa);
        }
        glEnd();
    }

    /* Bottom cap */
    if (prof[0][0] > 0.001f) {
        glNormal3f(0, -1, 0);
        glBegin(GL_TRIANGLE_FAN);
        glVertex3f(0, prof[0][1], 0);
        for (int j = segs; j >= 0; j--) {
            float a = (float)j / segs * 2.0f * (float)M_PI;
            glVertex3f(prof[0][0]*cosf(a), prof[0][1], prof[0][0]*sinf(a));
        }
        glEnd();
    }

    /* Top cap */
    int last = n - 1;
    if (prof[last][0] > 0.001f) {
        glNormal3f(0, 1, 0);
        glBegin(GL_TRIANGLE_FAN);
        glVertex3f(0, prof[last][1], 0);
        for (int j = 0; j <= segs; j++) {
            float a = (float)j / segs * 2.0f * (float)M_PI;
            glVertex3f(prof[last][0]*cosf(a), prof[last][1], prof[last][0]*sinf(a));
        }
        glEnd();
    }
}

/* Draw an axis-aligned box centered at (cx,cy,cz) with half-extents (hx,hy,hz) */
static void draw_box(float cx, float cy, float cz,
                     float hx, float hy, float hz)
{
    float x0=cx-hx, x1=cx+hx;
    float y0=cy-hy, y1=cy+hy;
    float z0=cz-hz, z1=cz+hz;

    glBegin(GL_QUADS);
    /* Front  (+Z) */
    glNormal3f(0,0,1);
    glVertex3f(x0,y0,z1); glVertex3f(x1,y0,z1);
    glVertex3f(x1,y1,z1); glVertex3f(x0,y1,z1);
    /* Back   (−Z) */
    glNormal3f(0,0,-1);
    glVertex3f(x1,y0,z0); glVertex3f(x0,y0,z0);
    glVertex3f(x0,y1,z0); glVertex3f(x1,y1,z0);
    /* Left   (−X) */
    glNormal3f(-1,0,0);
    glVertex3f(x0,y0,z0); glVertex3f(x0,y0,z1);
    glVertex3f(x0,y1,z1); glVertex3f(x0,y1,z0);
    /* Right  (+X) */
    glNormal3f(1,0,0);
    glVertex3f(x1,y0,z1); glVertex3f(x1,y0,z0);
    glVertex3f(x1,y1,z0); glVertex3f(x1,y1,z1);
    /* Top    (+Y) */
    glNormal3f(0,1,0);
    glVertex3f(x0,y1,z1); glVertex3f(x1,y1,z1);
    glVertex3f(x1,y1,z0); glVertex3f(x0,y1,z0);
    /* Bottom (−Y) */
    glNormal3f(0,-1,0);
    glVertex3f(x0,y0,z0); glVertex3f(x1,y0,z0);
    glVertex3f(x1,y0,z1); glVertex3f(x0,y0,z1);
    glEnd();
}

/* ── Piece Profiles ────────────────────────────────────────── */

static const float prof_pawn[][2] = {
    {0.28f,0.00f},{0.30f,0.02f},{0.27f,0.05f},
    {0.14f,0.10f},{0.10f,0.18f},{0.08f,0.26f},
    {0.05f,0.30f},{0.14f,0.34f},{0.17f,0.42f},
    {0.14f,0.48f},{0.08f,0.52f},{0.00f,0.56f},
};
#define PAWN_N (sizeof(prof_pawn)/sizeof(prof_pawn[0]))

static const float prof_rook[][2] = {
    {0.30f,0.00f},{0.32f,0.02f},{0.28f,0.05f},
    {0.17f,0.10f},{0.14f,0.16f},{0.14f,0.48f},
    {0.20f,0.50f},{0.22f,0.52f},{0.22f,0.62f},
};
#define ROOK_N (sizeof(prof_rook)/sizeof(prof_rook[0]))

static const float prof_bishop[][2] = {
    {0.28f,0.00f},{0.30f,0.02f},{0.27f,0.05f},
    {0.16f,0.10f},{0.12f,0.18f},{0.12f,0.30f},
    {0.14f,0.38f},{0.16f,0.48f},{0.13f,0.58f},
    {0.08f,0.66f},{0.04f,0.72f},{0.00f,0.78f},
};
#define BISHOP_N (sizeof(prof_bishop)/sizeof(prof_bishop[0]))

static const float prof_queen[][2] = {
    {0.30f,0.00f},{0.32f,0.02f},{0.28f,0.05f},
    {0.18f,0.10f},{0.14f,0.18f},{0.14f,0.40f},
    {0.16f,0.48f},{0.18f,0.56f},{0.16f,0.64f},
    {0.12f,0.70f},{0.08f,0.74f},{0.12f,0.78f},
    {0.10f,0.82f},{0.05f,0.86f},{0.00f,0.88f},
};
#define QUEEN_N (sizeof(prof_queen)/sizeof(prof_queen[0]))

static const float prof_king_body[][2] = {
    {0.30f,0.00f},{0.32f,0.02f},{0.28f,0.05f},
    {0.18f,0.10f},{0.14f,0.18f},{0.14f,0.42f},
    {0.17f,0.48f},{0.19f,0.55f},{0.16f,0.62f},
    {0.12f,0.68f},{0.08f,0.72f},{0.06f,0.76f},
};
#define KING_BODY_N (sizeof(prof_king_body)/sizeof(prof_king_body[0]))

static const float prof_knight_base[][2] = {
    {0.28f,0.00f},{0.30f,0.02f},{0.27f,0.05f},
    {0.16f,0.10f},{0.13f,0.18f},{0.13f,0.32f},
};
#define KNIGHT_BASE_N (sizeof(prof_knight_base)/sizeof(prof_knight_base[0]))

/* ══════════════════════════════════════════════════════════════
 *  DISPLAY LIST CREATION
 * ══════════════════════════════════════════════════════════════ */

static void create_piece_lists(RendererState *rs) {
    /* PAWN */
    rs->piece_lists[PIECE_PAWN] = glGenLists(1);
    glNewList(rs->piece_lists[PIECE_PAWN], GL_COMPILE);
    lathe(prof_pawn, PAWN_N, LATHE_SEGMENTS);
    glEndList();

    /* ROOK */
    rs->piece_lists[PIECE_ROOK] = glGenLists(1);
    glNewList(rs->piece_lists[PIECE_ROOK], GL_COMPILE);
    lathe(prof_rook, ROOK_N, LATHE_SEGMENTS);
    /* Add small battlements on top using boxes */
    {
        float top_y = 0.62f;
        float R = 0.22f;
        int teeth = 4;
        for (int i = 0; i < teeth; i++) {
            float a = (float)i / teeth * 2.0f * (float)M_PI;
            float bx = R * 0.85f * cosf(a);
            float bz = R * 0.85f * sinf(a);
            draw_box(bx, top_y + 0.04f, bz, 0.06f, 0.04f, 0.06f);
        }
    }
    glEndList();

    /* KNIGHT */
    rs->piece_lists[PIECE_KNIGHT] = glGenLists(1);
    glNewList(rs->piece_lists[PIECE_KNIGHT], GL_COMPILE);
    lathe(prof_knight_base, KNIGHT_BASE_N, LATHE_SEGMENTS);
    /* Horse head: angled elongated box */
    {
        float base_y = 0.32f;
        glPushMatrix();
        glTranslatef(0, base_y, 0.02f);
        glRotatef(-20, 1, 0, 0);  /* tilt forward */

        /* Main head block */
        draw_box(0, 0.16f, 0.02f, 0.09f, 0.16f, 0.07f);

        /* Snout (front extension) */
        draw_box(0, 0.28f, 0.10f, 0.06f, 0.06f, 0.06f);

        /* Ear nubs */
        draw_box(-0.05f, 0.33f, -0.01f, 0.02f, 0.04f, 0.02f);
        draw_box( 0.05f, 0.33f, -0.01f, 0.02f, 0.04f, 0.02f);

        glPopMatrix();
    }
    glEndList();

    /* BISHOP */
    rs->piece_lists[PIECE_BISHOP] = glGenLists(1);
    glNewList(rs->piece_lists[PIECE_BISHOP], GL_COMPILE);
    lathe(prof_bishop, BISHOP_N, LATHE_SEGMENTS);
    /* Small sphere-like tip at top */
    draw_box(0, 0.80f, 0, 0.025f, 0.025f, 0.025f);
    glEndList();

    /* QUEEN */
    rs->piece_lists[PIECE_QUEEN] = glGenLists(1);
    glNewList(rs->piece_lists[PIECE_QUEEN], GL_COMPILE);
    lathe(prof_queen, QUEEN_N, LATHE_SEGMENTS);
    glEndList();

    /* KING */
    rs->piece_lists[PIECE_KING] = glGenLists(1);
    glNewList(rs->piece_lists[PIECE_KING], GL_COMPILE);
    lathe(prof_king_body, KING_BODY_N, LATHE_SEGMENTS);
    /* Cross on top */
    {
        float cy = 0.82f;
        /* Vertical beam */
        draw_box(0, cy, 0, 0.02f, 0.08f, 0.02f);
        /* Horizontal beam */
        draw_box(0, cy + 0.03f, 0, 0.06f, 0.02f, 0.02f);
    }
    glEndList();
}

/* ── Board display list ────────────────────────────────────── */
static void create_board_list(RendererState *rs) {
    rs->board_list = glGenLists(1);
    glNewList(rs->board_list, GL_COMPILE);
    glNormal3f(0, 1, 0);

    for (int r = 0; r < 8; r++) {
        for (int c = 0; c < 8; c++) {
            bool dark = (r + c) % 2 == 1;
            if (dark) {
                float amb[] = {0.40f,0.26f,0.13f,1};
                float dif[] = {0.55f,0.35f,0.22f,1};
                float spc[] = {0.12f,0.10f,0.08f,1};
                glMaterialfv(GL_FRONT_AND_BACK, GL_AMBIENT, amb);
                glMaterialfv(GL_FRONT_AND_BACK, GL_DIFFUSE, dif);
                glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, spc);
            } else {
                float amb[] = {0.78f,0.72f,0.61f,1};
                float dif[] = {0.93f,0.87f,0.76f,1};
                float spc[] = {0.18f,0.16f,0.14f,1};
                glMaterialfv(GL_FRONT_AND_BACK, GL_AMBIENT, amb);
                glMaterialfv(GL_FRONT_AND_BACK, GL_DIFFUSE, dif);
                glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, spc);
            }
            glMaterialf(GL_FRONT_AND_BACK, GL_SHININESS, 15.0f);

            float x0 = c - 4.0f, x1 = c - 3.0f;
            float z0 = 4.0f - r, z1 = 3.0f - r;

            glBegin(GL_QUADS);
            glVertex3f(x0, 0, z0);
            glVertex3f(x1, 0, z0);
            glVertex3f(x1, 0, z1);
            glVertex3f(x0, 0, z1);
            glEnd();
        }
    }
    glEndList();
}

/* ── Board frame display list ──────────────────────────────── */
static void create_frame_list(RendererState *rs) {
    rs->board_frame_list = glGenLists(1);
    glNewList(rs->board_frame_list, GL_COMPILE);

    float amb[] = {0.22f,0.14f,0.08f,1};
    float dif[] = {0.32f,0.20f,0.12f,1};
    float spc[] = {0.08f,0.06f,0.04f,1};
    glMaterialfv(GL_FRONT_AND_BACK, GL_AMBIENT, amb);
    glMaterialfv(GL_FRONT_AND_BACK, GL_DIFFUSE, dif);
    glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, spc);
    glMaterialf(GL_FRONT_AND_BACK, GL_SHININESS, 10.0f);

    float inner = 4.0f;
    float outer = 4.4f;
    float top   = 0.02f;
    float bot   = -0.12f;

    /* 4 border sides (top face + outer face) */
    /* Bottom edge (near, +Z) */
    glNormal3f(0, 1, 0);
    glBegin(GL_QUADS);
    glVertex3f(-outer, top,  outer);
    glVertex3f( outer, top,  outer);
    glVertex3f( outer, top,  inner);
    glVertex3f(-outer, top,  inner);
    glEnd();
    /* Top edge (far, −Z) */
    glBegin(GL_QUADS);
    glVertex3f(-outer, top, -inner);
    glVertex3f( outer, top, -inner);
    glVertex3f( outer, top, -outer);
    glVertex3f(-outer, top, -outer);
    glEnd();
    /* Left edge (−X) */
    glBegin(GL_QUADS);
    glVertex3f(-outer, top,  inner);
    glVertex3f(-inner, top,  inner);
    glVertex3f(-inner, top, -inner);
    glVertex3f(-outer, top, -inner);
    glEnd();
    /* Right edge (+X) */
    glBegin(GL_QUADS);
    glVertex3f( inner, top,  inner);
    glVertex3f( outer, top,  inner);
    glVertex3f( outer, top, -inner);
    glVertex3f( inner, top, -inner);
    glEnd();

    /* Outer side walls */
    glNormal3f(0, 0, 1);
    glBegin(GL_QUADS);
    glVertex3f(-outer, bot, outer); glVertex3f(outer, bot, outer);
    glVertex3f(outer, top, outer);  glVertex3f(-outer, top, outer);
    glEnd();

    glNormal3f(0, 0, -1);
    glBegin(GL_QUADS);
    glVertex3f(outer, bot, -outer); glVertex3f(-outer, bot, -outer);
    glVertex3f(-outer, top, -outer); glVertex3f(outer, top, -outer);
    glEnd();

    glNormal3f(-1, 0, 0);
    glBegin(GL_QUADS);
    glVertex3f(-outer, bot, -outer); glVertex3f(-outer, bot, outer);
    glVertex3f(-outer, top, outer);  glVertex3f(-outer, top, -outer);
    glEnd();

    glNormal3f(1, 0, 0);
    glBegin(GL_QUADS);
    glVertex3f(outer, bot, outer);  glVertex3f(outer, bot, -outer);
    glVertex3f(outer, top, -outer); glVertex3f(outer, top, outer);
    glEnd();

    /* Bottom face of frame */
    glNormal3f(0, -1, 0);
    glBegin(GL_QUADS);
    glVertex3f(-outer, bot, -outer); glVertex3f(outer, bot, -outer);
    glVertex3f(outer, bot, outer);   glVertex3f(-outer, bot, outer);
    glEnd();

    glEndList();
}

/* ══════════════════════════════════════════════════════════════
 *  MATERIAL SETUP
 * ══════════════════════════════════════════════════════════════ */

static void set_piece_material(int color) {
    if (color == COLOR_WHITE) {
        float amb[] = {0.82f,0.78f,0.70f,1};
        float dif[] = {0.95f,0.92f,0.85f,1};
        float spc[] = {0.50f,0.48f,0.45f,1};
        glMaterialfv(GL_FRONT_AND_BACK, GL_AMBIENT, amb);
        glMaterialfv(GL_FRONT_AND_BACK, GL_DIFFUSE, dif);
        glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, spc);
        glMaterialf(GL_FRONT_AND_BACK, GL_SHININESS, 35.0f);
    } else {
        float amb[] = {0.08f,0.06f,0.05f,1};
        float dif[] = {0.18f,0.15f,0.12f,1};
        float spc[] = {0.35f,0.32f,0.30f,1};
        glMaterialfv(GL_FRONT_AND_BACK, GL_AMBIENT, amb);
        glMaterialfv(GL_FRONT_AND_BACK, GL_DIFFUSE, dif);
        glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, spc);
        glMaterialf(GL_FRONT_AND_BACK, GL_SHININESS, 45.0f);
    }
}

/* ══════════════════════════════════════════════════════════════
 *  RENDERING
 * ══════════════════════════════════════════════════════════════ */

static void render_pieces(RendererState *rs, const GameState *g) {
    for (int r = 0; r < 8; r++) {
        for (int c = 0; c < 8; c++) {
            int8_t p = g->board[r][c];
            if (p == PIECE_NONE) continue;

            /* Skip the piece at animation destination (it's being animated) */
            if (rs->anim.active &&
                r == rs->anim.to_row && c == rs->anim.to_col)
                continue;

            int type  = chess_piece_type(p);
            int color = chess_piece_color(p);
            set_piece_material(color);

            float x = c - 3.5f;
            float z = 3.5f - r;

            glPushMatrix();
            glTranslatef(x, 0.0f, z);
            glCallList(rs->piece_lists[type]);
            glPopMatrix();
        }
    }

    /* Draw animated piece */
    if (rs->anim.active) {
        int type  = chess_piece_type(rs->anim.piece);
        int color = chess_piece_color(rs->anim.piece);
        set_piece_material(color);

        float fx = rs->anim.from_col - 3.5f;
        float fz = 3.5f - rs->anim.from_row;
        float tx = rs->anim.to_col   - 3.5f;
        float tz = 3.5f - rs->anim.to_row;

        /* Smooth-step easing */
        float t = rs->anim.progress;
        t = t * t * (3.0f - 2.0f * t);

        float x = fx + (tx - fx) * t;
        float z = fz + (tz - fz) * t;
        float y = 4.0f * 0.25f * t * (1.0f - t);  /* parabolic arc */

        glPushMatrix();
        glTranslatef(x, y, z);
        glCallList(rs->piece_lists[type]);
        glPopMatrix();
    }
}

static void render_highlights(RendererState *rs, const GameState *g) {
    glDisable(GL_LIGHTING);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE);
    glNormal3f(0, 1, 0);

    /* Selected square (golden glow) */
    if (rs->has_selection) {
        float x0 = rs->selected_col - 4.0f;
        float x1 = rs->selected_col - 3.0f;
        float z0 = 4.0f - rs->selected_row;
        float z1 = 3.0f - rs->selected_row;

        glColor4f(1.0f, 0.85f, 0.2f, 0.45f);
        glBegin(GL_QUADS);
        glVertex3f(x0,0.005f,z0); glVertex3f(x1,0.005f,z0);
        glVertex3f(x1,0.005f,z1); glVertex3f(x0,0.005f,z1);
        glEnd();

        /* Valid-move indicators */
        for (int r = 0; r < 8; r++) {
            for (int c = 0; c < 8; c++) {
                if (!rs->valid_moves[r][c]) continue;
                float mx0=c-4.0f, mx1=c-3.0f;
                float mz0=4.0f-r, mz1=3.0f-r;
                float cx = (mx0+mx1)*0.5f;
                float cz = (mz0+mz1)*0.5f;

                if (g->board[r][c] != PIECE_NONE) {
                    /* Capture: full square tint */
                    glColor4f(0.9f, 0.25f, 0.2f, 0.35f);
                    glBegin(GL_QUADS);
                    glVertex3f(mx0,0.005f,mz0); glVertex3f(mx1,0.005f,mz0);
                    glVertex3f(mx1,0.005f,mz1); glVertex3f(mx0,0.005f,mz1);
                    glEnd();
                } else {
                    /* Move: small dot */
                    float d = 0.12f;
                    glColor4f(0.2f, 0.78f, 0.3f, 0.55f);
                    glBegin(GL_TRIANGLE_FAN);
                    glVertex3f(cx, 0.005f, cz);
                    for (int k = 0; k <= 12; k++) {
                        float a = k / 12.0f * 2.0f * (float)M_PI;
                        glVertex3f(cx + d*cosf(a), 0.005f, cz + d*sinf(a));
                    }
                    glEnd();
                }
            }
        }
    }

    /* Check highlight (red on king square) */
    if (g->in_check) {
        int kp = PIECE_KING * g->current_turn;
        for (int r = 0; r < 8; r++)
            for (int c = 0; c < 8; c++)
                if (g->board[r][c] == kp) {
                    float x0=c-4.0f, x1=c-3.0f;
                    float z0=4.0f-r, z1=3.0f-r;
                    glColor4f(0.95f, 0.1f, 0.1f, 0.50f);
                    glBegin(GL_QUADS);
                    glVertex3f(x0,0.008f,z0); glVertex3f(x1,0.008f,z0);
                    glVertex3f(x1,0.008f,z1); glVertex3f(x0,0.008f,z1);
                    glEnd();
                }
    }

    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);
    glEnable(GL_LIGHTING);
}

static void render_floor(void) {
    /* Dark surface under the board */
    float amb[] = {0.06f,0.07f,0.08f,1};
    float dif[] = {0.10f,0.11f,0.13f,1};
    float spc[] = {0.02f,0.02f,0.02f,1};
    glMaterialfv(GL_FRONT_AND_BACK, GL_AMBIENT, amb);
    glMaterialfv(GL_FRONT_AND_BACK, GL_DIFFUSE, dif);
    glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, spc);
    glMaterialf(GL_FRONT_AND_BACK, GL_SHININESS, 5.0f);

    float s = 20.0f;
    glNormal3f(0, 1, 0);
    glBegin(GL_QUADS);
    glVertex3f(-s, -0.13f,  s);
    glVertex3f( s, -0.13f,  s);
    glVertex3f( s, -0.13f, -s);
    glVertex3f(-s, -0.13f, -s);
    glEnd();
}

static void draw_rect_2d(float x, float y, float w, float h, float r, float g, float b, float a) {
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glColor4f(r, g, b, a);
    glBegin(GL_QUADS);
    glVertex2f(x, y);
    glVertex2f(x+w, y);
    glVertex2f(x+w, y+h);
    glVertex2f(x, y+h);
    glEnd();
    glDisable(GL_BLEND);
}

static void render_ui(RendererState *rs, const GameState *g) {
    /* Switch to 2D ortho */
    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glLoadIdentity();
    glOrtho(0, rs->window_width, 0, rs->window_height, -1, 1);
    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_LIGHTING);

    float w = (float)rs->window_width;
    float h = (float)rs->window_height;

    if (rs->in_lobby) {
        /* LOBBY UI */
        draw_rect_2d(0, 0, w, h, 0.1f, 0.12f, 0.14f, 0.90f);
        draw_text("3D CHESS - LOBBY", w*0.5f, h - 120.0f, 4.0f, 0.9f, 0.9f, 0.9f);
        
        /* Color Selection Buttons */
        draw_text("PLAYER COLOR", w*0.5f, h - 240.0f, 2.0f, 0.7f, 0.7f, 0.7f);
        if (rs->player_color == COLOR_WHITE) draw_rect_2d(w*0.5f - 160, h - 310, 140, 45, 0.3f, 0.6f, 0.3f, 1.0f);
        else draw_rect_2d(w*0.5f - 160, h - 310, 140, 45, 0.2f, 0.2f, 0.2f, 1.0f);
        draw_text("WHITE", w*0.5f - 90, h - 295, 2.0f, 1.0f, 1.0f, 1.0f);
        
        if (rs->player_color == COLOR_BLACK) draw_rect_2d(w*0.5f + 20, h - 310, 140, 45, 0.3f, 0.6f, 0.3f, 1.0f);
        else draw_rect_2d(w*0.5f + 20, h - 310, 140, 45, 0.2f, 0.2f, 0.2f, 1.0f);
        draw_text("BLACK", w*0.5f + 90, h - 295, 2.0f, 1.0f, 1.0f, 1.0f);

        /* AI Difficulty Buttons */
        draw_text("AI DIFFICULTY", w*0.5f, h - 400.0f, 2.0f, 0.7f, 0.7f, 0.7f);
        
        float bx = w*0.5f - 240;
        if (rs->ai_difficulty == AI_EASY) draw_rect_2d(bx, h - 470, 140, 45, 0.3f, 0.6f, 0.3f, 1.0f);
        else draw_rect_2d(bx, h - 470, 140, 45, 0.2f, 0.2f, 0.2f, 1.0f);
        draw_text("EASY", bx + 70, h - 455, 2.0f, 1.0f, 1.0f, 1.0f);

        bx = w*0.5f - 70;
        if (rs->ai_difficulty == AI_MEDIUM) draw_rect_2d(bx, h - 470, 140, 45, 0.3f, 0.6f, 0.3f, 1.0f);
        else draw_rect_2d(bx, h - 470, 140, 45, 0.2f, 0.2f, 0.2f, 1.0f);
        draw_text("MEDIUM", bx + 70, h - 455, 2.0f, 1.0f, 1.0f, 1.0f);

        bx = w*0.5f + 100;
        if (rs->ai_difficulty == AI_HARD) draw_rect_2d(bx, h - 470, 140, 45, 0.3f, 0.6f, 0.3f, 1.0f);
        else draw_rect_2d(bx, h - 470, 140, 45, 0.2f, 0.2f, 0.2f, 1.0f);
        draw_text("HARD", bx + 70, h - 455, 2.0f, 1.0f, 1.0f, 1.0f);

        /* Start Button */
        draw_rect_2d(w*0.5f - 120, h - 550, 240, 60, 0.8f, 0.3f, 0.2f, 1.0f);
        draw_text("START GAME", w*0.5f, h - 530, 2.5f, 1.0f, 1.0f, 1.0f);

        /* Exit Button */
        draw_rect_2d(w*0.5f - 120, h - 630, 240, 60, 0.4f, 0.2f, 0.2f, 1.0f);
        draw_text("EXIT DESKTOP", w*0.5f, h - 610, 2.5f, 1.0f, 1.0f, 1.0f);
        
    } else if (rs->is_paused) {
        /* PAUSE UI */
        draw_rect_2d(0, 0, w, h, 0.05f, 0.05f, 0.05f, 0.85f);
        draw_text("PAUSED", w*0.5f, h - 200.0f, 5.0f, 0.9f, 0.9f, 0.9f);

        /* Resume */
        draw_rect_2d(w*0.5f - 120, h - 350, 240, 50, 0.3f, 0.5f, 0.3f, 1.0f);
        draw_text("RESUME", w*0.5f, h - 335, 2.2f, 1.0f, 1.0f, 1.0f);

        /* Restart */
        draw_rect_2d(w*0.5f - 120, h - 430, 240, 50, 0.5f, 0.4f, 0.2f, 1.0f);
        draw_text("RESTART", w*0.5f, h - 415, 2.2f, 1.0f, 1.0f, 1.0f);

        /* Quit to Lobby */
        draw_rect_2d(w*0.5f - 140, h - 510, 280, 50, 0.6f, 0.2f, 0.2f, 1.0f);
        draw_text("QUIT TO LOBBY", w*0.5f, h - 495, 2.2f, 1.0f, 1.0f, 1.0f);

    } else if (rs->game_over || g->game_over) {
        /* END GAME UI */
        draw_rect_2d(0, 0, w, h, 0.1f, 0.1f, 0.12f, 0.85f);
        
        if (g->is_checkmate) {
            bool user_won = (g->winner == rs->player_color);
            if (user_won) {
                draw_text("YOU WIN!", w*0.5f, h - 250.0f, 5.0f, 0.2f, 1.0f, 0.2f);
            } else {
                draw_text("YOU LOSE", w*0.5f, h - 250.0f, 5.0f, 1.0f, 0.2f, 0.2f);
            }
        } else {
            draw_text("DRAW", w*0.5f, h - 250.0f, 5.0f, 0.9f, 0.9f, 0.2f);
        }
        
        char buf[64];
        int mins = (int)rs->game_time / 60;
        int secs = (int)rs->game_time % 60;
        snprintf(buf, sizeof(buf), "TIME PLAYED: %02d:%02d", mins, secs);
        draw_text(buf, w*0.5f, h - 350.0f, 2.5f, 0.8f, 0.8f, 0.8f);
        
        snprintf(buf, sizeof(buf), "FINAL SCORE: %s%d", (rs->material_score > 0 ? "+" : ""), rs->material_score);
        draw_text(buf, w*0.5f, h - 410.0f, 2.5f, 0.8f, 0.8f, 0.8f);

        /* Restart Button */
        draw_rect_2d(w*0.5f - 140, h - 550, 280, 60, 0.3f, 0.5f, 0.8f, 1.0f);
        draw_text("BACK TO LOBBY", w*0.5f, h - 530, 2.2f, 1.0f, 1.0f, 1.0f);

    } else {
        /* IN GAME UI */
        char buf[64];
        int mins = (int)rs->game_time / 60;
        int secs = (int)rs->game_time % 60;
        
        /* Turn indicator */
        const char *turn = (g->current_turn == COLOR_WHITE) ? "WHITE'S TURN" : "BLACK'S TURN";
        draw_text(turn, w*0.5f, 35.0f, 2.2f, 0.85f, 0.85f, 0.85f);
        
        /* Timer */
        snprintf(buf, sizeof(buf), "TIME: %02d:%02d", mins, secs);
        draw_text(buf, 110.0f, h - 30.0f, 2.0f, 0.7f, 0.7f, 0.8f);
        
        /* Score */
        snprintf(buf, sizeof(buf), "SCORE: %s%d", (rs->material_score > 0 ? "+" : ""), rs->material_score);
        draw_text(buf, 110.0f, h - 60.0f, 2.0f, 0.7f, 0.7f, 0.8f);

        if (g->in_check) {
            draw_text("CHECK!", w*0.5f, h - 45.0f, 3.0f, 1.0f, 0.3f, 0.25f);
        } else {
            draw_text("PRESS ESC TO PAUSE", w*0.5f, h - 30.0f, 1.6f, 0.5f, 0.5f, 0.55f);
        }
        
        /* Controls */
        draw_text("LEFT CLICK = MOVE  |  RMB DRAG = ROT CAMERA  |  SCROLL = ZOOM", w*0.5f, 10.0f, 1.4f, 0.4f, 0.4f, 0.4f);
    }

    glEnable(GL_DEPTH_TEST);
    glEnable(GL_LIGHTING);
    glMatrixMode(GL_PROJECTION);
    glPopMatrix();
    glMatrixMode(GL_MODELVIEW);
    glPopMatrix();
}

/* ══════════════════════════════════════════════════════════════
 *  PUBLIC API
 * ══════════════════════════════════════════════════════════════ */

void renderer_init(RendererState *rs, GLFWwindow *window) {
    memset(rs, 0, sizeof(*rs));
    rs->window = window;
    rs->camera_distance = 14.0f;
    rs->camera_yaw      = 0.0f;
    rs->ai_difficulty   = AI_MEDIUM;
    rs->player_color    = COLOR_WHITE;
    rs->game_time       = 0.0;
    rs->material_score  = 0;
    rs->in_lobby        = true;
    rs->game_over       = false;
    rs->show_title      = false;

    glfwGetFramebufferSize(window, &rs->window_width, &rs->window_height);

    /* OpenGL state */
    glClearColor(0.11f, 0.12f, 0.14f, 1.0f);
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_NORMALIZE);
    glShadeModel(GL_SMOOTH);

    /* Lighting */
    glEnable(GL_LIGHTING);
    glEnable(GL_LIGHT0);

    float la[] = {0.28f, 0.27f, 0.26f, 1.0f};
    float ld[] = {0.82f, 0.78f, 0.72f, 1.0f};
    float ls[] = {1.0f,  0.95f, 0.90f, 1.0f};
    glLightfv(GL_LIGHT0, GL_AMBIENT, la);
    glLightfv(GL_LIGHT0, GL_DIFFUSE, ld);
    glLightfv(GL_LIGHT0, GL_SPECULAR, ls);

    /* Subtle fill light */
    glEnable(GL_LIGHT1);
    float l1a[] = {0.05f,0.05f,0.06f,1};
    float l1d[] = {0.15f,0.18f,0.22f,1};
    float l1s[] = {0,0,0,1};
    glLightfv(GL_LIGHT1, GL_AMBIENT, l1a);
    glLightfv(GL_LIGHT1, GL_DIFFUSE, l1d);
    glLightfv(GL_LIGHT1, GL_SPECULAR, l1s);

    /* Create display lists */
    create_piece_lists(rs);
    create_board_list(rs);
    create_frame_list(rs);
}

void renderer_cleanup(RendererState *rs) {
    for (int i = 1; i <= 6; i++)
        if (rs->piece_lists[i]) glDeleteLists(rs->piece_lists[i], 1);
    if (rs->board_list) glDeleteLists(rs->board_list, 1);
    if (rs->board_frame_list) glDeleteLists(rs->board_frame_list, 1);
}

void renderer_set_window_size(RendererState *rs, int w, int h) {
    rs->window_width  = w;
    rs->window_height = h;
    glViewport(0, 0, w, h);
}

void renderer_render(RendererState *rs, const GameState *game) {
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    /* Projection */
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    float aspect = (float)rs->window_width / (float)(rs->window_height ? rs->window_height : 1);
    gluPerspective(42.0, aspect, 0.5, 100.0);

    /* Camera Orbit calculation */
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    float cam_y = rs->camera_distance * sinf(rs->camera_pitch);
    float p_cos = cosf(rs->camera_pitch);
    float cam_x = rs->camera_distance * p_cos * sinf(rs->camera_yaw);
    float cam_z = rs->camera_distance * p_cos * cosf(rs->camera_yaw);
    gluLookAt(cam_x, cam_y, cam_z,   0, 0, 0,   0, 1, 0);

    /* Save matrices for picking */
    glGetDoublev(GL_MODELVIEW_MATRIX,  rs->modelview);
    glGetDoublev(GL_PROJECTION_MATRIX, rs->projection);
    glGetIntegerv(GL_VIEWPORT,         rs->viewport);

    /* Light positions (in eye space) */
    float lp0[] = {5.0f, 12.0f, 8.0f, 0.0f};   /* directional key */
    float lp1[] = {-6.0f, 4.0f, -3.0f, 0.0f};  /* fill */
    glLightfv(GL_LIGHT0, GL_POSITION, lp0);
    glLightfv(GL_LIGHT1, GL_POSITION, lp1);

    /* Draw scene */
    render_floor();
    glCallList(rs->board_frame_list);
    glCallList(rs->board_list);
    render_highlights(rs, game);
    render_pieces(rs, game);
    render_ui(rs, game);
}

void renderer_update(RendererState *rs, float dt) {
    /* Title fade */
    if (rs->show_title && rs->title_timer > 0) {
        rs->title_timer -= dt;
        if (rs->title_timer <= 0) rs->show_title = false;
    }

    /* Piece animation */
    if (rs->anim.active) {
        rs->anim.progress += dt / rs->anim.duration;
        if (rs->anim.progress >= 1.0f) {
            rs->anim.progress = 1.0f;
            rs->anim.active = false;
        }
    }
}

void renderer_animate_move(RendererState *rs,
                           int fr, int fc, int tr, int tc,
                           int8_t piece, int8_t captured)
{
    rs->anim.active   = true;
    rs->anim.from_row = fr; rs->anim.from_col = fc;
    rs->anim.to_row   = tr; rs->anim.to_col   = tc;
    rs->anim.piece    = piece;
    rs->anim.captured = captured;
    rs->anim.progress = 0.0f;
    rs->anim.duration = 0.35f;
}

void renderer_set_selection(RendererState *rs, int row, int col,
                            const bool valid[8][8])
{
    rs->has_selection = true;
    rs->selected_row  = row;
    rs->selected_col  = col;
    memcpy(rs->valid_moves, valid, sizeof(rs->valid_moves));
}

void renderer_clear_selection(RendererState *rs) {
    rs->has_selection = false;
    memset(rs->valid_moves, 0, sizeof(rs->valid_moves));
}

bool renderer_screen_to_board(const RendererState *rs,
                              double sx, double sy,
                              int *out_row, int *out_col)
{
    /* Flip Y (GLFW is top-down, OpenGL is bottom-up) */
    double gy = rs->viewport[3] - sy;

    GLdouble x0,y0,z0, x1,y1,z1;
    gluUnProject(sx, gy, 0.0, rs->modelview, rs->projection, rs->viewport,
                 &x0, &y0, &z0);
    gluUnProject(sx, gy, 1.0, rs->modelview, rs->projection, rs->viewport,
                 &x1, &y1, &z1);

    double dx = x1-x0, dy = y1-y0, dz = z1-z0;
    if (fabs(dy) < 1e-9) return false;

    double t = -y0 / dy;
    if (t < 0) return false;

    double ix = x0 + t*dx;
    double iz = z0 + t*dz;

    int c = (int)floor(ix + 4.0);
    int r = (int)floor(4.0 - iz);

    if (r >= 0 && r < 8 && c >= 0 && c < 8) {
        *out_row = r;
        *out_col = c;
        return true;
    }
    return false;
}
