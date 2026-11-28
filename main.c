/*
 * WAR OF THE KNIGHTS (Cenizas del Trono) - port nativo para PSP (homebrew)
 * Version simplificada del modo CONQUISTA: banderas A/B/C, puntos, bajas.
 * Compilar con PSPSDK (ver LEEME.md).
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

/* ---------- geometria ---------- */
typedef struct { unsigned int c; float x, y, z; } V;
typedef struct { unsigned int c; short x, y, z; } HV;
#define MAXV 30000
static V  __attribute__((aligned(16))) pool[MAXV];
static HV __attribute__((aligned(16))) hud[600];
static int nv = 0, nstatic = 0, nh = 0;
static unsigned int __attribute__((aligned(16))) dlist[262144];

static void box(float px, float pz, float ry, float lx, float ly, float lz,
                float sx, float sy, float sz, unsigned int col) {
    static const int F[6][4] = {{0,4,6,2},{1,3,7,5},{0,1,5,4},{2,6,7,3},{0,2,3,1},{4,5,7,6}};
    static const float SH[6] = {.70f, .85f, .50f, 1.0f, .65f, .80f};
    float s = sinf(ry), c = cosf(ry);
    V cr[8];
    if (nv + 36 > MAXV) return;
    for (int i = 0; i < 8; i++) {
        float dx = ((i & 1) ? .5f : -.5f) * sx + lx;
        float dy = ((i & 2) ? .5f : -.5f) * sy;
        float dz = ((i & 4) ? .5f : -.5f) * sz + lz;
        cr[i].x = px + dx * c + dz * s;
        cr[i].z = pz - dx * s + dz * c;
        cr[i].y = ly + dy;
    }
    for (int f = 0; f < 6; f++) {
        unsigned int cc = shade(col, SH[f]);
        int q[6] = {0, 1, 2, 0, 2, 3};
        for (int k = 0; k < 6; k++) {
            V *o = &pool[nv++];
            *o = cr[F[f][q[k]]];
            o->c = cc;
        }
    }
}
static void rect(int x, int y, int w, int h, unsigned int c) {
    if (nh + 6 > 600 || w <= 0 || h <= 0) return;
    HV *v = &hud[nh]; nh += 6;
    v[0].c = v[1].c = v[2].c = v[3].c = v[4].c = v[5].c = c;
    v[0].x = x;     v[0].y = y;     v[0].z = 0;
    v[1].x = x + w; v[1].y = y;     v[1].z = 0;
    v[2].x = x + w; v[2].y = y + h; v[2].z = 0;
    v[3] = v[0]; v[4] = v[2];
    v[5].x = x;     v[5].y = y + h; v[5].z = 0;
}

/* ---------- estado del juego ---------- */
#define NU 16
typedef struct { float x, z, ry, hp, cd, rs, sw; int team, alive; } U;
typedef struct { float x, z, dx, dz, life; int team, on; } P;
static U u[NU];
static P pj[8];
static float tk[2], cap[3], cy, fcd, blk;
static int own[3], state; /* state: 0 jugando, 1 victoria, 2 derrota */
static const float FX[3] = {-35, 0, 35}, FZ[3] = {20, 0, -20};

static void spawn(int i) {
    float bz = u[i].team ? -55.f : 55.f;
    u[i].alive = 1; u[i].hp = 100; u[i].cd = 1; u[i].sw = 0;
    u[i].x = (rnd() - .5f) * 40; u[i].z = bz + (rnd() - .5f) * 10;
    u[i].ry = u[i].team ? 0 : PI;
    if (i == 0) { u[i].x = 0; u[i].z = bz; }
}
static void reset(void) {
    tk[0] = tk[1] = 100; state = 0; cy = PI; fcd = 0; blk = 0;
    for (int f = 0; f < 3; f++) { cap[f] = 0; own[f] = -1; }
    for (int i = 0; i < NU; i++) { u[i].team = i < 8 ? 0 : 1; spawn(i); }
    for (int i = 0; i < 8; i++) pj[i].on = 0;
}
static void knock_out(int v) { u[v].alive = 0; u[v].rs = v == 0 ? 4.f : 6.f; tk[u[v].team] -= 1.f; }
static void hit(int v, float dmg) {
    if (!u[v].alive) return;
    if (v == 0 && blk > 0) dmg *= .3f;
    u[v].hp -= dmg;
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

static void update(float dt, SceCtrlData *pad, unsigned int pressed) {
    if (state) { if (pressed & PSP_CTRL_START) reset(); return; }
    U *p = &u[0];

    /* camara */
    if (pad->Buttons & (PSP_CTRL_LTRIGGER | PSP_CTRL_LEFT))  cy -= 2.2f * dt;
    if (pad->Buttons & (PSP_CTRL_RTRIGGER | PSP_CTRL_RIGHT)) cy += 2.2f * dt;

    /* jugador */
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
        }
        if ((pressed & PSP_CTRL_CROSS) && !blk && p->cd <= 0) {
            p->cd = .45f; p->sw = .25f;
            int e = nearest(0, 3.4f);
            if (e >= 0) { p->ry = atan2f(u[e].x - p->x, u[e].z - p->z); hit(e, 34); }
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

    /* bolas de fuego */
    for (int k = 0; k < 8; k++) if (pj[k].on) {
        pj[k].x += pj[k].dx * dt; pj[k].z += pj[k].dz * dt; pj[k].life -= dt;
        if (pj[k].life <= 0) pj[k].on = 0;
        for (int j = 0; j < NU && pj[k].on; j++)
            if (u[j].alive && u[j].team != pj[k].team && d2(pj[k].x, pj[k].z, u[j].x, u[j].z) < 1.7f) {
                hit(j, 45); pj[k].on = 0;
            }
    }

    /* bots */
    for (int i = 1; i < NU; i++) {
        U *b = &u[i];
        if (b->cd > 0) b->cd -= dt;
        if (b->sw > 0) b->sw -= dt;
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
            if (b->cd <= 0) { b->cd = 1.1f + rnd() * .5f; b->sw = .25f; hit(e, 12); }
        } else if (len > 1.5f) {
            b->x += dx / len * 4.2f * dt; b->z += dz / len * 4.2f * dt;
        }
    }
    p->cd -= dt; if (p->sw > 0) p->sw -= dt;

    /* separacion y limites */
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

    /* banderas y puntos */
    int held[2] = {0, 0};
    for (int f = 0; f < 3; f++) {
        int a = 0, c = 0;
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
        if (own[f] >= 0) held[own[f]]++;
    }
    tk[1] -= held[0] * .4f * dt;
    tk[0] -= held[1] * .4f * dt;
    if (tk[0] < 0) tk[0] = 0;
    if (tk[1] < 0) tk[1] = 0;
    if (tk[1] <= 0) state = 1;
    else if (tk[0] <= 0) state = 2;
}

/* ---------- escena ---------- */
static void build_static(void) {
    nv = 0;
    /* suelo a cuadros */
    for (int ix = -14; ix < 14; ix++)
        for (int iz = -14; iz < 14; iz++)
            box(ix * 12 + 6, iz * 12 + 6, 0, 0, -0.5f, 0, 12, 1, 12,
                ((ix + iz) & 1) ? rgb(84, 140, 52) : rgb(98, 156, 62));
    /* arboles */
    for (int i = 0; i < 45; i++) {
        float a = rnd() * 6.28f, r = 60 + rnd() * 100;
        float x = sinf(a) * r, z = cosf(a) * r;
        if (fabsf(x) < 25 && fabsf(z) > 40) continue;
        box(x, z, 0, 0, 1.5f, 0, .7f, 3, .7f, rgb(90, 60, 35));
        box(x, z, 0, 0, 4.0f, 0, 4, 3, 4, rgb(40, 110, 45));
        box(x, z, 0, 0, 6.2f, 0, 2.6f, 2.4f, 2.6f, rgb(50, 130, 55));
    }
    /* castillos de cada bando */
    for (int t = 0; t < 2; t++) {
        float z = t ? -110.f : 110.f;
        unsigned int c = rgb(176, 168, 150);
        box(0, z, 0, 0, 7, 0, 60, 14, 8, c);
        box(-34, z, 0, 0, 12, 0, 12, 24, 12, c);
        box(34, z, 0, 0, 12, 0, 12, 24, 12, c);
        box(-34, z, 0, 0, 26, 0, 14, 3, 14, t ? rgb(138, 28, 28) : rgb(31, 78, 140));
        box(34, z, 0, 0, 26, 0, 14, 3, 14, t ? rgb(138, 28, 28) : rgb(31, 78, 140));
    }
    /* postes de las banderas */
    for (int f = 0; f < 3; f++) box(FX[f], FZ[f], 0, 0, 4, 0, .3f, 8, .3f, rgb(60, 42, 26));
    nstatic = nv;
}

static void draw_unit(int i) {
    U *q = &u[i];
    if (!q->alive) return;
    unsigned int tc = q->team ? rgb(170, 40, 40) : rgb(40, 80, 180);
    float sw = q->sw > 0 ? q->sw / .25f : 0;
    box(q->x, q->z, q->ry, -.25f, .45f, 0, .4f, .9f, .45f, rgb(60, 50, 40));
    box(q->x, q->z, q->ry,  .25f, .45f, 0, .4f, .9f, .45f, rgb(60, 50, 40));
    box(q->x, q->z, q->ry, 0, 1.35f, 0, .95f, 1.0f, .55f, tc);
    box(q->x, q->z, q->ry, 0, 2.15f, 0, .55f, .55f, .55f, rgb(150, 150, 160));
    box(q->x, q->z, q->ry, .6f, 1.3f, .4f + sw * .9f, .12f, .12f, 1.4f, rgb(210, 215, 225));
    if (i == 0 && blk > 0)
        box(q->x, q->z, q->ry, 0, 1.3f, .55f, 1.1f, 1.1f, .12f, rgb(217, 164, 65));
    else
        box(q->x, q->z, q->ry, -.6f, 1.3f, .1f, .12f, .9f, .6f, rgb(217, 164, 65));
}

static void build_dynamic(void) {
    nv = nstatic;
    for (int f = 0; f < 3; f++) {
        float a = fabsf(cap[f]);
        unsigned int c = a < .05f ? rgb(160, 160, 160) : (cap[f] > 0 ? rgb(40, 90, 200) : rgb(190, 40, 40));
        box(FX[f], FZ[f], 0, 1.3f, 1.5f + 5.5f * a, 0, 2.4f, 1.4f, .1f, c);
    }
    for (int i = 0; i < NU; i++) draw_unit(i);
    for (int k = 0; k < 8; k++)
        if (pj[k].on) box(pj[k].x, pj[k].z, 0, 0, 1.4f, 0, .8f, .8f, .8f, rgb(255, 140, 30));
}

static void build_hud(void) {
    nh = 0;
    rect(18, 6, 164, 14, 0xff202020); rect(20, 8, (int)(160 * tk[0] / 100), 10, rgb(50, 100, 220));
    rect(298, 6, 164, 14, 0xff202020);
    { int w = (int)(160 * tk[1] / 100); rect(460 - w, 8, w, 10, rgb(210, 50, 50)); }
    for (int f = 0; f < 3; f++) {
        unsigned int c = own[f] < 0 ? rgb(160, 160, 160) : (own[f] ? rgb(210, 50, 50) : rgb(50, 100, 220));
        rect(212 + f * 20, 6, 16, 14, 0xff202020);
        rect(214 + f * 20, 8, 12, 10, c);
    }
    rect(8, 250, 124, 12, 0xff202020);
    rect(10, 252, (int)(120 * (u[0].hp > 0 ? u[0].hp : 0) / 100), 8, rgb(190, 30, 30));
    rect(8, 240, 124, 7, 0xff202020);
    rect(10, 242, (int)(120 * (1.f - (fcd > 0 ? fcd / 3.f : 0))), 3, rgb(255, 150, 40));
    if (!u[0].alive) rect(0, 0, SCR_W, SCR_H, 0x600000a0);
    if (state == 1) { rect(0, 0, SCR_W, SCR_H, 0x6040c0e0); rect(140, 120, 200, 30, rgb(50, 100, 220)); }
    if (state == 2) { rect(0, 0, SCR_W, SCR_H, 0x900000c0); rect(140, 120, 200, 30, rgb(190, 40, 40)); }
}

static void render(void) {
    sceKernelDcacheWritebackAll();
    sceGuStart(GU_DIRECT, dlist);
    sceGuClearColor(0xffe6b878);
    sceGuClearDepth(0);
    sceGuClear(GU_COLOR_BUFFER_BIT | GU_DEPTH_BUFFER_BIT);

    sceGumMatrixMode(GU_PROJECTION); sceGumLoadIdentity();
    sceGumPerspective(65.0f, (float)SCR_W / SCR_H, 0.5f, 420.0f);
    float px = u[0].x, pz = u[0].z, fx = sinf(cy), fz = cosf(cy);
    ScePspFVector3 eye = {px - fx * 7.f, 4.3f, pz - fz * 7.f};
    ScePspFVector3 ctr = {px + fx * 2.f, 1.6f, pz + fz * 2.f};
    ScePspFVector3 up = {0, 1, 0};
    sceGumMatrixMode(GU_VIEW); sceGumLoadIdentity(); sceGumLookAt(&eye, &ctr, &up);
    sceGumMatrixMode(GU_MODEL); sceGumLoadIdentity();
    sceGuEnable(GU_DEPTH_TEST);
    sceGumDrawArray(GU_TRIANGLES, GU_COLOR_8888 | GU_VERTEX_32BITF | GU_TRANSFORM_3D, nv, 0, pool);

    sceGuDisable(GU_DEPTH_TEST);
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
    reset();
    build_static();

    SceCtrlData pad; unsigned int old = 0;
    unsigned int last = sceKernelGetSystemTimeLow();
    while (1) {
        sceCtrlPeekBufferPositive(&pad, 1);
        unsigned int now = sceKernelGetSystemTimeLow();
        float dt = (now - last) / 1000000.0f; last = now;
        if (dt > .05f) dt = .05f;
        update(dt, &pad, pad.Buttons & ~old);
        old = pad.Buttons;
        build_dynamic();
        build_hud();
        render();
    }
    return 0;
}
