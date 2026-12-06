/*
 * RICK AND MORTY: PIXEL ADVENTURE  (PSP homebrew)
 * FAN GAME - not official, non-commercial.
 * Rick and Morty and all related characters/copyrights belong to Adult Swim.
 * All graphics are drawn by code. No external libraries.
 */
#include <pspkernel.h>
#include <pspdisplay.h>
#include <pspctrl.h>
#include <string.h>
#include <stdlib.h>
#include <math.h>

PSP_MODULE_INFO("RickMortyFan", 0, 1, 0);
PSP_MAIN_THREAD_ATTR(THREAD_ATTR_USER);

#define SW 240
#define SH 136
#define TS 8
#define LH 17
#define LWMAX 200
#define RGB(r,g,b) (0xFF000000u | ((u32)(b) << 16) | ((u32)(g) << 8) | (u32)(r))

/* ---------- exit callback ---------- */
static int running = 1;
static int exit_cb(int a1, int a2, void *c) { running = 0; sceKernelExitGame(); return 0; }
static int cb_thread(SceSize args, void *argp) {
    int id = sceKernelCreateCallback("exit", exit_cb, NULL);
    sceKernelRegisterExitCallback(id);
    sceKernelSleepThreadCB();
    return 0;
}
static void setup_cb(void) {
    int t = sceKernelCreateThread("cb", cb_thread, 0x11, 0xFA0, 0, NULL);
    if (t >= 0) sceKernelStartThread(t, 0, NULL);
}

/* ---------- video ---------- */
static u32 lo[SW * SH];
static u32 screen[512 * 272];

static void px(int x, int y, u32 c) { if ((unsigned)x < SW && (unsigned)y < SH) lo[y * SW + x] = c; }
static void rect(int x, int y, int w, int h, u32 c) {
    int x1 = x + w, y1 = y + h;
    if (x < 0) x = 0;
    if (y < 0) y = 0;
    if (x1 > SW) x1 = SW;
    if (y1 > SH) y1 = SH;
    for (int j = y; j < y1; j++) for (int i = x; i < x1; i++) lo[j * SW + i] = c;
}
static void flip(void) {
    for (int y = 0; y < SH; y++) {
        u32 *d = &screen[(y * 2) * 512];
        const u32 *s = &lo[y * SW];
        for (int x = 0; x < SW; x++) { d[x * 2] = s[x]; d[x * 2 + 1] = s[x]; }
        memcpy(d + 512, d, 480 * 4);
    }
    sceDisplayWaitVblankStart();
    memcpy((void *)0x44000000, screen, sizeof(screen));
}

/* ---------- sprites ---------- */
static u32 pal(char ch) {
    switch (ch) {
    case 'k': return RGB(20, 20, 30);
    case 'w': return RGB(240, 240, 245);
    case 'b': return RGB(120, 200, 245);
    case 's': return RGB(245, 205, 160);
    case 'n': return RGB(120, 70, 30);
    case 'y': return RGB(250, 220, 40);
    case 'p': return RGB(50, 80, 170);
    case 'q': return RGB(120, 100, 80);
    case 'g': return RGB(60, 255, 90);
    case 'G': return RGB(70, 170, 70);
    case 'r': return RGB(230, 40, 40);
    case 'd': return RGB(60, 60, 70);
    case 'o': return RGB(255, 140, 30);
    case 'P': return RGB(160, 70, 200);
    default: return 0;
    }
}
static void spr(const char *const *rows, int w, int h, int x, int y, int flipx, int scale, u32 force) {
    for (int j = 0; j < h; j++) for (int i = 0; i < w; i++) {
        char ch = rows[j][flipx ? w - 1 - i : i];
        if (ch == '.') continue;
        rect(x + i * scale, y + j * scale, scale, scale, force ? force : pal(ch));
    }
}

static const char *const S_RICK[14] = {
    "..b.bb.b..", ".bbbbbbbb.", ".bssssssb.", ".swkssskws", ".ssssssss.",
    "..ssdddss.", ".wwwwwwww.", "swwwwwwwws", "wwwwwwwwww", "wwwwwwwwww",
    ".wwwwwwww.", "..qqqqqq..", "..qq..qq..", "..kk..kk.."
};
static const char *const S_MORTY[14] = {
    "..nnnnnn..", ".nnnnnnnn.", ".nssssssn.", ".swkssskws", ".ssssssss.",
    "..ssdddss.", "..yyyyyy..", ".yyyyyyyy.", "syyyyyyyys", ".yyyyyyyy.",
    "..yyyyyy..", "..pppppp..", "..pp..pp..", "..kk..kk.."
};
static const char *const S_ENEMY[10] = {
    "..GGGGGG..", ".GGGGGGGG.", "GGrrGGrrGG", "GGrkGGrkGG", "GGGGGGGGGG",
    ".GGdddddG.", "..GGGGGG..", ".dGGGGGGd.", "..dd..dd..", "..dd..dd.."
};
static const char *const S_DRONE[6] = {
    "..wwwwww..", "....dd....", ".dddddddd.", "dddrrrrddd", ".dddddddd.", "..d.dd.d.."
};
static const char *const S_BOSS[10] = {
    "..PPPPPP..", ".PPPPPPPP.", "PPooPPooPP", "PPokPPokPP", "PPPPPPPPPP",
    ".PwdwdwdwP", "..PPPPPP..", ".dPPPPPPd.", "..dd..dd..", "..dd..dd.."
};
static const char *const S_HEART[6] = {
    ".rr.rr.", "rrrrrrr", "rrrrrrr", ".rrrrr.", "..rrr..", "...r..."
};
static const char *const S_SCH[6] = {
    "..yy..", ".yyyy.", "yyoyyy", "yyoyyy", ".yyyy.", "..yy.."
};
static const char *const S_SAUCE[7] = {
    ".rrrr.", "rrwwrr", "rrwwrr", "rrrrrr", "rroorr", "rrrrrr", ".rrrr."
};

/* ---------- tiny 3x5 font ---------- */
static const char *FCH = "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789 .:!-/?,";
static const char *FD[] = {
    "25755", "65656", "34443", "65556", "74647", "74644", "34553", "55755", "72227", "11152",
    "55655", "44447", "57755", "65555", "25552", "65644", "25573", "65655", "34216", "72222",
    "55557", "55552", "55775", "55255", "55222", "71247",
    "75557", "26227", "61247", "61216", "55711", "74616", "34757", "71222", "75757", "75716",
    "00000", "00002", "02020", "22202", "00700", "11244", "61202", "00024"
};
static void text(int x, int y, const char *s, u32 c, int sc) {
    for (; *s; s++) {
        char ch = *s;
        if (ch >= 'a' && ch <= 'z') ch -= 32;
        const char *p = strchr(FCH, ch);
        int idx = p ? (int)(p - FCH) : 36;
        const char *g = FD[idx];
        for (int r = 0; r < 5; r++) {
            int bits = g[r] - '0';
            for (int cc = 0; cc < 3; cc++)
                if (bits & (4 >> cc)) rect(x + cc * sc, y + r * sc, sc, sc, c);
        }
        x += 4 * sc;
    }
}
static void tsh(int x, int y, const char *s, u32 c, int sc) {
    text(x + sc, y + sc, s, RGB(0, 0, 0), sc);
    text(x, y, s, c, sc);
}
static void tc(int y, const char *s, u32 c, int sc) {
    int w = (int)strlen(s) * 4 * sc - sc;
    tsh((SW - w) / 2, y, s, c, sc);
}

/* ---------- random ---------- */
static unsigned rs = 1;
static int rnd(int n) { rs = rs * 1103515245u + 12345u; return (int)((rs >> 16) % (unsigned)n); }

/* ---------- game data ---------- */
enum { ST_TITLE, ST_CTRL, ST_INTRO, ST_PLAY, ST_PAUSE, ST_OVER, ST_CLEAR, ST_WIN };
static int state = ST_TITLE, menu = 0, lvl = 0, score = 0, scoreStart = 0, ft = 0, banner = 0;
static unsigned pad_now = 0, pad_old = 0, pr = 0;
static int stick_x = 128;

static unsigned char tile[LH][LWMAX]; /* 0 empty, 1 ground, 2 one-way platform, 3 spikes */
static int LW = 140, arenaX = 9999, bossDead = 0, cam = 0;

typedef struct { float x, y, vx, vy, home, by; int type, hp, alive, t, flash; } Ent;
#define MAXE 48
static Ent en[MAXE];
static int nen;

typedef struct { int x, y, type, on; } Item;
#define MAXI 220
static Item it[MAXI];
static int nit;

typedef struct { float x, y, vx, vy; int on, hostile; } Shot;
static Shot shots[32];

typedef struct { float x, y, vx, vy; int life; u32 c; } Part;
#define MAXP 100
static Part pt[MAXP];

typedef struct { float x, y, vx; int hp, alive, t, flash, active; } Boss;
static Boss B;

typedef struct {
    float x, y, vx, vy, sx, sy;
    int onG, face, who, hp, inv, jumps, cd, kb, kbdir;
} Player;
static Player P;

static const char *bub = "";
static int bubT = 0;
static void say(const char *s) { bub = s; bubT = 60; }

static void burst(float x, float y, u32 c, int n) {
    for (int i = 0; i < n; i++) {
        for (int k = 0; k < MAXP; k++) if (pt[k].life <= 0) {
            pt[k].x = x; pt[k].y = y;
            pt[k].vx = (rnd(100) - 50) / 25.0f;
            pt[k].vy = (rnd(100) - 80) / 25.0f;
            pt[k].life = 20 + rnd(20);
            pt[k].c = c;
            break;
        }
    }
}

/* ---------- tiles & collision ---------- */
static int is_ground(int tx, int ty) {
    if (tx < 0 || tx >= LW) return 1;
    if (ty < 0 || ty >= LH) return 0;
    return tile[ty][tx] == 1;
}
static int standable(int tx, int ty) {
    if (tx < 0 || tx >= LW) return 1;
    if (ty < 0 || ty >= LH) return 0;
    return tile[ty][tx] == 1 || tile[ty][tx] == 2;
}
static int hit(float x, float y, int w, int h) {
    int x0 = (int)floorf(x / TS), x1 = (int)floorf((x + w - 0.01f) / TS);
    int y0 = (int)floorf(y / TS), y1 = (int)floorf((y + h - 0.01f) / TS);
    for (int j = y0; j <= y1; j++) for (int i = x0; i <= x1; i++) if (is_ground(i, j)) return 1;
    return 0;
}
/* moves vertically, returns 1 if landed on ground */
static int move_y(float *x, float *y, float *vy, int w, int h) {
    float ny = *y + *vy;
    if (hit(*x, ny, w, h)) {
        int landed = 0;
        if (*vy > 0) { *y = floorf((ny + h) / TS) * TS - h; landed = 1; }
        else { *y = (floorf(ny / TS) + 1) * TS; }
        *vy = 0;
        return landed;
    }
    if (*vy > 0) {
        int fy = (int)floorf((ny + h) / TS);
        if (fy >= 0 && fy < LH) {
            int x0 = (int)floorf(*x / TS), x1 = (int)floorf((*x + w - 0.01f) / TS);
            for (int i = x0; i <= x1; i++)
                if (i >= 0 && i < LW && tile[fy][i] == 2 && *y + h <= fy * TS + 0.01f) {
                    *y = (float)(fy * TS - h); *vy = 0; return 1;
                }
        }
    }
    *y = ny;
    return 0;
}
static int ov(float ax, float ay, float aw, float ah, float bx, float by, float bw, float bh) {
    return ax < bx + bw && ax + aw > bx && ay < by + bh && ay + ah > by;
}

/* ---------- level generation ---------- */
static void add_item(int tx, int ty, int type) {
    if (nit < MAXI && tx >= 0 && tx < LW) { it[nit].x = tx; it[nit].y = ty; it[nit].type = type; it[nit].on = 1; nit++; }
}
static void add_walker(int tx, float y) {
    if (nen < MAXE) {
        Ent *e = &en[nen++]; memset(e, 0, sizeof *e);
        e->x = tx * 8.0f; e->y = y; e->vx = rnd(2) ? 0.4f : -0.4f; e->type = 0; e->alive = 1; e->hp = 1;
    }
}
static void add_flyer(int tx, int ty) {
    if (nen < MAXE) {
        Ent *e = &en[nen++]; memset(e, 0, sizeof *e);
        e->x = tx * 8.0f; e->home = e->x; e->y = ty * 8.0f; e->by = e->y; e->vx = 0.5f;
        e->type = 1; e->alive = 1; e->hp = 1;
    }
}

static void gen_level(int lv) {
    memset(tile, 0, sizeof tile);
    memset(shots, 0, sizeof shots);
    memset(pt, 0, sizeof pt);
    nen = 0; nit = 0; rs = 4242u + (unsigned)lv * 911u;
    LW = lv == 0 ? 140 : (lv == 1 ? 170 : 120);
    arenaX = (lv == 2) ? LW - 34 : LW + 100;
    int x = 0;
    while (x < LW) {
        int run = (x < 12) ? 12 : 6 + rnd(9);
        if (x + run > LW) run = LW - x;
        if (x + run > arenaX) run = LW - x;
        if (lv < 2 && LW - x - run < 14) run = LW - x;
        for (int i = 0; i < run; i++) { tile[15][x + i] = 1; tile[16][x + i] = 1; }
        int mid = x + run / 2;
        if (x >= 14 && mid < arenaX - 2 && run >= 7) {
            int r = rnd(10);
            if (r < 4) add_walker(mid, 110);
            else if (r < 6) {
                tile[14][mid] = 3;
                if (rnd(2) && mid + 1 < x + run - 1) tile[14][mid + 1] = 3;
                add_item(mid, 11, 0);
            } else if (r == 6 && lv >= 1) { add_walker(x + 2, 110); add_walker(x + run - 3, 110); }
        }
        for (int i = 1; i < run - 1 && x + i < arenaX; i++) if (rnd(4) == 0) add_item(x + i, 13, 0);
        if (x >= 14 && x + run <= arenaX && run >= 6 && rnd(3) == 0) {
            int p0 = x + 1 + rnd(run - 4), py = 11 + rnd(2);
            for (int i = 0; i < 3; i++) tile[py][p0 + i] = 2;
            add_item(p0 + 1, py - 2, 0);
            if (rnd(30) == 0) add_item(p0 + 1, py - 2, 1);
            if (lv >= 1 && rnd(2)) add_flyer(p0 + 1, py - 4);
        }
        x += run;
        if (x >= 14 && x < LW - 14 && x < arenaX - 8) {
            int gap = 2 + rnd(3);
            if (x + gap + 10 < LW && x + gap < arenaX - 6) {
                if (rnd(2)) add_item(x + gap / 2, 12, 0);
                x += gap;
            }
        }
    }
    if (lv == 2) {
        for (int k = 0; k < 3; k++) {
            int p0 = arenaX + 4 + k * 10, py = (k == 1) ? 10 : 11;
            for (int i = 0; i < 4; i++) tile[py][p0 + i] = 2;
            add_item(p0 + 1, py - 2, k == 1 ? 1 : 0);
            add_item(p0 + 2, py - 2, 0);
        }
        add_flyer(10, 8);
    }
}

static void start_level(int lv) {
    gen_level(lv);
    memset(&P, 0, sizeof P);
    P.x = 16; P.y = 100; P.sx = 16; P.sy = 104; P.face = 1; P.hp = 5;
    static int who_keep = 0;
    if (lv == 0) who_keep = 0;
    P.who = who_keep;
    bossDead = 0;
    memset(&B, 0, sizeof B);
    if (lv == 2) { B.x = (arenaX + 14) * 8.0f; B.y = 36; B.vx = 0.9f; B.hp = 25; B.alive = 1; }
    scoreStart = score;
    banner = 170; cam = 0; bubT = 0;
    state = ST_PLAY;
}

/* ---------- player ---------- */
static void hurt(int dir) {
    if (P.inv > 0) return;
    P.hp--; P.inv = 90; P.vy = -2.6f; P.kb = 10; P.kbdir = dir;
    say(P.who ? "OH GEEZ!" : "-BURP-");
    burst(P.x + 4, P.y + 7, RGB(230, 40, 40), 10);
    if (P.hp <= 0) state = ST_OVER;
}

static void add_shot(float x, float y, float vx, float vy, int hostile) {
    for (int i = 0; i < 32; i++) if (!shots[i].on) {
        shots[i].x = x; shots[i].y = y; shots[i].vx = vx; shots[i].vy = vy; shots[i].on = 1; shots[i].hostile = hostile;
        return;
    }
}

static void boss_fire(float ang_off) {
    float dx = (P.x + 4) - (B.x + 20), dy = (P.y + 7) - (B.y + 30);
    float len = sqrtf(dx * dx + dy * dy) + 0.01f;
    float c = cosf(ang_off), s = sinf(ang_off);
    float ux = dx / len, uy = dy / len;
    float vx = (ux * c - uy * s) * 1.7f, vy = (ux * s + uy * c) * 1.7f;
    add_shot(B.x + 20, B.y + 30, vx, vy, 1);
}

static void update_play(void) {
    if (pr & PSP_CTRL_START) { state = ST_PAUSE; return; }
    if (pr & (PSP_CTRL_LTRIGGER | PSP_CTRL_RTRIGGER)) {
        P.who ^= 1;
        say(P.who ? "OH GEEZ!" : "WUBBA LUBBA!");
        burst(P.x + 4, P.y + 7, P.who ? RGB(250, 220, 40) : RGB(120, 200, 245), 12);
    }
    int l = (pad_now & PSP_CTRL_LEFT) || stick_x < 80;
    int r = (pad_now & PSP_CTRL_RIGHT) || stick_x > 176;
    float spd = P.who ? 1.35f : 1.6f, tvx = 0;
    if (l) tvx -= spd;
    if (r) tvx += spd;
    if (l && !r) P.face = -1;
    if (r && !l) P.face = 1;
    if (P.kb > 0) { P.kb--; tvx = P.kbdir * 1.6f; }
    P.vx = tvx;

    if (pr & PSP_CTRL_CROSS) {
        if (P.onG) { P.vy = P.who ? -4.0f : -3.8f; P.jumps = 1; }
        else if (P.who == 1) {
            if (P.jumps == 0) P.jumps = 1;
            if (P.jumps < 2) { P.vy = -3.6f; P.jumps = 2; burst(P.x + 4, P.y + 14, RGB(250, 250, 250), 6); say("OH JEEZ!"); }
        }
    }
    if (!(pad_now & PSP_CTRL_CROSS) && P.vy < -1.5f) P.vy = -1.5f;
    P.vy += 0.2f;
    if (P.vy > 4.5f) P.vy = 4.5f;

    float nx = P.x + P.vx;
    if (!hit(nx, P.y, 8, 14)) P.x = nx;
    P.onG = move_y(&P.x, &P.y, &P.vy, 8, 14);
    if (P.onG) P.jumps = 0;

    if (P.cd > 0) P.cd--;
    if (P.who == 0 && (pad_now & (PSP_CTRL_SQUARE | PSP_CTRL_CIRCLE)) && P.cd == 0) {
        add_shot(P.x + (P.face > 0 ? 9 : -3), P.y + 6, P.face * 4.5f, 0, 0);
        P.cd = 12;
    }
    if (P.inv > 0) P.inv--;

    /* spikes */
    {
        int x0 = (int)floorf(P.x / 8), x1 = (int)floorf((P.x + 7.9f) / 8);
        int y0 = (int)floorf(P.y / 8), y1 = (int)floorf((P.y + 13.9f) / 8);
        for (int j = y0; j <= y1; j++) for (int i = x0; i <= x1; i++)
            if (i >= 0 && i < LW && j >= 0 && j < LH && tile[j][i] == 3) hurt(-P.face);
    }
    /* safe spot for respawn */
    if (P.onG) {
        int a = (int)floorf(P.x / 8), b = (int)floorf((P.x + 7.9f) / 8), fy = (int)floorf((P.y + 14.5f) / 8);
        if (is_ground(a - 1, fy) && is_ground(a, fy) && is_ground(b, fy) && is_ground(b + 1, fy)
            && tile[14][a] != 3 && tile[14][b] != 3) { P.sx = P.x; P.sy = P.y; }
    }
    /* fell into a pit */
    if (P.y > SH + 10) {
        P.hp--; say("AAAAH!");
        if (P.hp <= 0) { state = ST_OVER; return; }
        P.x = P.sx; P.y = P.sy; P.vy = 0; P.inv = 90;
    }

    /* items */
    for (int i = 0; i < nit; i++) if (it[i].on && ov(P.x, P.y, 8, 14, it[i].x * 8 + 1.0f, it[i].y * 8 + 1.0f, 6, 6)) {
        it[i].on = 0;
        if (it[i].type == 0) { score++; burst(it[i].x * 8 + 4.0f, it[i].y * 8 + 4.0f, RGB(250, 220, 40), 4); }
        else { if (P.hp < 5) P.hp++; say("SZECHUAN SAUCE!"); burst(it[i].x * 8 + 4.0f, it[i].y * 8 + 4.0f, RGB(230, 40, 40), 10); }
    }

    /* enemies */
    for (int i = 0; i < nen; i++) {
        Ent *e = &en[i];
        if (!e->alive) continue;
        e->t++;
        int h = e->type ? 6 : 10;
        if (e->type == 0) {
            float nx2 = e->x + e->vx;
            int fx = (int)floorf((e->vx > 0 ? nx2 + 10 : nx2) / 8);
            int fy = (int)floorf((e->y + 11) / 8);
            if (hit(nx2, e->y, 10, 10) || !standable(fx, fy)) e->vx = -e->vx; else e->x = nx2;
            e->vy += 0.2f; if (e->vy > 4) e->vy = 4;
            move_y(&e->x, &e->y, &e->vy, 10, 10);
        } else {
            e->x += e->vx;
            if (fabsf(e->x - e->home) > 40) e->vx = -e->vx;
            e->y = e->by + sinf(e->t * 0.07f) * 10;
        }
        if (ov(P.x, P.y, 8, 14, e->x, e->y, 10, (float)h)) {
            if (P.vy > 0.3f && (P.y + 14 - P.vy) <= e->y + 5) {
                e->alive = 0; burst(e->x + 5, e->y + 5, RGB(70, 170, 70), 14);
                P.vy = -3.2f; P.jumps = 1; score += 3;
            } else hurt(P.x < e->x ? -1 : 1);
        }
    }

    /* boss */
    if (B.alive) {
        if (!B.active && P.x > arenaX * 8 - 100) B.active = 1;
        if (B.active) {
            B.t++;
            float k = B.hp < 12 ? 1.5f : 1.0f;
            B.x += B.vx * k;
            float lo_x = arenaX * 8.0f + 8, hi_x = (LW - 2) * 8.0f - 40;
            if (B.x < lo_x) { B.x = lo_x; B.vx = fabsf(B.vx); }
            if (B.x > hi_x) { B.x = hi_x; B.vx = -fabsf(B.vx); }
            B.y = 34 + sinf(B.t * 0.05f) * 10;
            int rate = B.hp < 12 ? 45 : 70;
            if (B.t % rate == 0) {
                boss_fire(0);
                if (B.hp < 12) { boss_fire(0.35f); boss_fire(-0.35f); }
            }
            if (B.flash > 0) B.flash--;
            if (ov(P.x, P.y, 8, 14, B.x + 4, B.y + 4, 32, 32)) hurt(P.x < B.x + 20 ? -1 : 1);
        }
        if (B.hp <= 0) {
            B.alive = 0; bossDead = 1; score += 50;
            burst(B.x + 20, B.y + 20, RGB(160, 70, 200), 40);
            burst(B.x + 20, B.y + 20, RGB(255, 255, 255), 30);
            say("WUBBA LUBBA DUB DUB!");
        }
    }

    /* shots */
    for (int i = 0; i < 32; i++) {
        Shot *s = &shots[i];
        if (!s->on) continue;
        s->x += s->vx; s->y += s->vy;
        if (s->x < cam - 10 || s->x > cam + SW + 10 || s->y < -10 || s->y > SH + 10) { s->on = 0; continue; }
        if (is_ground((int)floorf(s->x / 8), (int)floorf(s->y / 8))) { s->on = 0; burst(s->x, s->y, RGB(60, 255, 90), 3); continue; }
        if (!s->hostile) {
            for (int j = 0; j < nen && s->on; j++) {
                Ent *e = &en[j];
                if (e->alive && ov(s->x - 2, s->y - 1, 5, 3, e->x, e->y, 10, e->type ? 6.0f : 10.0f)) {
                    e->alive = 0; s->on = 0; score += 2;
                    burst(e->x + 5, e->y + 5, RGB(70, 170, 70), 12);
                }
            }
            if (s->on && B.alive && B.active && ov(s->x - 2, s->y - 1, 5, 3, B.x, B.y, 40, 40)) {
                B.hp--; B.flash = 4; s->on = 0; burst(s->x, s->y, RGB(255, 255, 255), 4);
            }
        } else if (ov(P.x, P.y, 8, 14, s->x - 2, s->y - 2, 4, 4)) {
            hurt(s->vx > 0 ? 1 : -1); s->on = 0;
        }
    }

    /* particles */
    for (int i = 0; i < MAXP; i++) if (pt[i].life > 0) {
        pt[i].x += pt[i].vx; pt[i].y += pt[i].vy; pt[i].vy += 0.1f; pt[i].life--;
    }
    if (bubT > 0) bubT--;
    if (banner > 0) banner--;

    /* exit portal */
    if ((lvl < 2 || bossDead) && ov(P.x, P.y, 8, 14, (LW - 5) * 8.0f, 96, 16, 24)) state = ST_CLEAR;

    cam = (int)P.x - 112;
    if (cam > LW * 8 - SW) cam = LW * 8 - SW;
    if (cam < 0) cam = 0;
}

/* ---------- drawing ---------- */
static const int SKY[3][2][3] = {
    {{40, 20, 80}, {250, 130, 100}}, {{10, 60, 60}, {210, 235, 100}}, {{10, 5, 30}, {140, 25, 70}}
};
static const int HILL[3][2][3] = {
    {{90, 50, 130}, {60, 30, 100}}, {{50, 150, 110}, {30, 110, 80}}, {{80, 25, 80}, {50, 15, 55}}
};
static const u32 TOPC[3] = { RGB(90, 200, 90), RGB(220, 130, 240), RGB(130, 130, 170) };
static const u32 DIRTC[3] = { RGB(110, 70, 40), RGB(80, 40, 100), RGB(50, 50, 70) };

static void draw_bg(int lv, int camx) {
    for (int y = 0; y < SH; y++) {
        int t = y * 100 / SH;
        u32 c = RGB(SKY[lv][0][0] + (SKY[lv][1][0] - SKY[lv][0][0]) * t / 100,
                    SKY[lv][0][1] + (SKY[lv][1][1] - SKY[lv][0][1]) * t / 100,
                    SKY[lv][0][2] + (SKY[lv][1][2] - SKY[lv][0][2]) * t / 100);
        for (int x = 0; x < SW; x++) lo[y * SW + x] = c;
    }
    for (int i = 0; i < 30; i++) {
        int sx = (((i * 67 + 13 - camx / 10) % SW) + SW) % SW, sy = (i * 37) % 70;
        px(sx, sy, ((ft / 20 + i) % 5 == 0) ? RGB(120, 120, 140) : RGB(255, 255, 255));
    }
    {
        int mx = 190 - camx / 30, my = 24, rad = lv == 1 ? 14 : 10;
        u32 mc = lv == 0 ? RGB(240, 240, 220) : (lv == 1 ? RGB(250, 200, 120) : RGB(200, 40, 60));
        for (int dy = -rad; dy <= rad; dy++) for (int dx = -rad; dx <= rad; dx++)
            if (dx * dx + dy * dy <= rad * rad) px(mx + dx, my + dy, mc);
    }
    for (int x = 0; x < SW; x++) {
        float wx = x + camx * 0.2f;
        int hh = 24 + (int)(8 * sinf(wx / 17.0f) + 5 * sinf(wx / 6.0f));
        rect(x, 120 - hh, 1, hh, RGB(HILL[lv][0][0], HILL[lv][0][1], HILL[lv][0][2]));
    }
    for (int x = 0; x < SW; x++) {
        float wx = x + camx * 0.5f;
        int hh = 10 + (int)(6 * sinf(wx / 11.0f) + 3 * sinf(wx / 4.0f));
        rect(x, 120 - hh, 1, hh, RGB(HILL[lv][1][0], HILL[lv][1][1], HILL[lv][1][2]));
    }
}

static void draw_portal(int x, int y) {
    for (int j = 0; j < 24; j++) for (int i = 0; i < 16; i++) {
        float dx = (i - 7.5f) / 8.0f, dy = (j - 11.5f) / 12.0f, d = dx * dx + dy * dy;
        if (d < 1.0f) {
            int ring = (int)(d * 5.0f - ft * 0.12f);
            u32 c = d > 0.8f ? RGB(220, 255, 220) : ((ring & 1) ? RGB(60, 255, 90) : RGB(20, 140, 50));
            px(x + i, y + j, c);
        }
    }
}

static void draw_tiles(void) {
    int c0 = cam / 8;
    for (int tx = c0; tx <= c0 + SW / 8 + 1 && tx < LW; tx++) for (int ty = 0; ty < LH; ty++) {
        int t = tile[ty][tx], sx = tx * 8 - cam, sy = ty * 8;
        if (t == 1) {
            rect(sx, sy, 8, 8, ty == 16 ? RGB(60, 40, 25) : DIRTC[lvl]);
            if (ty == 15) rect(sx, sy, 8, 2, TOPC[lvl]);
            if ((tx * 7 + ty * 3) % 5 == 0) px(sx + 3, sy + 5, RGB(30, 20, 20));
        } else if (t == 2) {
            rect(sx, sy, 8, 3, RGB(150, 160, 175));
            rect(sx, sy + 3, 8, 1, RGB(70, 75, 90));
            px(sx + 1, sy + 1, RGB(60, 60, 70)); px(sx + 6, sy + 1, RGB(60, 60, 70));
        } else if (t == 3) {
            for (int k = 0; k < 2; k++) for (int j = 0; j < 8; j++) {
                int w = 1 + j / 2;
                rect(sx + k * 4 + (4 - w) / 2, sy + j, w, 1, j < 2 ? RGB(200, 255, 120) : RGB(60, 200, 60));
            }
        }
    }
}

static void draw_play(void) {
    draw_bg(lvl, cam);
    draw_tiles();
    for (int i = 0; i < nit; i++) if (it[i].on) {
        int sx = it[i].x * 8 + 1 - cam;
        if (sx < -8 || sx > SW) continue;
        int dy = (int)(sinf((ft + it[i].x * 5) * 0.1f) * 2);
        if (it[i].type == 0) spr(S_SCH, 6, 6, sx, it[i].y * 8 + 1 + dy, 0, 1, 0);
        else spr(S_SAUCE, 6, 7, sx, it[i].y * 8 + dy, 0, 1, 0);
    }
    if (lvl < 2 || bossDead) draw_portal((LW - 5) * 8 - cam, 96);
    for (int i = 0; i < nen; i++) if (en[i].alive) {
        int sx = (int)en[i].x - cam;
        if (sx < -12 || sx > SW + 12) continue;
        if (en[i].type == 0) spr(S_ENEMY, 10, 10, sx, (int)en[i].y, en[i].vx < 0, 1, 0);
        else spr(S_DRONE, 10, 6, sx, (int)en[i].y, 0, 1, 0);
    }
    if (B.alive) spr(S_BOSS, 10, 10, (int)B.x - cam, (int)B.y, 0, 4, B.flash > 0 ? RGB(255, 255, 255) : 0);
    /* player */
    if (!(P.inv > 0 && ((ft / 4) & 1))) {
        int sx = (int)P.x - 1 - cam, sy = (int)P.y;
        spr(P.who ? S_MORTY : S_RICK, 10, 14, sx, sy, P.face < 0, 1, 0);
        if (P.who == 0) {
            int gx = P.face > 0 ? sx + 9 : sx - 2;
            rect(gx, sy + 7, 3, 2, RGB(90, 90, 100));
            px(P.face > 0 ? gx + 3 : gx - 1, sy + 7, RGB(60, 255, 90));
            px(P.face > 0 ? gx + 3 : gx - 1, sy + 8, RGB(60, 255, 90));
        }
    }
    for (int i = 0; i < 32; i++) if (shots[i].on) {
        int sx = (int)shots[i].x - cam, sy = (int)shots[i].y;
        if (!shots[i].hostile) { rect(sx - 2, sy - 1, 5, 3, RGB(60, 255, 90)); px(sx, sy, RGB(255, 255, 255)); }
        else { rect(sx - 2, sy - 2, 4, 4, RGB(255, 60, 60)); rect(sx - 1, sy - 1, 2, 2, RGB(255, 200, 100)); }
    }
    for (int i = 0; i < MAXP; i++) if (pt[i].life > 0) rect((int)pt[i].x - cam, (int)pt[i].y, 2, 2, pt[i].c);
    if (bubT > 0) {
        int w = (int)strlen(bub) * 4 + 2, bx = (int)P.x - cam + 4 - w / 2, by = (int)P.y - 10;
        rect(bx - 1, by - 1, w + 2, 8, RGB(255, 255, 255));
        text(bx + 1, by + 1, bub, RGB(20, 20, 30), 1);
    }
    /* HUD */
    for (int i = 0; i < 5; i++) spr(S_HEART, 7, 6, 3 + i * 9, 3, 0, 1, i < P.hp ? 0 : RGB(70, 70, 80));
    {
        char buf[32] = "SCHMECKLES: ";
        char num[12]; int n = score, k = 0;
        if (n == 0) num[k++] = '0';
        while (n > 0) { num[k++] = '0' + n % 10; n /= 10; }
        int len = (int)strlen(buf);
        while (k > 0) buf[len++] = num[--k];
        buf[len] = 0;
        tsh(3, 12, buf, RGB(250, 220, 40), 1);
    }
    {
        const char *nm = P.who ? "MORTY" : "RICK";
        tsh(SW - 4 - (int)strlen(nm) * 4, 3, nm, P.who ? RGB(250, 220, 40) : RGB(120, 200, 245), 1);
        tsh(SW - 4 - 36, 11, "L/R: SWAP", RGB(200, 200, 200), 1);
    }
    if (B.alive && B.active) {
        rect(60, 126, 120, 6, RGB(20, 20, 30));
        rect(61, 127, 118 * B.hp / 25, 4, RGB(230, 40, 40));
        tc(118, "GIANT HEAD", RGB(255, 255, 255), 1);
    }
    if (banner > 0 && state == ST_PLAY) {
        static const char *LN[3] = { "1: THE GARAGE DIMENSION", "2: PLANET GLORPTHON", "3: GIANT HEAD ARENA" };
        rect(0, 54, SW, 18, RGB(0, 0, 0));
        tc(59, LN[lvl], RGB(120, 255, 120), 1);
    }
}

static const char *INTRO[3][4] = {
    { "COME ON MORTY! THE FEDERATION STOLE", "MY PORTAL FLUID! WUBBA LUBBA DUB DUB!", "MORTY: OH GEEZ RICK...", "TIP: PRESS L OR R TO SWAP US." },
    { "RICK: -BURP- SPACE BUGS EVERYWHERE!", "MORTY: THEY LOOK ANGRY RICK!", "TIP: MORTY CAN DOUBLE JUMP.", "TIP: RICK HAS THE PORTAL GUN." },
    { "THE GIANT HEAD GUARDS THE FLUID!", "ONLY RICK CAN SHOOT HIM. SWAP WITH L/R!", "DODGE HIS SHOTS. SZECHUAN SAUCE HEALS.", "GOOD LUCK. DONT DIE. AGAIN." }
};
static const char *LNAME[3] = { "LEVEL 1: THE GARAGE DIMENSION", "LEVEL 2: PLANET GLORPTHON", "LEVEL 3: GIANT HEAD ARENA" };

static void draw_title(void) {
    draw_bg(0, ft / 2);
    int b = (ft / 20) & 1;
    tc(8, "RICK AND MORTY", RGB(120, 255, 120), 3);
    tc(28, "PIXEL ADVENTURE", RGB(250, 220, 40), 2);
    spr(S_RICK, 10, 14, 18, 78 - b * 3, 0, 3, 0);
    spr(S_MORTY, 10, 14, 192, 78 - (1 - b) * 3, 1, 3, 0);
    const char *items[2] = { "START GAME", "CONTROLS" };
    for (int i = 0; i < 2; i++) {
        u32 c = (i == menu) ? RGB(255, 255, 255) : RGB(150, 150, 170);
        tc(56 + i * 18, items[i], c, 2);
        if (i == menu && ((ft / 15) & 1)) tsh(52, 56 + i * 18, ">", RGB(120, 255, 120), 2);
    }
    tc(96, "UP/DOWN + X", RGB(255, 255, 255), 1);
    rect(0, 121, SW, 15, RGB(0, 0, 0));
    tc(123, "FAN-MADE NON-COMMERCIAL GAME. NOT AN OFFICIAL PRODUCT.", RGB(255, 255, 255), 1);
    tc(130, "RICK AND MORTY AND ALL COPYRIGHTS BELONG TO ADULT SWIM.", RGB(250, 220, 40), 1);
}

static void draw_ctrl(void) {
    draw_bg(2, 0);
    tc(8, "CONTROLS", RGB(120, 255, 120), 2);
    const char *L[] = {
        "D-PAD / STICK: MOVE", "X: JUMP (MORTY: DOUBLE JUMP)", "SQUARE OR O: SHOOT (RICK ONLY)",
        "L / R: SWAP RICK AND MORTY", "START: PAUSE", "JUMP ON ENEMIES TO STOMP THEM",
        "COLLECT SCHMECKLES, FIND THE PORTAL"
    };
    for (int i = 0; i < 7; i++) tc(32 + i * 12, L[i], RGB(255, 255, 255), 1);
    if ((ft / 20) & 1) tc(122, "PRESS X TO GO BACK", RGB(250, 220, 40), 1);
}

static void draw_intro(void) {
    draw_bg(lvl, 0);
    rect(0, 120, SW, 16, DIRTC[lvl]); rect(0, 120, SW, 2, TOPC[lvl]);
    tc(10, LNAME[lvl], RGB(120, 255, 120), 1);
    spr(S_RICK, 10, 14, 30, 78, 0, 3, 0);
    spr(S_MORTY, 10, 14, 180, 78, 1, 3, 0);
    rect(0, 36, SW, 44, RGB(0, 0, 0));
    for (int i = 0; i < 4; i++) tc(40 + i * 10, INTRO[lvl][i], i == 3 ? RGB(250, 220, 40) : RGB(255, 255, 255), 1);
    if ((ft / 20) & 1) tc(104, "PRESS X", RGB(255, 255, 255), 1);
}

static void draw_box_text(const char *a, const char *b, const char *c) {
    rect(40, 34, 160, 62, RGB(0, 0, 0));
    tc(40, a, RGB(255, 255, 255), 2);
    if (b) tc(62, b, RGB(250, 220, 40), 1);
    if (c) tc(78, c, RGB(180, 180, 200), 1);
}

static void draw(void) {
    char buf[40];
    switch (state) {
    case ST_TITLE: draw_title(); break;
    case ST_CTRL: draw_ctrl(); break;
    case ST_INTRO: draw_intro(); break;
    case ST_PLAY: draw_play(); break;
    case ST_PAUSE: draw_play(); draw_box_text("PAUSED", "START: CONTINUE", "O: QUIT TO MENU"); break;
    case ST_OVER: draw_play(); draw_box_text("GAME OVER", "X: TRY AGAIN", "O: QUIT TO MENU"); break;
    case ST_CLEAR:
        draw_play();
        draw_box_text("LEVEL CLEAR!", "PRESS X", NULL);
        break;
    case ST_WIN: {
        draw_bg(2, ft);
        tc(10, "YOU WIN!", RGB(120, 255, 120), 3);
        tc(34, "THE PORTAL FLUID IS SAFE... FOR NOW.", RGB(255, 255, 255), 1);
        int n = score, k = 0; char num[12];
        if (n == 0) num[k++] = '0';
        while (n > 0) { num[k++] = '0' + n % 10; n /= 10; }
        strcpy(buf, "SCHMECKLES: ");
        int len = (int)strlen(buf);
        while (k > 0) buf[len++] = num[--k];
        buf[len] = 0;
        tc(48, buf, RGB(250, 220, 40), 2);
        spr(S_RICK, 10, 14, 90, 70 - (((ft / 15) & 1) * 3), 0, 3, 0);
        spr(S_MORTY, 10, 14, 125, 70 - ((((ft / 15) + 1) & 1) * 3), 1, 3, 0);
        tc(100, "THANKS FOR PLAYING!", RGB(255, 255, 255), 1);
        rect(0, 121, SW, 15, RGB(0, 0, 0));
        tc(123, "FAN-MADE NON-COMMERCIAL GAME. NOT AN OFFICIAL PRODUCT.", RGB(255, 255, 255), 1);
        tc(130, "RICK AND MORTY AND ALL COPYRIGHTS BELONG TO ADULT SWIM.", RGB(250, 220, 40), 1);
        break;
    }
    }
}

static void update(void) {
    ft++;
    switch (state) {
    case ST_TITLE:
        if (pr & (PSP_CTRL_UP | PSP_CTRL_DOWN)) menu ^= 1;
        if (pr & PSP_CTRL_CROSS) { if (menu == 0) { lvl = 0; score = 0; state = ST_INTRO; } else state = ST_CTRL; }
        break;
    case ST_CTRL: if (pr & (PSP_CTRL_CROSS | PSP_CTRL_CIRCLE)) state = ST_TITLE; break;
    case ST_INTRO: if (pr & PSP_CTRL_CROSS) start_level(lvl); break;
    case ST_PLAY: update_play(); break;
    case ST_PAUSE:
        if (pr & PSP_CTRL_START) state = ST_PLAY;
        if (pr & PSP_CTRL_CIRCLE) state = ST_TITLE;
        break;
    case ST_OVER:
        if (pr & PSP_CTRL_CROSS) { score = scoreStart; start_level(lvl); }
        if (pr & PSP_CTRL_CIRCLE) state = ST_TITLE;
        break;
    case ST_CLEAR:
        if (pr & PSP_CTRL_CROSS) { lvl++; state = (lvl > 2) ? ST_WIN : ST_INTRO; }
        break;
    case ST_WIN: if (pr & PSP_CTRL_CROSS) state = ST_TITLE; break;
    }
}

int main(void) {
    setup_cb();
    sceDisplaySetMode(0, 480, 272);
    sceDisplaySetFrameBuf((void *)0x04000000, 512, PSP_DISPLAY_PIXEL_FORMAT_8888, PSP_DISPLAY_SETBUF_NEXTFRAME);
    sceCtrlSetSamplingCycle(0);
    sceCtrlSetSamplingMode(PSP_CTRL_MODE_ANALOG);
    memset(&P, 0, sizeof P);
    while (running) {
        SceCtrlData pad;
        sceCtrlPeekBufferPositive(&pad, 1);
        pad_now = pad.Buttons;
        stick_x = pad.Lx;
        pr = pad_now & ~pad_old;
        update();
        pad_old = pad_now;
        draw();
        flip();
    }
    sceKernelExitGame();
    return 0;
}
