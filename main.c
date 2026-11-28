/*
 * WAR OF THE KNIGHTS (Cenizas del Trono) - port nativo para PSP, estilo "voxel / Minecraft"
 * Texturas generadas por codigo (sin archivos externos), niebla, cielo, castillo, montanas, nubes.
 */
#include <pspkernel.h>
#include <pspdisplay.h>
#include <pspctrl.h>
#include <pspgu.h>
#include <pspgum.h>
#include <psppower.h>
#include <psputils.h>
#include <math.h>
#include <string.h>

PSP_MODULE_INFO("WarOfTheKnights", 0, 1, 0);
PSP_MAIN_THREAD_ATTR(THREAD_ATTR_USER);

#define SCR_W 480
#define SCR_H 272
#define BUF_W 512
#define PI 3.14159265f
#define WHITE 0xffffffffu
#define FOGCOL 0xffeed8bcu
/* Si al mover el stick izquierda/derecha va al reves, cambia 1.0f por -1.0f */
#define STRAFE_SIGN 1.0f

/* ---------- salida limpia con HOME ---------- */
static int exit_cb(int a, int b, void *c) { sceKernelExitGame(); return 0; }
static int cb_thread(SceSize args, void *argp) {
    int id = sceKernelCreateCallback("exit", exit_cb, NULL);
    sceKernelRegisterExitCallback(id);
    sceKernelSleepThreadCB();
    return 0;
}
static void setup_callbacks(void) {
    int t = sceKernelCreateThread("cb", cb_thread, 0x11, 0xFA0, 0, 0);
    if (t >= 0) sceKernelStartThread(t, 0, 0);
}

/* ---------- utilidades ---------- */
static unsigned int seed = 12345;
static float rnd(void) { seed = seed * 1664525u + 1013904223u; return ((seed >> 8) & 0xffff) / 65535.0f; }
static unsigned int rgb(int r, int g, int b) { return 0xff000000u | (b << 16) | (g << 8) | r; }
static unsigned int shade(unsigned int c, float f) {
    return rgb((int)((c & 255) * f), (int)(((c >> 8) & 255) * f), (int)(((c >> 16) & 255) * f));
}
static float d2(float ax, float az, float bx, float bz) { float x = ax - bx, z = az - bz; return x * x + z * z; }
static int clampi(int v) { return v < 0 ? 0 : (v > 255 ? 255 : v); }
static unsigned int mixc(int r, int g, int b, int n) { return rgb(clampi(r + n), clampi(g + n), clampi(b + n)); }
static int hs(int x, int y, int t) {
    unsigned int h = (unsigned int)(x * 374761393 + y * 668265263 + t * 2246822519u);
    h = (h ^ (h >> 13)) * 1274126177u;
    return (int)((h ^ (h >> 16)) & 255);
}

/* ---------- texturas procedurales ---------- */
static unsigned int __attribute__((aligned(16))) atlas[128 * 128];
static unsigned int __attribute__((aligned(16))) grass[32 * 32];

static void gen_tex(void) {
    for (int t = 0; t < 16; t++)
        for (int y = 0; y < 16; y++)
            for (int x = 0; x < 16; x++) {
                int n = (hs(x, y, t) - 128) / 9;
                unsigned int c;
                switch (t) {
                case 0: /* acero */
                    c = mixc(164, 172, 184, n);
                    if (x == 0 || y == 0 || x == 15 || y == 15) c = mixc(118, 126, 140, n / 2);
                    if ((x == 3 || x == 12) && (y == 3 || y == 12)) c = mixc(215, 220, 230, 0);
                    break;
                case 1: /* tela (se tine con el color del vertice) */
                    c = mixc(236, 236, 236, n / 2);
                    if (((x + y) & 3) == 0) c = mixc(206, 206, 206, n / 2);
                    break;
                case 2: /* ladrillo de piedra */
                    c = mixc(152, 148, 140, n);
                    if ((y & 7) == 0 || (((x + ((y >> 3) & 1) * 8) & 15) == 0)) c = mixc(96, 93, 88, n / 2);
                    break;
                case 3: /* madera */
                    c = mixc(98, 68, 40, n);
                    if ((x & 3) == 1) c = mixc(72, 50, 30, n);
                    break;
                case 4: /* hojas */
                    c = mixc(50, 122, 48, n * 2);
                    if (hs(x, y, 99) > 200) c = mixc(30, 86, 34, n);
                    break;
                case 5: /* oro */
                    c = mixc(217, 164, 65, n);
                    if (x == 0 || y == 0) c = mixc(245, 205, 110, 0);
                    if (x == 15 || y == 15) c = mixc(160, 115, 40, 0);
                    break;
                case 6: /* casco con visera */
                    c = mixc(164, 172, 184, n);
                    if (x == 0 || y == 0 || x == 15 || y == 15) c = mixc(118, 126, 140, 0);
                    if (y >= 6 && y <= 8 && x >= 2 && x <= 13) c = mixc(18, 18, 24, 0);
                    break;
                case 7: c = mixc(76, 50, 34, n); break; /* cuero */
                case 8: /* hoja de espada */
                    c = mixc(214, 220, 230, n / 2);
                    if (x == 7 || x == 8) c = mixc(244, 247, 252, 0);
                    break;
                case 9: /* fuego */
                    c = mixc(255, 150, 30, n);
                    if (hs(x, y, 7) > 150) c = mixc(255, 225, 90, 0);
                    break;
                case 10: /* agua */
                    c = mixc(63, 134, 200, n / 2);
                    if (hs(x, y, 5) > 235) c = mixc(130, 185, 230, 0);
                    break;
                case 11: c = mixc(111, 134, 168, n * 2); break; /* roca montana */
                case 12: /* lona de tienda */
                    c = mixc(216, 204, 174, n / 2);
                    if ((x & 3) == 0) c = mixc(190, 178, 150, 0);
                    break;
                case 13: /* cota de malla */
                    c = mixc(79, 84, 99, n / 2);
                    if (((x + y) & 1) == 0) c = mixc(110, 116, 132, 0);
                    break;
                case 14: /* puerta oscura */
                    c = mixc(34, 26, 40, n / 2);
                    if ((x & 3) == 0) c = mixc(22, 16, 28, 0);
                    break;
                default: c = mixc(250, 250, 250, n / 6); break; /* nube / nieve */
                }
                atlas[(((t >> 3) * 16 + y) * 128) + ((t & 7) * 16 + x)] = c;
            }
    for (int y = 0; y < 32; y++)
        for (int x = 0; x < 32; x++) {
            int n = (hs(x, y, 50) - 128) / 7, h = hs(x, y, 51);
            unsigned int c = mixc(84, 140, 52, n);
            if (h > 242) c = mixc(134, 102, 62, 0);
            else if (h < 22) c = mixc(66, 112, 40, 0);
            grass[y * 32 + x] = c;
        }
}

/* ---------- geometria ---------- */
typedef struct { float u, v; unsigned int c; float x, y, z; } V;
typedef struct { unsigned int c; short x, y, z; } HV;
#define MAXV 48000
#define MAXH 16000
static V  __attribute__((aligned(16))) pool[MAXV];
static V  __attribute__((aligned(16))) groundv[6];
static HV __attribute__((aligned(16))) hud[MAXH];
static HV __attribute__((aligned(16))) skyv[12];
static int nv = 0, nstatic = 0, nh = 0;
static unsigned int __attribute__((aligned(16))) dlist[262144];

static void vtx(float u, float v, unsigned int c, float x, float y, float z) {
    V *o = &pool[nv++];
    o->u = u; o->v = v; o->c = c; o->x = x; o->y = y; o->z = z;
}

/* caja con textura. cell>0 subdivide las caras en celdas de ese tamano (textura repetida estilo bloques).
   ftile>=0 usa otra textura en la cara frontal (+z local). */
static void boxx(float px, float pz, float ry, float lx, float ly, float lz,
                 float sx, float sy, float sz, int tile, unsigned int tint, float cell, int ftile) {
    static const int F[6][4] = {{0,4,6,2},{1,5,7,3},{0,1,5,4},{2,3,7,6},{0,1,3,2},{4,5,7,6}};
    static const float SH[6] = {.72f, .86f, .50f, 1.0f, .66f, .80f};
    float s = sinf(ry), c = cosf(ry), X[8], Y[8], Z[8];
    for (int i = 0; i < 8; i++) {
        float dx = ((i & 1) ? .5f : -.5f) * sx + lx;
        float dy = ((i & 2) ? .5f : -.5f) * sy;
        float dz = ((i & 4) ? .5f : -.5f) * sz + lz;
        X[i] = px + dx * c + dz * s;
        Z[i] = pz - dx * s + dz * c;
        Y[i] = ly + dy;
    }
    for (int f = 0; f < 6; f++) {
        int t = (f == 5 && ftile >= 0) ? ftile : tile;
        float u0 = (t & 7) / 8.f + .002f, u1 = ((t & 7) + 1) / 8.f - .002f;
        float v0 = (t >> 3) / 8.f + .002f, v1 = ((t >> 3) + 1) / 8.f - .002f;
        unsigned int col = shade(tint, SH[f]);
        int a = F[f][0], b = F[f][1], d = F[f][3];
        float ax = X[b] - X[a], ay = Y[b] - Y[a], az = Z[b] - Z[a];
        float bx = X[d] - X[a], by = Y[d] - Y[a], bz = Z[d] - Z[a];
        int na = 1, nb = 1;
        if (cell > 0) {
            na = (int)ceilf(sqrtf(ax * ax + ay * ay + az * az) / cell);
            nb = (int)ceilf(sqrtf(bx * bx + by * by + bz * bz) / cell);
            if (na < 1) na = 1;
            if (nb < 1) nb = 1;
        }
        if (nv + na * nb * 6 > MAXV) return;
        for (int i = 0; i < na; i++)
            for (int j = 0; j < nb; j++) {
                float fa0 = (float)i / na, fa1 = (float)(i + 1) / na, fb0 = (float)j / nb, fb1 = (float)(j + 1) / nb;
                float x00 = X[a] + ax * fa0 + bx * fb0, y00 = Y[a] + ay * fa0 + by * fb0, z00 = Z[a] + az * fa0 + bz * fb0;
                float x10 = X[a] + ax * fa1 + bx * fb0, y10 = Y[a] + ay * fa1 + by * fb0, z10 = Z[a] + az * fa1 + bz * fb0;
                float x11 = X[a] + ax * fa1 + bx * fb1, y11 = Y[a] + ay * fa1 + by * fb1, z11 = Z[a] + az * fa1 + bz * fb1;
                float x01 = X[a] + ax * fa0 + bx * fb1, y01 = Y[a] + ay * fa0 + by * fb1, z01 = Z[a] + az * fa0 + bz * fb1;
                vtx(u0, v1, col, x00, y00, z00); vtx(u1, v1, col, x10, y10, z10); vtx(u1, v0, col, x11, y11, z11);
                vtx(u0, v1, col, x00, y00, z00); vtx(u1, v0, col, x11, y11, z11); vtx(u0, v0, col, x01, y01, z01);
            }
    }
}
static void box(float px, float pz, float ry, float lx, float ly, float lz,
                float sx, float sy, float sz, int tile, unsigned int tint) {
    boxx(px, pz, ry, lx, ly, lz, sx, sy, sz, tile, tint, 0, -1);
}

/* ---------- 2D: rectangulos y texto ---------- */
static void rect(int x, int y, int w, int h, unsigned int c) {
    if (nh + 6 > MAXH || w <= 0 || h <= 0) return;
    HV *v = &hud[nh]; nh += 6;
    v[0].c = v[1].c = v[2].c = v[3].c = v[4].c = v[5].c = c;
    v[0].x = x;     v[0].y = y;     v[0].z = 0;
    v[1].x = x + w; v[1].y = y;     v[1].z = 0;
    v[2].x = x + w; v[2].y = y + h; v[2].z = 0;
    v[3] = v[0]; v[4] = v[2];
    v[5].x = x;     v[5].y = y + h; v[5].z = 0;
}
static const unsigned char FONT[41][7] = {
    {14,17,17,31,17,17,17},{30,17,17,30,17,17,30},{14,17,16,16,16,17,14},{30,17,17,17,17,17,30},
    {31,16,16,30,16,16,31},{31,16,16,30,16,16,16},{14,17,16,23,17,17,15},{17,17,17,31,17,17,17},
    {14,4,4,4,4,4,14},{7,2,2,2,2,18,12},{17,18,20,24,20,18,17},{16,16,16,16,16,16,31},
    {17,27,21,21,17,17,17},{17,25,21,19,17,17,17},{14,17,17,17,17,17,14},{30,17,17,30,16,16,16},
    {14,17,17,17,21,18,13},{30,17,17,30,20,18,17},{15,16,16,14,1,1,30},{31,4,4,4,4,4,4},
    {17,17,17,17,17,17,14},{17,17,17,17,17,10,4},{17,17,17,21,21,21,10},{17,17,10,4,10,17,17},
    {17,17,10,4,4,4,4},{31,1,2,4,8,16,31},
    {14,17,19,21,25,17,14},{4,12,4,4,4,4,14},{14,17,1,2,4,8,31},{30,1,1,14,1,1,30},
    {2,6,10,18,31,2,2},{31,16,30,1,1,17,14},{6,8,16,30,17,17,14},{31,1,2,4,8,8,8},
    {14,17,17,14,17,17,14},{14,17,17,15,1,2,12},
    {4,4,4,4,4,0,4},{0,4,4,0,4,4,0},{0,0,0,31,0,0,0},{0,0,0,0,0,12,12},{0,0,0,0,0,0,0}};
static const unsigned char *glyph(char c) {
    if (c >= 'a' && c <= 'z') c -= 32;
    if (c >= 'A' && c <= 'Z') return FONT[c - 'A'];
    if (c >= '0' && c <= '9') return FONT[26 + c - '0'];
    if (c == '!') return FONT[36];
    if (c == ':') return FONT[37];
    if (c == '-') return FONT[38];
    if (c == '.') return FONT[39];
    return FONT[40];
}
static void draw_text(const char *s, int x, int y, int sc, unsigned int col, int shadow) {
    for (; *s; s++, x += 6 * sc) {
        const unsigned char *g = glyph(*s);
        for (int pass = shadow ? 0 : 1; pass < 2; pass++) {
            int o = pass == 0 ? sc : 0;
            unsigned int cc = pass == 0 ? 0xff101010u : col;
            for (int r = 0; r < 7; r++) {
                int c0 = 0;
                while (c0 < 5) {
                    if (g[r] & (16 >> c0)) {
                        int c1 = c0;
                        while (c1 < 5 && (g[r] & (16 >> c1))) c1++;
                        rect(x + c0 * sc + o, y + r * sc + o, (c1 - c0) * sc, sc, cc);
                        c0 = c1;
                    } else c0++;
                }
            }
        }
    }
}
static void draw_textc(const char *s, int y, int sc, unsigned int col) {
    int w = (int)strlen(s) * 6 * sc - sc;
    draw_text(s, (SCR_W - w) / 2, y, sc, col, 1);
}
static void num(char *b, int v) {
    int n = 0;
    if (v < 0) v = 0;
    if (v > 999) v = 999;
    if (v >= 100) b[n++] = '0' + v / 100;
    if (v >= 10) b[n++] = '0' + (v / 10) % 10;
    b[n++] = '0' + v % 10;
    b[n] = 0;
}

/* ---------- estado del juego ---------- */
#define NU 16
typedef struct { float x, z, ry, hp, cd, rs, sw, ph, fl; int team, alive; } Unit;
typedef struct { float x, z, dx, dz, life; int team, on; } Proj;
static Unit u[NU];
static Proj pj[8];
static float tk[2], cap[3], cy, fcd, blk, gt, popf;
static int own[3], gstate; /* 0 jugando, 1 victoria, 2 derrota, 3 titulo */
static char popt[40];
static const float FX[3] = {-35, 0, 35}, FZ[3] = {20, 0, -20};

static void popmsg(const char *s) { strncpy(popt, s, 39); popt[39] = 0; popf = 2.2f; }

static void spawn(int i) {
    float bz = u[i].team ? -55.f : 55.f;
    u[i].alive = 1; u[i].hp = 100; u[i].cd = 1; u[i].sw = 0; u[i].fl = 0; u[i].ph = 0;
    u[i].x = (rnd() - .5f) * 40; u[i].z = bz + (rnd() - .5f) * 10;
    u[i].ry = u[i].team ? 0 : PI;
    if (i == 0) { u[i].x = 0; u[i].z = bz; }
}
static void new_game(int st) {
    tk[0] = tk[1] = 100; gstate = st; cy = PI; fcd = 0; blk = 0; popf = 0;
    for (int f = 0; f < 3; f++) { cap[f] = 0; own[f] = -1; }
    for (int i = 0; i < NU; i++) { u[i].team = i < 8 ? 0 : 1; spawn(i); }
    for (int i = 0; i < 8; i++) pj[i].on = 0;
}
static void knock_out(int v) { u[v].alive = 0; u[v].rs = v == 0 ? 4.f : 6.f; tk[u[v].team] -= 1.f; }
static void hurt(int v, float dmg) {
    if (!u[v].alive) return;
    if (v == 0 && blk > 0) dmg *= .3f;
    u[v].hp -= dmg; u[v].fl = .15f;
    if (u[v].hp <= 0) knock_out(v);
}
static int nearest(int i, float maxd) {
    int b = -1; float bd = maxd * maxd;
    for (int j = 0; j < NU; j++) {
        if (!u[j].alive || u[j].team == u[i].team) continue;
        float d = d2(u[i].x, u[i].z, u[j].x, u[j].z);
        if (d < bd) { bd = d; b = j; }
    }
    return b;
}

static void upd(float dt, SceCtrlData *pad, unsigned int pressed) {
    gt += dt;
    if (popf > 0) popf -= dt;
    if (gstate == 3) { cy += dt * .25f; if (pressed & PSP_CTRL_START) new_game(0); return; }
    if (gstate) { if (pressed & PSP_CTRL_START) new_game(0); return; }
    Unit *p = &u[0];

    if (pad->Buttons & (PSP_CTRL_LTRIGGER | PSP_CTRL_LEFT))  cy -= 2.2f * dt;
    if (pad->Buttons & (PSP_CTRL_RTRIGGER | PSP_CTRL_RIGHT)) cy += 2.2f * dt;

    blk = 0;
    if (p->alive) {
        float sx = (pad->Lx - 128) / 128.f, sy = (128 - pad->Ly) / 128.f;
        if (fabsf(sx) < .2f) sx = 0;
        if (fabsf(sy) < .2f) sy = 0;
        float fx = sinf(cy), fz = cosf(cy), rx = -fz, rz = fx;
        float mx = fx * sy + rx * sx * STRAFE_SIGN, mz = fz * sy + rz * sx * STRAFE_SIGN;
        float len = sqrtf(mx * mx + mz * mz);
        if (pad->Buttons & PSP_CTRL_SQUARE) blk = 1;
        if (len > .01f) {
            if (len > 1) { mx /= len; mz /= len; len = 1; }
            float sp = blk > 0 ? 3.f : 6.f;
            p->x += mx * sp * dt; p->z += mz * sp * dt;
            p->ry = atan2f(mx, mz);
            p->ph += len * 9.f * dt;
        }
        if ((pressed & PSP_CTRL_CROSS) && !blk && p->cd <= 0) {
            p->cd = .45f; p->sw = .25f;
            int e = nearest(0, 3.4f);
            if (e >= 0) {
                p->ry = atan2f(u[e].x - p->x, u[e].z - p->z);
                hurt(e, 34);
                if (!u[e].alive) popmsg("ENEMIGO ABATIDO!");
            }
        }
        if ((pressed & PSP_CTRL_CIRCLE) && fcd <= 0) {
            int e = nearest(0, 28.f);
            float a = e >= 0 ? atan2f(u[e].x - p->x, u[e].z - p->z) : p->ry;
            for (int k = 0; k < 8; k++) if (!pj[k].on) {
                pj[k].on = 1; pj[k].team = 0; pj[k].life = 1.4f;
                pj[k].x = p->x; pj[k].z = p->z; pj[k].dx = sinf(a) * 28; pj[k].dz = cosf(a) * 28;
                fcd = 3.f; p->sw = .25f; break;
            }
        }
    } else {
        p->rs -= dt;
        if (p->rs <= 0) spawn(0);
    }
    if (fcd > 0) fcd -= dt;

    for (int k = 0; k < 8; k++) if (pj[k].on) {
        pj[k].x += pj[k].dx * dt; pj[k].z += pj[k].dz * dt; pj[k].life -= dt;
        if (pj[k].life <= 0) pj[k].on = 0;
        for (int j = 0; j < NU && pj[k].on; j++)
            if (u[j].alive && u[j].team != pj[k].team && d2(pj[k].x, pj[k].z, u[j].x, u[j].z) < 1.7f) {
                hurt(j, 45); pj[k].on = 0;
                if (!u[j].alive) popmsg("ENEMIGO ABATIDO!");
            }
    }

    for (int i = 1; i < NU; i++) {
        Unit *b = &u[i];
        if (b->cd > 0) b->cd -= dt;
        if (b->sw > 0) b->sw -= dt;
        if (b->fl > 0) b->fl -= dt;
        if (!b->alive) { b->rs -= dt; if (b->rs <= 0) spawn(i); continue; }
        int e = nearest(i, 22.f);
        float gx, gz; int attack = 0;
        if (e >= 0) {
            gx = u[e].x; gz = u[e].z;
            if (d2(b->x, b->z, gx, gz) < 2.2f * 2.2f) attack = 1;
        } else {
            int cand[3], n = 0;
            for (int f = 0; f < 3; f++) if (own[f] != b->team) cand[n++] = f;
            if (n) { int f = cand[i % n]; gx = FX[f]; gz = FZ[f]; }
            else { int t = nearest(i, 400.f); gx = t >= 0 ? u[t].x : 0; gz = t >= 0 ? u[t].z : 0; }
        }
        float dx = gx - b->x, dz = gz - b->z, len = sqrtf(dx * dx + dz * dz);
        if (len > .01f) b->ry = atan2f(dx, dz);
        if (attack) {
            if (b->cd <= 0) { b->cd = 1.1f + rnd() * .5f; b->sw = .25f; hurt(e, 12); }
        } else if (len > 1.5f) {
            b->x += dx / len * 4.2f * dt; b->z += dz / len * 4.2f * dt;
            b->ph += 9.f * dt;
        }
    }
    p->cd -= dt;
    if (p->sw > 0) p->sw -= dt;
    if (p->fl > 0) p->fl -= dt;

    for (int i = 0; i < NU; i++) {
        if (!u[i].alive) continue;
        for (int j = i + 1; j < NU; j++) {
            if (!u[j].alive) continue;
            float dx = u[j].x - u[i].x, dz = u[j].z - u[i].z, d = d2(u[i].x, u[i].z, u[j].x, u[j].z);
            if (d < 1.f && d > .0001f) {
                float l = sqrtf(d), k = (1.f - l) * .5f / l;
                u[i].x -= dx * k; u[i].z -= dz * k; u[j].x += dx * k; u[j].z += dz * k;
            }
        }
        if (u[i].x > 150) { u[i].x = 150; }
        if (u[i].x < -150) { u[i].x = -150; }
        if (u[i].z > 150) { u[i].z = 150; }
        if (u[i].z < -150) { u[i].z = -150; }
    }

    int held[2] = {0, 0};
    for (int f = 0; f < 3; f++) {
        int a = 0, c = 0, before = own[f];
        for (int i = 0; i < NU; i++)
            if (u[i].alive && d2(u[i].x, u[i].z, FX[f], FZ[f]) < 36.f) { if (u[i].team) c++; else a++; }
        int diff = a - c; if (diff > 3) diff = 3; if (diff < -3) diff = -3;
        cap[f] += diff * .2f * dt;
        if (cap[f] > 1) { cap[f] = 1; }
        if (cap[f] < -1) { cap[f] = -1; }
        if (cap[f] >= 1) own[f] = 0;
        else if (cap[f] <= -1) own[f] = 1;
        else if (own[f] == 0 && cap[f] <= 0) own[f] = -1;
        else if (own[f] == 1 && cap[f] >= 0) own[f] = -1;
        if (own[f] != before) {
            if (own[f] == 0) { strcpy(popt, "BANDERA X CAPTURADA"); popt[8] = 'A' + f; popf = 2.2f; }
            else if (own[f] == 1) { strcpy(popt, "BANDERA X PERDIDA"); popt[8] = 'A' + f; popf = 2.2f; }
        }
        if (own[f] >= 0) held[own[f]]++;
    }
    tk[1] -= held[0] * .4f * dt;
    tk[0] -= held[1] * .4f * dt;
    if (tk[0] < 0) tk[0] = 0;
    if (tk[1] < 0) tk[1] = 0;
    if (tk[1] <= 0) gstate = 1;
    else if (tk[0] <= 0) gstate = 2;
}

/* ---------- escena estatica ---------- */
static void tent(float x, float z, unsigned int tint) {
    boxx(x, z, .8f, 0, 1.2f, 0, 5.f, 2.4f, 5.f, 12, tint, 0, -1);
    boxx(x, z, .8f, 0, 3.0f, 0, 3.2f, 1.2f, 3.2f, 12, tint, 0, -1);
}
static void decor_banner(float x, float z, unsigned int tint, float h) {
    box(x, z, 0, 0, h / 2, 0, .3f, h, .3f, 3, WHITE);
    box(x, z, 0, 1.3f, h - 1.f, 0, 2.4f, 1.5f, .12f, 1, tint);
    box(x, z, 0, 1.3f, h - .3f, 0, 2.5f, .25f, .16f, 5, WHITE);
}
static void build_static(void) {
    nv = 0;
    /* montanas de bloques al fondo */
    for (int i = 0; i < 14; i++) {
        float a = i / 14.f * 6.283f, r = 250 + rnd() * 20, x = sinf(a) * r, z = cosf(a) * r;
        float w = 60 + rnd() * 30, tt = 1.f;
        for (int l = 0; l < 5; l++) {
            int snow = (l == 4);
            boxx(x, z, a, 0, 9 + l * 18, 0, w * tt, 18, w * tt, snow ? 15 : 11,
                 snow ? rgb(240, 245, 255) : rgb(230 - l * 8, 230 - l * 8, 235), 0, -1);
            tt *= .72f;
        }
    }
    /* castillo rojo */
    {
        float z = -110.f;
        boxx(0, z, 0, 0, 11, 0, 60, 22, 10, 2, WHITE, 4, -1);
        for (int t = -1; t <= 1; t += 2) {
            boxx(t * 34.f, z, 0, 0, 19, 0, 14, 38, 14, 2, WHITE, 4, -1);
            for (int i = 0; i < 5; i++) {
                boxx(t * 34.f - 5 + i * 2.5f, z - 5.5f, 0, 0, 39.5f, 0, 2.4f, 3, 2.4f, 2, WHITE, 0, -1);
                boxx(t * 34.f - 5 + i * 2.5f, z + 5.5f, 0, 0, 39.5f, 0, 2.4f, 3, 2.4f, 2, WHITE, 0, -1);
            }
            box(t * 34.f, z, 0, 0, 29, -7.2f, 4.5f, 13, .3f, 1, rgb(176, 40, 40));
            box(t * 34.f, z, 0, 0, 35.8f, -7.2f, 4.7f, .6f, .35f, 5, WHITE);
        }
        for (int i = 0; i < 12; i++) boxx(-28 + i * 5.f, z, 0, 0, 23.5f, 0, 3, 3, 3, 2, WHITE, 0, -1);
        boxx(0, z, 0, 0, 7, 5.5f, 14, 14, 2, 14, WHITE, 3.5f, -1);
    }
    /* campamentos */
    tent(-20, 50, rgb(255, 255, 255)); tent(-8, 52, rgb(255, 255, 255)); tent(-26, 44, rgb(240, 230, 205));
    tent(20, -68, rgb(190, 80, 70)); tent(8, -70, rgb(190, 80, 70)); tent(26, -76, rgb(170, 70, 60));
    decor_banner(-14, 46, rgb(31, 100, 210), 10); decor_banner(14, -72, rgb(190, 40, 40), 10);
    decor_banner(-30, 38, rgb(31, 100, 210), 9); decor_banner(30, 40, rgb(31, 100, 210), 9);
    decor_banner(30, -66, rgb(190, 40, 40), 9);
    /* valla */
    for (int i = 0; i < 10; i++) box(-6 + i * 1.3f, -36, 0, 0, .9f, 0, .2f, 1.8f, .2f, 3, WHITE);
    box(-6 + 5.85f, -36, 0, 0, 1.3f, 0, 12.4f, .15f, .12f, 3, WHITE);
    /* lago */
    boxx(-62, 6, 0, 0, .07f, 0, 30, .14f, 30, 10, WHITE, 6, -1);
    /* arboles (pinos de bloques) */
    for (int i = 0; i < 48; i++) {
        float a = rnd() * 6.283f, r = 55 + rnd() * 115, x = sinf(a) * r, z = cosf(a) * r;
        if (fabsf(x) < 25 && z < -60) continue;
        if (d2(x, z, -62, 6) < 24 * 24) continue;
        float k = .85f + rnd() * .5f;
        box(x, z, 0, 0, 1.5f * k, 0, .8f, 3 * k, .8f, 3, WHITE);
        box(x, z, 0, 0, 3.8f * k, 0, 4.2f * k, 2, 4.2f * k, 4, WHITE);
        box(x, z, 0, 0, 5.6f * k, 0, 3.0f * k, 2, 3.0f * k, 4, rgb(235, 245, 235));
        box(x, z, 0, 0, 7.3f * k, 0, 1.8f * k, 2, 1.8f * k, 4, rgb(220, 235, 220));
    }
    /* postes y plataformas de las banderas */
    for (int f = 0; f < 3; f++) {
        boxx(FX[f], FZ[f], 0, 0, .15f, 0, 7, .3f, 7, 2, WHITE, 3.5f, -1);
        box(FX[f], FZ[f], 0, 0, 4.3f, 0, .3f, 8, .3f, 3, WHITE);
        box(FX[f], FZ[f], 0, 0, 8.4f, 0, .6f, .6f, .6f, 5, WHITE);
    }
    nstatic = nv;
}

/* ---------- escena dinamica ---------- */
static void draw_unit(int i) {
    Unit *q = &u[i];
    if (!q->alive) return;
    float px = q->x, pz = q->z, ry = q->ry, lg = sinf(q->ph) * .3f;
    float sw = q->sw > 0 ? q->sw / .25f : 0;
    unsigned int cl = q->team ? rgb(205, 50, 50) : rgb(60, 105, 225);
    unsigned int tc = q->fl > 0 ? rgb(255, 80, 80) : cl;
    unsigned int dark = rgb(170, 170, 185);
    boxx(px, pz, ry, -.2f, .4f,  lg, .36f, .8f, .38f, 13, dark, 0, -1);
    boxx(px, pz, ry,  .2f, .4f, -lg, .36f, .8f, .38f, 13, dark, 0, -1);
    boxx(px, pz, ry, 0, 1.2f, 0, .8f, .8f, .44f, 1, tc, 0, -1);
    boxx(px, pz, ry, 0, 1.3f, .14f, .66f, .5f, .18f, 0, WHITE, 0, -1);
    boxx(px, pz, ry, 0, 1.88f, 0, .52f, .52f, .52f, 0, WHITE, 0, 6);
    boxx(px, pz, ry, 0, 2.25f, -.06f, .12f, .26f, .42f, 1, cl, 0, -1);
    boxx(px, pz, ry, .54f, 1.2f, -lg * .6f + sw * .55f, .26f, .8f, .28f, 0, WHITE, 0, -1);
    boxx(px, pz, ry, -.54f, 1.2f, lg * .6f, .26f, .8f, .28f, 0, WHITE, 0, -1);
    /* espada */
    boxx(px, pz, ry, .54f, 1.05f, .55f + sw * .8f, .1f, .1f, 1.3f, 8, WHITE, 0, -1);
    boxx(px, pz, ry, .54f, 1.05f, .0f + sw * .8f + .05f, .5f, .1f, .1f, 5, WHITE, 0, -1);
    /* escudo */
    if (i == 0 && blk > 0) {
        boxx(px, pz, ry, 0, 1.3f, .6f, 1.1f, 1.2f, .12f, 5, WHITE, 0, -1);
        boxx(px, pz, ry, 0, 1.3f, .68f, .6f, .7f, .1f, 1, cl, 0, -1);
    } else {
        boxx(px, pz, ry, -.7f, 1.25f, .12f, .12f, .8f, .6f, 5, WHITE, 0, -1);
        boxx(px, pz, ry, -.77f, 1.25f, .12f, .08f, .5f, .35f, 1, cl, 0, -1);
    }
}

static void build_dynamic(void) {
    nv = nstatic;
    for (int f = 0; f < 3; f++) {
        float a = fabsf(cap[f]);
        unsigned int c = a < .05f ? rgb(170, 170, 170) : (cap[f] > 0 ? rgb(50, 105, 230) : rgb(205, 45, 45));
        box(FX[f], FZ[f], 0, 1.4f, 1.8f + 5.6f * a, 0, 2.6f, 1.6f, .14f, 1, c);
    }
    for (int i = 0; i < NU; i++) draw_unit(i);
    for (int k = 0; k < 8; k++)
        if (pj[k].on) {
            box(pj[k].x, pj[k].z, gt * 5, 0, 1.4f, 0, .8f, .8f, .8f, 9, WHITE);
            box(pj[k].x, pj[k].z, 0, 0, 1.4f, 0, .5f, .5f, .5f, 9, rgb(255, 255, 160));
        }
    /* nubes cuadradas a la deriva */
    for (int i = 0; i < 8; i++) {
        float bx = (i * 97) % 600 - 300.f, z = ((i * 53) % 400) - 200.f;
        float x = fmodf(bx + gt * 2.f + 400.f, 800.f) - 400.f;
        boxx(x, z, 0, 0, 75 + (i % 3) * 5, 0, 36 + (i % 4) * 8, 4, 18 + (i % 3) * 6, 15, WHITE, 0, -1);
    }
}

static void build_hud(void) {
    char b[8];
    nh = 0;
    if (gstate == 3) {
        rect(0, 0, SCR_W, SCR_H, 0x50000000);
        draw_textc("WAR OF THE KNIGHTS", 50, 4, rgb(235, 180, 70));
        draw_textc("CONQUISTA", 100, 3, WHITE);
        if (fmodf(gt, 1.2f) < .8f) draw_textc("PULSA START", 150, 2, WHITE);
        draw_textc("X ATACAR   CUADRADO ESCUDO", 200, 2, rgb(220, 220, 220));
        draw_textc("O FUEGO   L R CAMARA", 222, 2, rgb(220, 220, 220));
        return;
    }
    rect(18, 6, 164, 14, 0xff202020); rect(20, 8, (int)(160 * tk[0] / 100), 10, rgb(50, 105, 230));
    rect(298, 6, 164, 14, 0xff202020);
    { int w = (int)(160 * tk[1] / 100); rect(460 - w, 8, w, 10, rgb(210, 50, 50)); }
    num(b, (int)ceilf(tk[0])); draw_text(b, 20, 24, 2, WHITE, 1);
    num(b, (int)ceilf(tk[1])); draw_text(b, 460 - (int)strlen(b) * 12 + 2, 24, 2, WHITE, 1);
    for (int f = 0; f < 3; f++) {
        unsigned int c = own[f] < 0 ? rgb(170, 170, 170) : (own[f] ? rgb(210, 50, 50) : rgb(50, 105, 230));
        char l[2] = {(char)('A' + f), 0};
        rect(208 + f * 22, 4, 20, 20, 0xff202020);
        rect(210 + f * 22, 6, 16, 16, c);
        draw_text(l, 213 + f * 22, 8, 2, 0xffffffffu, 0);
    }
    rect(8, 250, 124, 12, 0xff202020);
    rect(10, 252, (int)(120 * (u[0].hp > 0 ? u[0].hp : 0) / 100), 8, rgb(200, 35, 35));
    rect(8, 240, 124, 7, 0xff202020);
    rect(10, 242, (int)(120 * (1.f - (fcd > 0 ? fcd / 3.f : 0))), 3, rgb(255, 150, 40));
    if (popf > 0 && gstate == 0) draw_textc(popt, 52, 2, rgb(235, 180, 70));
    if (!u[0].alive && gstate == 0) { rect(0, 0, SCR_W, SCR_H, 0x600000a0); draw_textc("HAS CAIDO", 100, 4, WHITE); }
    if (gstate == 1) {
        rect(0, 0, SCR_W, SCR_H, 0x6040c0e0);
        draw_textc("VICTORIA", 80, 7, rgb(255, 215, 90));
        draw_textc("PULSA START", 170, 2, WHITE);
    }
    if (gstate == 2) {
        rect(0, 0, SCR_W, SCR_H, 0x900000c0);
        draw_textc("DERROTA", 80, 7, rgb(255, 110, 110));
        draw_textc("PULSA START", 170, 2, WHITE);
    }
}

/* ---------- render ---------- */
static void sky_quads(void) {
    unsigned int top = 0xffc8783fu, hor = FOGCOL;
    skyv[0].c = top; skyv[0].x = 0;       skyv[0].y = 0;   skyv[0].z = 0;
    skyv[1].c = top; skyv[1].x = SCR_W;   skyv[1].y = 0;   skyv[1].z = 0;
    skyv[2].c = hor; skyv[2].x = SCR_W;   skyv[2].y = 105; skyv[2].z = 0;
    skyv[3] = skyv[0]; skyv[4] = skyv[2];
    skyv[5].c = hor; skyv[5].x = 0;       skyv[5].y = 105; skyv[5].z = 0;
    for (int i = 6; i < 12; i++) skyv[i].c = hor;
    skyv[6].x = 0;     skyv[6].y = 105; skyv[7].x = SCR_W; skyv[7].y = 105; skyv[8].x = SCR_W; skyv[8].y = SCR_H;
    skyv[9] = skyv[6]; skyv[10] = skyv[8]; skyv[11].x = 0; skyv[11].y = SCR_H;
    for (int i = 6; i < 12; i++) skyv[i].z = 0;
}
static void ground_quad(void) {
    float e = 400.f, r = 100.f;
    float P[4][4] = {{-e, -e, 0, 0}, {e, -e, r, 0}, {e, e, r, r}, {-e, e, 0, r}};
    int idx[6] = {0, 1, 2, 0, 2, 3};
    for (int i = 0; i < 6; i++) {
        groundv[i].x = P[idx[i]][0]; groundv[i].y = 0; groundv[i].z = P[idx[i]][1];
        groundv[i].u = P[idx[i]][2]; groundv[i].v = P[idx[i]][3]; groundv[i].c = WHITE;
    }
}

static void render(void) {
    sceKernelDcacheWritebackAll();
    sceGuStart(GU_DIRECT, dlist);
    sceGuClearColor(FOGCOL);
    sceGuClearDepth(0);
    sceGuClear(GU_COLOR_BUFFER_BIT | GU_DEPTH_BUFFER_BIT);

    /* cielo */
    sceGuDisable(GU_DEPTH_TEST); sceGuDisable(GU_TEXTURE_2D); sceGuDisable(GU_FOG);
    sceGuDrawArray(GU_TRIANGLES, GU_COLOR_8888 | GU_VERTEX_16BIT | GU_TRANSFORM_2D, 12, 0, skyv);

    /* mundo 3D */
    sceGumMatrixMode(GU_PROJECTION); sceGumLoadIdentity();
    sceGumPerspective(65.0f, (float)SCR_W / SCR_H, 1.0f, 420.0f);
    float px = u[0].x, pz = u[0].z, fx = sinf(cy), fz = cosf(cy);
    ScePspFVector3 eye = {px - fx * 7.5f, 4.6f, pz - fz * 7.5f};
    ScePspFVector3 ctr = {px + fx * 2.f, 1.7f, pz + fz * 2.f};
    ScePspFVector3 up = {0, 1, 0};
    sceGumMatrixMode(GU_VIEW); sceGumLoadIdentity(); sceGumLookAt(&eye, &ctr, &up);
    sceGumMatrixMode(GU_MODEL); sceGumLoadIdentity();
    sceGuEnable(GU_DEPTH_TEST); sceGuEnable(GU_TEXTURE_2D); sceGuEnable(GU_FOG);

    sceGuTexImage(0, 32, 32, 32, grass);
    sceGumDrawArray(GU_TRIANGLES, GU_TEXTURE_32BITF | GU_COLOR_8888 | GU_VERTEX_32BITF | GU_TRANSFORM_3D, 6, 0, groundv);
    sceGuTexImage(0, 128, 128, 128, atlas);
    sceGumDrawArray(GU_TRIANGLES, GU_TEXTURE_32BITF | GU_COLOR_8888 | GU_VERTEX_32BITF | GU_TRANSFORM_3D, nv, 0, pool);

    /* interfaz */
    sceGuDisable(GU_DEPTH_TEST); sceGuDisable(GU_TEXTURE_2D); sceGuDisable(GU_FOG);
    sceGuDrawArray(GU_TRIANGLES, GU_COLOR_8888 | GU_VERTEX_16BIT | GU_TRANSFORM_2D, nh, 0, hud);
    sceGuFinish();
    sceGuSync(0, 0);
    sceDisplayWaitVblankStart();
    sceGuSwapBuffers();
}

static void init_gu(void) {
    sceGuInit();
    sceGuStart(GU_DIRECT, dlist);
    sceGuDrawBuffer(GU_PSM_8888, (void *)0, BUF_W);
    sceGuDispBuffer(SCR_W, SCR_H, (void *)0x88000, BUF_W);
    sceGuDepthBuffer((void *)0x110000, BUF_W);
    sceGuOffset(2048 - (SCR_W / 2), 2048 - (SCR_H / 2));
    sceGuViewport(2048, 2048, SCR_W, SCR_H);
    sceGuDepthRange(65535, 0);
    sceGuScissor(0, 0, SCR_W, SCR_H);
    sceGuEnable(GU_SCISSOR_TEST);
    sceGuDepthFunc(GU_GEQUAL);
    sceGuDisable(GU_CULL_FACE);
    sceGuShadeModel(GU_SMOOTH);
    sceGuEnable(GU_BLEND);
    sceGuBlendFunc(GU_ADD, GU_SRC_ALPHA, GU_ONE_MINUS_SRC_ALPHA, 0, 0);
    sceGuTexMode(GU_PSM_8888, 0, 0, 0);
    sceGuTexFunc(GU_TFX_MODULATE, GU_TCC_RGBA);
    sceGuTexFilter(GU_NEAREST, GU_NEAREST);
    sceGuTexWrap(GU_REPEAT, GU_REPEAT);
    sceGuTexScale(1.0f, 1.0f);
    sceGuTexOffset(0.0f, 0.0f);
    sceGuAmbientColor(0xffffffff);
    sceGuFog(60.0f, 300.0f, FOGCOL);
    sceGuFinish();
    sceGuSync(0, 0);
    sceDisplayWaitVblankStart();
    sceGuDisplay(GU_TRUE);
}

int main(void) {
    setup_callbacks();
    scePowerSetClockFrequency(333, 333, 166);
    sceCtrlSetSamplingCycle(0);
    sceCtrlSetSamplingMode(PSP_CTRL_MODE_ANALOG);
    init_gu();
    gen_tex();
    sky_quads();
    ground_quad();
    new_game(3);
    build_static();

    SceCtrlData pad; unsigned int old = 0;
    unsigned int last = sceKernelGetSystemTimeLow();
    memset(&pad, 0, sizeof(pad));
    while (1) {
        sceCtrlPeekBufferPositive(&pad, 1);
        unsigned int now = sceKernelGetSystemTimeLow();
        float dt = (now - last) / 1000000.0f; last = now;
        if (dt > .05f) dt = .05f;
        upd(dt, &pad, pad.Buttons & ~old);
        old = pad.Buttons;
        build_dynamic();
        build_hud();
        render();
    }
    return 0;
}
