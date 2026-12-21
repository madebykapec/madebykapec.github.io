// hexfield2.c - madebykapec hero: a field of beveled hexagonal prisms, rendered by ray marching.
//
// Two passes, so an animated loop costs minutes instead of hours:
//   static : renders the scene once (hero prism flush with the floor) into layers:
//            L0 = everything except the hero's light, L1 = the hero's light at unit strength,
//            plus per-pixel data for the effects (hit position, edge factor, rune masks).
//            Inside the hero's screen box (ROI) the same data is kept per sample, for clean edges.
//   frame  : for each time t, re-renders only the hero prism (rising, glass glowing, emblem),
//            composites L0 + k(t)*L1, adds the scan line, rune flares and embers,
//            then bloom, filmic tone map, vignette and dither, and writes 8-bit RGB.
//
// build: gcc -O3 -march=native -ffast-math -fopenmp hexfield2.c -o hexfield2 -lm
// usage: hexfield2 static W H SPP yaw pitch dist fov hx hy DIR
//        hexfield2 frames DIR fps t0 nframes [ppm_path]   (8-bit RGB frames to stdout, or one PPM)
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct { float x, y, z; } v3;
static inline v3 V(float x, float y, float z) { v3 r = {x, y, z}; return r; }
static inline v3 add(v3 a, v3 b) { return V(a.x + b.x, a.y + b.y, a.z + b.z); }
static inline v3 sub(v3 a, v3 b) { return V(a.x - b.x, a.y - b.y, a.z - b.z); }
static inline v3 mul(v3 a, float s) { return V(a.x * s, a.y * s, a.z * s); }
static inline v3 vmul(v3 a, v3 b) { return V(a.x * b.x, a.y * b.y, a.z * b.z); }
static inline float dot(v3 a, v3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
static inline v3 cross(v3 a, v3 b) { return V(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x); }
static inline float len(v3 a) { return sqrtf(dot(a, a)); }
static inline v3 norm(v3 a) { return mul(a, 1.0f / len(a)); }
static inline float clampf(float x, float a, float b) { return x < a ? a : (x > b ? b : x); }
static inline float smooth(float a, float b, float x) { float t = clampf((x - a) / (b - a), 0, 1); return t * t * (3 - 2 * t); }
static inline float mixf(float a, float b, float t) { return a + (b - a) * t; }
static inline v3 mixv(v3 a, v3 b, float t) { return add(mul(a, 1 - t), mul(b, t)); }

// ---------------- scene constants ----------------
#define GAP 0.03f        // half gap between tiles (cell inradius is 1)
#define RC 0.17f         // rounded corners of the hexagon (top view)
#define RE 0.04f         // bevel (fillet) radius of the top edge
#define BOTTOM -5.0f
#define RING_TOP -0.42f  // the hero and its six neighbours sit at this level when flush
#define HERO_UP 1.15f    // top of the risen hero
#define CAP_T 0.14f      // thickness of the hero's dark cap
#define YMAX_STATIC 0.6f
#define YMAX_HERO 1.3f

static int W = 640, H = 360, SPP = 1, SQ = 1;
static v3 cam, fwd, rgt, cup;
static float focal, shx, shy, aspect;
static float yawv, pitchv, distv, fovv, hxv, hyv;
static v3 S1, S2, S3;               // softboxes: key (back-left, high), rim (back-right), front fill
static float axr_x, axr_z, axu_x, axu_z;
static v3 heroL;                    // hero light position (risen)
static float scanDx, scanDz;        // scan sweep direction (away from the camera)

// ---------------- hashing / noise ----------------
static inline float hash2(int x, int y) {
    uint32_t h = (uint32_t)x * 374761393u + (uint32_t)y * 668265263u + 1442695041u;
    h = (h ^ (h >> 13)) * 1274126177u;
    h ^= h >> 16;
    return (h & 0xffffff) / 16777216.0f;
}
static inline float hash3(int x, int y, int s) { return hash2(x * 31 + s * 7919, y * 17 - s * 104729); }
static float vnoise(float x, float y) {
    int ix = (int)floorf(x), iy = (int)floorf(y);
    float fx = x - ix, fy = y - iy;
    fx = fx * fx * (3 - 2 * fx); fy = fy * fy * (3 - 2 * fy);
    float a = hash2(ix, iy), b = hash2(ix + 1, iy), c = hash2(ix, iy + 1), d = hash2(ix + 1, iy + 1);
    return mixf(mixf(a, b, fx), mixf(c, d, fx), fy);
}
static float fbm(float x, float y) { return 0.65f * vnoise(x, y) + 0.35f * vnoise(x * 2.1f + 5.2f, y * 2.1f - 1.3f); }

// ---------------- hex lattice ----------------
#define HW 3.4641016f
#define HS3 1.7320508f
static inline void hexcell(float x, float z, float *cx, float *cz) {
    float ax = roundf(x / HW) * HW, az = roundf(z / 2.0f) * 2.0f;
    float bx = floorf(x / HW) * HW + HS3, bz = floorf(z / 2.0f) * 2.0f + 1.0f;
    float da = (x - ax) * (x - ax) + (z - az) * (z - az);
    float db = (x - bx) * (x - bx) + (z - bz) * (z - bz);
    if (da < db) { *cx = ax; *cz = az; } else { *cx = bx; *cz = bz; }
}
static inline void cellid(float cx, float cz, int *ix, int *iz) { *ix = (int)lroundf(cx / HS3); *iz = (int)lroundf(cz); }

#define K_PLAIN 0
#define K_HERO 1
#define K_RUNE 2
#define K_NUM 3

static int hero_hole = 0;   // static pass: the hero's cell is an empty hole
static float cell_top(int ix, int iz, float cx, float cz) {
    if (ix == 0 && iz == 0) return hero_hole ? BOTTOM + 0.2f : RING_TOP;
    if (cx * cx + cz * cz < 4.6f) return RING_TOP;      // flat ring around the hero
    float r = hash2(ix, iz);
    float n = fbm(cx * 0.13f + 3.1f, cz * 0.13f - 1.7f);
    float lv = floorf(n * 3.0f + (r - 0.5f) * 1.5f - 0.4f);
    lv = clampf(lv, 0, 2);
    return lv * 0.42f - 0.42f;
}
static int cell_kind(int ix, int iz, float cx, float cz) {
    if (ix == 0 && iz == 0) return K_HERO;
    if (cx * cx + cz * cz < 4.6f) return K_PLAIN;
    float r = hash3(ix, iz, 3);
    if (r < 0.042f) return K_RUNE;
    if (r < 0.060f) return K_NUM;
    return K_PLAIN;
}

// ---------------- SDF ----------------
// 2D hexagon with flat edges at y = +-r (iq), then rounded corners, then a rounded extrusion
static inline float sdHex2(float px, float py, float r) {
    const float kx = -0.8660254f, ky = 0.5f, kz = 0.57735027f;
    px = fabsf(px); py = fabsf(py);
    float d = 2.0f * fminf(kx * px + ky * py, 0.0f);
    px -= d * kx; py -= d * ky;
    px -= clampf(px, -kz * r, kz * r);
    py -= r;
    return sqrtf(px * px + py * py) * (py < 0 ? -1.0f : 1.0f);
}
static inline float sdRoundHex2(float px, float py, float r, float rc) { return sdHex2(px, py, r - rc) - rc; }
static inline float sdExtrudeRound(float d2, float py, float hh, float re) {
    float wx = d2 + re, wy = fabsf(py) - hh + re;
    float mx = fmaxf(wx, 0), my = fmaxf(wy, 0);
    return fminf(fmaxf(wx, wy), 0.f) + sqrtf(mx * mx + my * my) - re;
}
static inline float sd_cell(v3 p, float cx, float cz, float top) {
    float yc = 0.5f * (top + BOTTOM), hh = 0.5f * (top - BOTTOM);
    return sdExtrudeRound(sdRoundHex2(p.x - cx, p.z - cz, 1.0f - GAP, RC), p.y - yc, hh, RE);
}
static const float NBX[6] = {0, 0, HS3, HS3, -HS3, -HS3};
static const float NBZ[6] = {2, -2, 1, -1, 1, -1};
static float sd_full(v3 p, int skip_hero) {
    float cx, cz; hexcell(p.x, p.z, &cx, &cz);
    float d = 1e9f;
    for (int k = -1; k < 6; k++) {
        float x = cx + (k < 0 ? 0 : NBX[k]), z = cz + (k < 0 ? 0 : NBZ[k]);
        int ix, iz; cellid(x, z, &ix, &iz);
        if (skip_hero && ix == 0 && iz == 0) continue;
        float dd = sd_cell(p, x, z, cell_top(ix, iz, x, z));
        if (dd < d) d = dd;
    }
    return d;
}

// the hero: dark cap on a frosted glass body, top at height h
static inline float sd_hero_cap(v3 p, float h) {
    return sdExtrudeRound(sdRoundHex2(p.x, p.z, 0.97f, RC), p.y - (h - CAP_T * 0.5f), CAP_T * 0.5f, 0.035f);
}
static inline float sd_hero_body(v3 p, float h) {
    float btop = h - CAP_T + 0.002f;
    float yc = 0.5f * (btop + BOTTOM), hh = 0.5f * (btop - BOTTOM);
    return sdExtrudeRound(sdRoundHex2(p.x, p.z, 0.905f, 0.13f), p.y - yc, hh, 0.012f);
}
static inline float sd_hero(v3 p, float h) { return fminf(sd_hero_cap(p, h), sd_hero_body(p, h)); }

static inline float cell_exit(float qx, float qz, float dx, float dz) {
    static const float nx[6] = {0, 0, 0.8660254f, 0.8660254f, -0.8660254f, -0.8660254f};
    static const float nz[6] = {1, -1, 0.5f, -0.5f, 0.5f, -0.5f};
    float t = 1e9f;
    for (int k = 0; k < 6; k++) {
        float den = dx * nx[k] + dz * nz[k];
        if (den > 1e-6f) {
            float tt = (1.0f - (qx * nx[k] + qz * nz[k])) / den;
            if (tt < t) t = tt;
        }
    }
    return fmaxf(t, 0.0f);
}

typedef struct { int hit; float t; v3 p; float cx, cz, top; int ix, iz; } Hit;

static Hit march(v3 ro, v3 rd) {
    Hit h; h.hit = 0; h.t = 1e9f;
    if (rd.y >= 0) return h;
    float t = (ro.y - YMAX_STATIC) / (-rd.y);
    if (t < 0) t = 0;
    float tmax = t + 90.0f;
    for (int i = 0; i < 900 && t < tmax; i++) {
        v3 p = add(ro, mul(rd, t));
        float cx, cz; hexcell(p.x, p.z, &cx, &cz);
        int ix, iz; cellid(cx, cz, &ix, &iz);
        float top = cell_top(ix, iz, cx, cz);
        float d = sd_cell(p, cx, cz, top);
        if (d < 6e-5f + 1.5e-4f * t) {
            h.hit = 1; h.t = t; h.p = p; h.cx = cx; h.cz = cz; h.top = top; h.ix = ix; h.iz = iz;
            return h;
        }
        float te = cell_exit(p.x - cx, p.z - cz, rd.x, rd.z);
        t += fminf(d, te + 1.5e-3f);
    }
    return h;
}

static v3 cell_normal(v3 p, float cx, float cz, float top) {
    const float e = 4e-4f;
    float dx = sd_cell(V(p.x + e, p.y, p.z), cx, cz, top) - sd_cell(V(p.x - e, p.y, p.z), cx, cz, top);
    float dy = sd_cell(V(p.x, p.y + e, p.z), cx, cz, top) - sd_cell(V(p.x, p.y - e, p.z), cx, cz, top);
    float dz = sd_cell(V(p.x, p.y, p.z + e), cx, cz, top) - sd_cell(V(p.x, p.y, p.z - e), cx, cz, top);
    return norm(V(dx, dy, dz));
}

static float softshadow(v3 ro, v3 rd, float mint, float maxt, float k, int skip_hero) {
    float res = 1.0f, t = mint;
    for (int i = 0; i < 56 && t < maxt; i++) {
        float h = sd_full(add(ro, mul(rd, t)), skip_hero);
        res = fminf(res, k * h / t);
        if (res < 0.002f) return 0.0f;
        t += clampf(h, 0.015f, 0.3f);
    }
    return clampf(res, 0, 1);
}
// ambient occlusion; hero_h > -90 adds the hero prism at that height (and drops the flush hero tile)
static float ambocc(v3 p, v3 n, float hero_h) {
    float occ = 0, sca = 1;
    for (int i = 1; i <= 5; i++) {
        float hr = 0.02f + 0.14f * i / 5.0f;
        v3 q = add(p, mul(n, hr));
        float d = hero_h > -90 ? fminf(sd_full(q, 1), sd_hero(q, hero_h)) : sd_full(q, 0);
        occ += (hr - d) * sca;
        sca *= 0.72f;
    }
    return clampf(1.0f - 2.4f * occ, 0, 1);
}

// ---------------- glyphs ----------------
typedef struct { float x1, y1, x2, y2; } Seg;
typedef struct { int n; Seg s[16]; } Glyph;
#define NRUNES 18
static Glyph runes[NRUNES];
#define NNUMS 8
static Glyph nums[NNUMS];
static void gseg(Glyph *g, float a, float b, float c, float d) { g->s[g->n].x1 = a; g->s[g->n].y1 = b; g->s[g->n].x2 = c; g->s[g->n].y2 = d; g->n++; }
static void gpoly(Glyph *g, const float *pts, int n) { for (int i = 0; i + 1 < n; i++) gseg(g, pts[2 * i], pts[2 * i + 1], pts[2 * i + 2], pts[2 * i + 3]); }
static void build_glyphs(void) {
    memset(runes, 0, sizeof runes);
    int k = 0; Glyph *g;
    g = &runes[k++]; gseg(g, -0.15f, -0.5f, -0.15f, 0.5f); gseg(g, -0.15f, 0.12f, 0.25f, 0.44f); gseg(g, -0.15f, -0.12f, 0.25f, 0.2f);
    g = &runes[k++]; { float p[] = {-0.22f, -0.5f, -0.22f, 0.5f, 0.24f, 0.12f, 0.24f, -0.5f}; gpoly(g, p, 4); }
    g = &runes[k++]; gseg(g, -0.18f, -0.5f, -0.18f, 0.5f); { float p[] = {-0.18f, 0.26f, 0.2f, 0.0f, -0.18f, -0.26f}; gpoly(g, p, 3); }
    g = &runes[k++]; gseg(g, -0.18f, -0.5f, -0.18f, 0.5f); gseg(g, -0.18f, 0.5f, 0.22f, 0.22f); gseg(g, -0.18f, 0.2f, 0.22f, -0.08f);
    g = &runes[k++]; gseg(g, -0.2f, -0.5f, -0.2f, 0.5f); { float p[] = {-0.2f, 0.5f, 0.2f, 0.25f, -0.2f, 0.0f, 0.22f, -0.5f}; gpoly(g, p, 4); }
    g = &runes[k++]; { float p[] = {0.16f, 0.32f, -0.16f, 0.0f, 0.16f, -0.32f}; gpoly(g, p, 3); }
    g = &runes[k++]; gseg(g, -0.3f, 0.5f, 0.3f, -0.5f); gseg(g, 0.3f, 0.5f, -0.3f, -0.5f);
    g = &runes[k++]; gseg(g, -0.15f, -0.5f, -0.15f, 0.5f); { float p[] = {-0.15f, 0.5f, 0.2f, 0.25f, -0.15f, 0.0f}; gpoly(g, p, 3); }
    g = &runes[k++]; gseg(g, -0.24f, -0.5f, -0.24f, 0.5f); gseg(g, 0.24f, -0.5f, 0.24f, 0.5f); gseg(g, -0.24f, 0.2f, 0.24f, -0.2f);
    g = &runes[k++]; gseg(g, 0, -0.5f, 0, 0.5f); gseg(g, -0.22f, 0.16f, 0.22f, -0.16f);
    g = &runes[k++]; gseg(g, 0, -0.5f, 0, 0.5f);
    g = &runes[k++]; { float p[] = {-0.06f, 0.46f, -0.32f, 0.2f, -0.06f, -0.06f}; gpoly(g, p, 3); } { float p[] = {0.06f, 0.06f, 0.32f, -0.2f, 0.06f, -0.46f}; gpoly(g, p, 3); }
    g = &runes[k++]; gseg(g, 0, -0.5f, 0, 0.5f); gseg(g, 0, 0.5f, 0.22f, 0.28f); gseg(g, 0, -0.5f, -0.22f, -0.28f);
    g = &runes[k++]; gseg(g, -0.2f, -0.5f, -0.2f, 0.5f); { float p[] = {-0.2f, 0.5f, 0.04f, 0.22f, 0.26f, 0.46f}; gpoly(g, p, 3); } { float p[] = {-0.2f, -0.5f, 0.04f, -0.22f, 0.26f, -0.46f}; gpoly(g, p, 3); }
    g = &runes[k++]; gseg(g, -0.2f, -0.5f, -0.2f, 0.5f); { float p[] = {-0.2f, 0.5f, 0.2f, 0.25f, -0.2f, 0.0f, 0.2f, -0.25f, -0.2f, -0.5f}; gpoly(g, p, 5); }
    g = &runes[k++]; gseg(g, -0.25f, -0.5f, -0.25f, 0.5f); gseg(g, 0.25f, -0.5f, 0.25f, 0.5f); { float p[] = {-0.25f, 0.5f, 0.0f, 0.2f, 0.25f, 0.5f}; gpoly(g, p, 3); }
    g = &runes[k++]; gseg(g, -0.25f, -0.5f, -0.25f, 0.5f); gseg(g, 0.25f, -0.5f, 0.25f, 0.5f); gseg(g, -0.25f, 0.5f, 0.25f, 0.06f); gseg(g, 0.25f, 0.5f, -0.25f, 0.06f);
    g = &runes[k++]; gseg(g, -0.3f, -0.5f, -0.3f, 0.5f); gseg(g, 0.3f, -0.5f, 0.3f, 0.5f); gseg(g, -0.3f, 0.5f, 0.3f, -0.5f); gseg(g, -0.3f, -0.5f, 0.3f, 0.5f);
    const char *ns[NNUMS] = {"I", "IV", "VII", "IX", "XII", "XIV", "III", "XX"};
    for (int i = 0; i < NNUMS; i++) {
        g = &nums[i]; g->n = 0;
        int L = (int)strlen(ns[i]);
        float adv = 0.34f, total = 0;
        for (int c = 0; c < L; c++) total += (ns[i][c] == 'I') ? 0.16f : adv;
        float x = -total / 2, h = 0.34f;
        for (int c = 0; c < L; c++) {
            char ch = ns[i][c];
            if (ch == 'I') { gseg(g, x + 0.08f, -h, x + 0.08f, h); x += 0.16f; }
            else if (ch == 'V') { gseg(g, x + 0.03f, h, x + adv / 2, -h); gseg(g, x + adv / 2, -h, x + adv - 0.03f, h); x += adv; }
            else { gseg(g, x + 0.03f, h, x + adv - 0.03f, -h); gseg(g, x + 0.03f, -h, x + adv - 0.03f, h); x += adv; }
        }
        gseg(g, -total / 2 - 0.02f, h + 0.13f, total / 2 + 0.02f, h + 0.13f);
        gseg(g, -total / 2 - 0.02f, -h - 0.13f, total / 2 + 0.02f, -h - 0.13f);
    }
}
static inline float segdist(float px, float py, const Seg *s) {
    float bx = s->x2 - s->x1, by = s->y2 - s->y1, ax = px - s->x1, ay = py - s->y1;
    float h = clampf((ax * bx + ay * by) / (bx * bx + by * by + 1e-9f), 0, 1);
    float dx = ax - bx * h, dy = ay - by * h;
    return sqrtf(dx * dx + dy * dy);
}
static float glyph_dist(const Glyph *g, float x, float y) {
    float d = 1e9f;
    for (int i = 0; i < g->n; i++) { float dd = segdist(x, y, &g->s[i]); if (dd < d) d = dd; }
    return d;
}
static float emblem_dist(float x, float y) {
    float r = sqrtf(x * x + y * y);
    float d = fabsf(r - 0.44f);
    d = fminf(d, fabsf(r - 0.19f));
    d = fminf(d, fmaxf(r - 0.05f, 0.0f));
    Seg t[4] = {{0, 0.24f, 0, 0.36f}, {0, -0.24f, 0, -0.36f}, {0.24f, 0, 0.36f, 0}, {-0.24f, 0, -0.36f, 0}};
    for (int i = 0; i < 4; i++) d = fminf(d, segdist(x, y, &t[i]));
    return d;
}

// ---------------- lighting ----------------
static inline float lobe(v3 r, v3 s, float rad, float soft) {
    float a = acosf(clampf(dot(r, s), -1, 1));
    return 1.0f - smooth(rad - soft, rad + soft, a);
}
static v3 sky(v3 d) {
    float t = smooth(-0.2f, 0.8f, d.y);
    return add(mul(V(0.006f, 0.009f, 0.013f), 1 - t), mul(V(0.022f, 0.032f, 0.044f), t));
}
// environment specular: three softboxes over a dark sky, widened by roughness
static v3 env_spec(v3 r, float rough) {
    v3 c = sky(r);
    float w = rough * 0.55f;
    const float r1 = 0.30f, r2 = 0.22f, r3 = 0.16f;
    float n1 = (r1 * r1) / ((r1 + w) * (r1 + w)), n2 = (r2 * r2) / ((r2 + w) * (r2 + w)), n3 = (r3 * r3) / ((r3 + w) * (r3 + w));
    c = add(c, mul(V(0.80f, 0.90f, 1.00f), 5.2f * n1 * lobe(r, S1, r1 + w * 0.5f, 0.05f + w)));
    c = add(c, mul(V(0.70f, 0.85f, 1.00f), 2.3f * n2 * lobe(r, S2, r2 + w * 0.5f, 0.05f + w)));
    c = add(c, mul(V(0.85f, 0.90f, 1.00f), 0.9f * n3 * lobe(r, S3, r3 + w * 0.5f, 0.04f + w)));
    return c;
}

// satin tile shading without the hero light (L0) and the hero light alone (L1)
static void shade_satin(v3 p, v3 n, v3 rd, float t, float ao, int top_face, float cvar, v3 *L0, v3 *L1, int want_l1, int skip_shadow) {
    v3 vv = mul(rd, -1);
    float nv = fmaxf(dot(n, vv), 0);
    v3 alb = top_face ? V(0.010f, 0.0135f, 0.017f) : V(0.0075f, 0.010f, 0.013f);
    alb = mul(alb, cvar);
    float rough = top_face ? 0.20f : 0.22f;
    float F = 0.04f + 0.96f * powf(1 - nv, 5) * (1 - rough * 0.6f);
    float sh = 1.0f;
    float nl1 = dot(n, S1);
    if (!skip_shadow) sh = nl1 > 0 ? softshadow(add(p, mul(n, 0.003f)), S1, 0.02f, 8.0f, 9.0f, 0) : 0;
    v3 c = V(0, 0, 0);
    // diffuse from the softboxes and the sky
    c = add(c, mul(vmul(alb, V(0.80f, 0.90f, 1.0f)), 0.42f * fmaxf(nl1, 0) * sh));
    c = add(c, mul(vmul(alb, V(0.7f, 0.85f, 1.0f)), 0.3f * fmaxf(dot(n, S2), 0) * ao));
    c = add(c, mul(vmul(alb, V(0.05f, 0.07f, 0.09f)), (0.5f + 0.5f * n.y) * ao * 1.3f));
    // specular reflection of the environment (the softboxes make the bevel highlights)
    v3 r = sub(rd, mul(n, 2 * dot(rd, n)));
    float so = clampf(0.25f + 0.75f * sh, 0, 1) * ao;
    c = add(c, mul(env_spec(r, rough), F * so));
    // fog into the dark
    float fogd = fmaxf(t - 14.0f, 0), f = 1.0f - expf(-fogd * 0.06f);
    v3 fogc = V(0.006f, 0.009f, 0.013f);
    *L0 = add(mul(c, 1 - f), mul(fogc, f));
    *L1 = V(0, 0, 0);
    if (want_l1) {
        v3 L = sub(heroL, p);
        float d = len(L); L = mul(L, 1.0f / d);
        float wrap = clampf((dot(n, L) + 0.3f) / 1.3f, 0, 1);
        float s2 = wrap > 0 ? softshadow(add(p, mul(n, 0.003f)), L, 0.02f, fmaxf(d - 1.05f, 0.05f), 6.0f, 1) : 0;
        float att = 1.0f / (1.0f + 0.5f * d * d);
        v3 g = V(1.0f, 0.62f, 0.24f);
        v3 h2 = norm(add(L, vv));
        float sp = powf(fmaxf(dot(n, h2), 0), 34.0f);
        v3 l1 = add(mul(vmul(alb, g), 30.0f * wrap * att * s2), mul(g, 3.2f * sp * att * s2 * (0.2f + 0.8f * F / 0.04f * 0.25f)));
        *L1 = mul(l1, 1 - f);
    }
}

// ---------------- per-sample data of the static pass ----------------
typedef struct {
    float depth;          // ray distance to the static surface (1e9 = miss)
    float l0[3], l1[3];
    float pos[3];
    float edge;           // 1 on the top bevel, 0 on flat faces
    float mask;           // rune/numeral glyph mask (0..1)
    float rtype;          // 0 none, 1 rune (ice), 2 numeral (gold)
    float cellS;          // scan coordinate of the cell centre
    float gap;            // seam light (0..1, before colour and strength)
} Sample;

// seam light: a dim light just below the lips of the gaps between tiles. It peaks right below the
// seam and fades with depth, so the wider holes where three tiles meet don't read as dots.
// ds: how far the point sits below the seam (negative above it, on step walls and bevels).
static inline float seam_light(float ds, float ny) {
    float I = ds >= 0 ? smooth(0.0f, 0.012f, ds) * expf(-ds / 0.10f) + 0.15f * smooth(0.0f, 0.004f, ds)
                      : 0.55f * expf(ds / 0.045f);
    return I * (ny > 0 ? 1.0f - 0.85f * ny : 1.0f);
}
static inline float top_for_seam(int ix, int iz, float cx, float cz) {
    return (ix == 0 && iz == 0) ? RING_TOP : cell_top(ix, iz, cx, cz);   // the hero counts as flush
}

static void eval_static(v3 rd, Sample *s) {
    Hit h = march(cam, rd);
    memset(s, 0, sizeof *s);
    if (!h.hit) {
        s->depth = 1e9f;
        v3 c = V(0.006f, 0.009f, 0.013f);
        s->l0[0] = c.x; s->l0[1] = c.y; s->l0[2] = c.z;
        return;
    }
    v3 p = h.p;
    v3 n = cell_normal(p, h.cx, h.cz, h.top);
    int kind = cell_kind(h.ix, h.iz, h.cx, h.cz);
    int top_face = n.y > 0.985f;
    float cv = 0.92f + 0.16f * hash3(h.ix, h.iz, 9);
    float ao = ambocc(p, n, -100);
    v3 L0, L1;
    shade_satin(p, n, rd, h.t, ao, top_face, cv, &L0, &L1, kind != K_HERO, 0);
    // static glyph emission (runes in ice, numerals in gold)
    float qx = p.x - h.cx, qz = p.z - h.cz;
    float gx = qx * axr_x + qz * axr_z, gy = qx * axu_x + qz * axu_z;
    if ((kind == K_RUNE || kind == K_NUM) && top_face) {
        float d, I;
        v3 col;
        if (kind == K_RUNE) {
            int gi = (int)(hash3(h.ix, h.iz, 5) * NRUNES) % NRUNES;
            d = glyph_dist(&runes[gi], gx / 0.62f, gy / 0.62f) * 0.62f;
            I = 0.22f + 0.6f * hash3(h.ix, h.iz, 6);
            col = V(0.22f, 0.86f, 1.0f);
        } else {
            int gi = (int)(hash3(h.ix, h.iz, 7) * NNUMS) % NNUMS;
            d = glyph_dist(&nums[gi], gx / 0.85f, gy / 0.85f) * 0.85f;
            I = 0.22f + 0.5f * hash3(h.ix, h.iz, 8);
            col = V(1.0f, 0.70f, 0.30f);
        }
        float m = 1.4f * smooth(0.0245f, 0.0145f, d) + 0.22f * expf(-d / 0.045f);   // same stroke width, crisper edge
        (void)col;
        L0 = mul(L0, 1.0f - 0.4f * smooth(0.0245f, 0.0145f, d));   // the engraving; the light is added per frame
        s->mask = m * I;
        s->rtype = kind == K_RUNE ? 1 : 2;
        s->cellS = h.cx * scanDx + h.cz * scanDz;
    }
    s->depth = h.t;
    s->l0[0] = L0.x; s->l0[1] = L0.y; s->l0[2] = L0.z;
    s->l1[0] = L1.x; s->l1[1] = L1.y; s->l1[2] = L1.z;
    s->pos[0] = p.x; s->pos[1] = p.y; s->pos[2] = p.z;
    s->edge = (n.y < 0.985f && n.y > 0.08f) ? smooth(0.985f, 0.55f, n.y) : 0.0f;
    if (!top_face) {
        // the neighbour across the gap decides the seam level
        float best = 1e9f, ntop = h.top;
        for (int k = 0; k < 6; k++) {
            float x = h.cx + NBX[k], z = h.cz + NBZ[k];
            float dd = sdRoundHex2(p.x - x, p.z - z, 1.0f - GAP, RC);
            if (dd < best) { best = dd; int ix, iz; cellid(x, z, &ix, &iz); ntop = top_for_seam(ix, iz, x, z); }
        }
        float seamY = fminf(top_for_seam(h.ix, h.iz, h.cx, h.cz), ntop);
        float fogd = fmaxf(h.t - 14.0f, 0);
        s->gap = seam_light(seamY - p.y, n.y) * expf(-fogd * 0.06f);   // a light inside the slot: no occlusion
    }
}

// ---------------- camera ----------------
static void setup_camera(void) {
    aspect = (float)W / H;
    focal = 1.0f / tanf(fovv / 2);
    v3 target = V(0, 0.45f, 0);
    cam = add(target, mul(V(sinf(yawv) * cosf(pitchv), sinf(pitchv), cosf(yawv) * cosf(pitchv)), distv));
    fwd = norm(sub(target, cam));
    rgt = norm(cross(fwd, V(0, 1, 0)));
    cup = cross(rgt, fwd);
    shx = (hxv * 2 - 1) * aspect;
    shy = 1 - hyv * 2;
    v3 back = norm(V(fwd.x, 0, fwd.z));
    S1 = norm(add(add(mul(back, 0.32f), mul(rgt, -0.78f)), V(0, 0.80f, 0)));
    S2 = norm(add(add(mul(back, 0.80f), mul(rgt, 0.55f)), V(0, 0.32f, 0)));
    S3 = norm(add(add(mul(back, -0.35f), mul(rgt, 0.30f)), V(0, 0.90f, 0)));
    float l = sqrtf(rgt.x * rgt.x + rgt.z * rgt.z); axr_x = rgt.x / l; axr_z = rgt.z / l;
    axu_x = back.x; axu_z = back.z;
    scanDx = back.x; scanDz = back.z;
    heroL = V(0, 0.32f, 0);
}
static inline v3 sample_dir(int x, int y, int sx, int sy) {
    float jx = (sx + 0.5f) / SQ, jy = (sy + 0.5f) / SQ;
    float u = ((x + jx) / W * 2 - 1) * aspect - shx;
    float v = (1 - (y + jy) / H * 2) - shy;
    return norm(add(add(mul(rgt, u), mul(cup, v)), mul(fwd, focal)));
}
// project a world point to pixel coordinates; returns ray distance or -1
static float project(v3 p, float *px, float *py) {
    v3 d = sub(p, cam);
    float z = dot(d, fwd);
    if (z <= 0.01f) return -1;
    float u = dot(d, rgt) / z * focal, v = dot(d, cup) / z * focal;
    *px = ((u + shx) / aspect + 1) * 0.5f * W;
    *py = (1 - (v + shy)) * 0.5f * H;
    return len(d);
}

// ---------------- files ----------------
typedef struct { int W, H, SPP; float yaw, pitch, dist, fov, hx, hy; int rx0, ry0, rx1, ry1; float s0, s1; } Meta;
static void wfile(const char *dir, const char *name, const void *buf, size_t n) {
    char path[1024]; snprintf(path, sizeof path, "%s/%s", dir, name);
    FILE *f = fopen(path, "wb"); if (!f) { perror(path); exit(1); }
    fwrite(buf, 1, n, f); fclose(f);
}
static void *rfile(const char *dir, const char *name, size_t n) {
    char path[1024]; snprintf(path, sizeof path, "%s/%s", dir, name);
    FILE *f = fopen(path, "rb"); if (!f) { perror(path); exit(1); }
    void *b = malloc(n); if (fread(b, 1, n, f) != n) { fprintf(stderr, "short read %s\n", path); exit(1); }
    fclose(f); return b;
}

// ---------------- static pass ----------------
static int run_static(int argc, char **argv) {
    if (argc < 12) { fprintf(stderr, "static W H SPP yaw pitch dist fov hx hy DIR\n"); return 1; }
    Meta m;
    W = m.W = atoi(argv[2]); H = m.H = atoi(argv[3]); SPP = m.SPP = atoi(argv[4]);
    SQ = (int)roundf(sqrtf((float)SPP)); SPP = m.SPP = SQ * SQ;
    m.yaw = atof(argv[5]); m.pitch = atof(argv[6]); m.dist = atof(argv[7]); m.fov = atof(argv[8]); m.hx = atof(argv[9]); m.hy = atof(argv[10]);
    const char *dir = argv[11];
    yawv = m.yaw * 3.14159265f / 180; pitchv = m.pitch * 3.14159265f / 180; distv = m.dist; fovv = m.fov * 3.14159265f / 180; hxv = m.hx; hyv = m.hy;
    setup_camera();
    hero_hole = 1;
    // screen box of the hero column at every height, plus the embers above it
    float x0 = 1e9, y0 = 1e9, x1 = -1e9, y1 = -1e9;
    for (int a = 0; a < 24; a++) for (int yy = 0; yy < 2; yy++) {
        float ang = a * 6.2831853f / 24, px, py;
        v3 q = V(1.1f * cosf(ang), yy ? YMAX_HERO + 0.05f : RING_TOP - 0.3f, 1.1f * sinf(ang));
        if (project(q, &px, &py) > 0) { x0 = fminf(x0, px); x1 = fmaxf(x1, px); y0 = fminf(y0, py); y1 = fmaxf(y1, py); }
    }
    int marg = (int)(0.012f * W) + 4;
    m.rx0 = (int)clampf(x0 - marg, 0, W); m.rx1 = (int)clampf(x1 + marg, 0, W);
    m.ry0 = (int)clampf(y0 - marg, 0, H); m.ry1 = (int)clampf(y1 + marg, 0, H);
    int RW = m.rx1 - m.rx0, RH = m.ry1 - m.ry0;
    fprintf(stderr, "ROI %d,%d - %d,%d (%dx%d)\n", m.rx0, m.ry0, m.rx1, m.ry1, RW, RH);

    float *L0 = calloc((size_t)W * H * 3, 4), *L1 = calloc((size_t)W * H * 3, 4);
    float *AUX = calloc((size_t)W * H * 10, 4);   // depth, x, y, z, edge, mask, rtype, cellS, gap, (spare)
    Sample *ROI = calloc((size_t)RW * RH * SPP, sizeof(Sample));
    float smin = 1e9, smax = -1e9;
    #pragma omp parallel for schedule(dynamic, 2) reduction(min:smin) reduction(max:smax)
    for (int y = 0; y < H; y++) {
        for (int x = 0; x < W; x++) {
            int inroi = x >= m.rx0 && x < m.rx1 && y >= m.ry0 && y < m.ry1;
            float a0[3] = {0}, a1[3] = {0}, edge = 0, mask = 0, gap = 0;
            Sample ss[16];
            for (int sy = 0; sy < SQ; sy++) for (int sx = 0; sx < SQ; sx++) {
                Sample *s = &ss[sy * SQ + sx];
                eval_static(sample_dir(x, y, sx, sy), s);
                for (int c = 0; c < 3; c++) { a0[c] += s->l0[c]; a1[c] += s->l1[c]; }
                edge += s->edge; mask += s->mask; gap += s->gap;
                if (inroi) ROI[((size_t)(y - m.ry0) * RW + (x - m.rx0)) * SPP + sy * SQ + sx] = *s;
            }
            Sample best = ss[(SQ / 2) * SQ + SQ / 2];
            if (best.depth > 1e8f) for (int k = 0; k < SPP; k++) if (ss[k].depth < 1e8f) { best = ss[k]; break; }
            for (int k = 0; k < SPP; k++) if (ss[k].rtype > 0) { best.rtype = ss[k].rtype; best.cellS = ss[k].cellS; }
            size_t i = (size_t)y * W + x;
            for (int c = 0; c < 3; c++) { L0[i * 3 + c] = a0[c] / SPP; L1[i * 3 + c] = a1[c] / SPP; }
            float *a = AUX + i * 10;
            a[0] = best.depth; a[1] = best.pos[0]; a[2] = best.pos[1]; a[3] = best.pos[2];
            a[4] = edge / SPP; a[5] = mask / SPP; a[6] = best.rtype; a[7] = best.cellS; a[8] = gap / SPP;
            if (best.depth < 1e8f) { float sc = best.pos[0] * scanDx + best.pos[2] * scanDz; if (sc < smin) smin = sc; if (sc > smax) smax = sc; }
        }
    }
    m.s0 = smin; m.s1 = smax;
    fprintf(stderr, "scan range %.2f .. %.2f\n", smin, smax);
    wfile(dir, "L0.bin", L0, (size_t)W * H * 12);
    wfile(dir, "L1.bin", L1, (size_t)W * H * 12);
    wfile(dir, "AUX.bin", AUX, (size_t)W * H * 40);
    wfile(dir, "ROI.bin", ROI, (size_t)RW * RH * SPP * sizeof(Sample));
    wfile(dir, "meta.bin", &m, sizeof m);
    return 0;
}

// ---------------- timeline (18 s loop) ----------------
#define LOOP 18.0f
static inline float easeOutCubic(float x) { x = clampf(x, 0, 1); return 1 - powf(1 - x, 3); }
static inline float easeInOut(float x) { x = clampf(x, 0, 1); return x < 0.5f ? 4 * x * x * x : 1 - powf(-2 * x + 2, 3) / 2; }
typedef struct { float h, k, glow, emb, ice, trace, traceFade, scanS, scanOn, trail, tHit; float trPhi, trSpan, trH[4]; } State;
static inline float easeOutBack(float x, float o) { x = clampf(x, 0, 1); float a = x - 1; return 1 + (o + 1) * a * a * a + o * a * a; }
// The story of one loop: dark -> one scan sweeps the field -> the crosshair locks on as the beam
// passes over it -> the glass lights up -> the hexagon pops up, hovers, sinks back -> the light
// goes out -> dark again. Every channel is zero at the loop's start and end, so the loop is seamless.
#define T_SCAN 0.6f     // the scan starts
#define SCAN_DUR 1.9f
#define T_RISE 3.0f     // after the scan and most of its trail
#define RISE_DUR 1.6f
#define T_SINK 12.4f
#define SINK_DUR 2.2f
#define T_OFF 14.5f     // the glass light starts to go out as the hexagon lands
static float scan_s(float u, const Meta *m) { return m->s0 - 0.6f + (m->s1 - m->s0 + 1.2f) * easeInOut(u); }
static State state_at(float T, const Meta *m) {
    State s;
    T = fmodf(T, LOOP); if (T < 0) T += LOOP;
    // when the scan line crosses the hero (scanS = 0 at the origin)
    float lo = 0, hi = 1;
    for (int i = 0; i < 30; i++) { float mid = 0.5f * (lo + hi); if (scan_s(mid, m) < 0) lo = mid; else hi = mid; }
    float tHit = T_SCAN + 0.5f * (lo + hi) * SCAN_DUR;
    s.tHit = tHit;
    // height: flush, pop up with a slight overshoot, hover, sink
    float up;
    if (T < T_RISE) up = 0;
    else if (T < T_RISE + RISE_DUR) up = easeOutBack((T - T_RISE) / RISE_DUR, 0.8f);
    else if (T < T_SINK) up = 1;
    else if (T < T_SINK + SINK_DUR) up = 1 - easeInOut((T - T_SINK) / SINK_DUR);
    else up = 0;
    float hold0 = T_RISE + RISE_DUR, hold1 = T_SINK;
    float bob = 0.022f * sinf(6.2831853f * (T - hold0) / 5.5f) * smooth(hold0, hold0 + 1.0f, T) * (1 - smooth(hold1 - 1.0f, hold1, T));
    s.h = RING_TOP + (HERO_UP - RING_TOP) * up + bob;
    // the crosshair: off until the beam reaches it, a neon flicker on, an ice flash settling to gold
    float dt = T - tHit, emb = 0;
    if (dt >= 0) {
        float flick = dt < 0.09f ? 1.0f : dt < 0.17f ? 0.2f : dt < 0.25f ? 1.0f : dt < 0.30f ? 0.45f : 1.0f;
        emb = smooth(0.0f, 0.05f, dt) * flick * (1.0f + 0.7f * expf(-dt / 0.35f));
    }
    emb *= 1 - smooth(T_OFF + 0.5f, T_OFF + 1.6f, T);   // goes out last, after the glass
    s.emb = emb;
    s.ice = dt >= 0 ? expf(-dt / 0.45f) : 0;
    // the outline traces round the cap once the crosshair is lit, and fades as the hexagon rises
    s.trace = clampf((T - (tHit + 0.3f)) / 0.7f, 0, 1);
    s.traceFade = smooth(tHit + 0.25f, tHit + 0.4f, T) * (1 - smooth(T_RISE + 0.8f, T_RISE + 1.8f, T));
    // the glass light: on after the lock-on, breathing while it hovers, out after it lands
    float breathe = 1.0f + 0.07f * sinf(6.2831853f * (T - hold0) / 4.5f) * smooth(hold0, hold0 + 1.4f, T) * (1 - smooth(hold1 - 1.6f, hold1, T));
    s.glow = smooth(tHit + 0.5f, tHit + 1.3f, T) * (1 - smooth(T_OFF, T_OFF + 1.0f, T)) * breathe;
    // light on the neighbours: a little leaks from the gap while flush, all of it once risen
    s.k = s.glow * (0.05f + 0.95f * powf(fmaxf(up, 0), 1.25f));
    // scan: one sweep away from the camera, then its trail fades within a second
    float u = (T - T_SCAN) / SCAN_DUR;
    s.scanS = scan_s(u, m);
    s.scanOn = (u > 0 && u < 1) ? smooth(0.0f, 0.06f, u) * (1 - smooth(0.92f, 1.0f, u)) : 0;
    s.trail = (u > 0) ? (1 - smooth(T_SCAN + SCAN_DUR, T_SCAN + SCAN_DUR + 1.0f, T)) * smooth(0.0f, 0.05f, u) : 0;
    return s;
}

// seam light colour and strength (a dim ice underglow, always on)
static v3 SEAM_COL = {0.30f, 0.78f, 1.0f};
static float SEAM_K = 0.055f;
// runes and numerals: dark until the scan line crosses their tile, then a neon flicker on;
// at the end they go out one by one, after the hexagon has landed
static float glyph_on(float cellS, float T, const Meta *m) {
    T = fmodf(T, LOOP); if (T < 0) T += LOOP;
    float lo = 0, hi = 1;
    for (int i = 0; i < 22; i++) { float mid = 0.5f * (lo + hi); if (scan_s(mid, m) < cellS) lo = mid; else hi = mid; }
    float tp = T_SCAN + 0.5f * (lo + hi) * SCAN_DUR;
    float dt = T - tp;
    if (dt < 0) return 0;
    float flick = dt < 0.07f ? 1.0f : dt < 0.13f ? 0.15f : dt < 0.19f ? 1.0f : dt < 0.24f ? 0.5f : 1.0f;
    float on = smooth(0.0f, 0.03f, dt) * flick;
    uint32_t hb = (uint32_t)(int32_t)lroundf(cellS * 997.0f) * 2654435761u; hb ^= hb >> 13; hb *= 2246822519u; hb ^= hb >> 16;
    float tOff = T_OFF + 0.2f + 1.5f * ((hb & 1023) / 1023.0f);
    if (T > tOff - 0.26f && T < tOff - 0.18f) on *= 0.35f;              // one stutter before it dies
    return on * (1 - smooth(tOff, tOff + 0.3f, T));
}
static inline v3 glyph_light(float mask, float rtype, float cellS, float T, const Meta *m) {
    if (rtype <= 0 || mask <= 0) return V(0, 0, 0);
    v3 col = rtype < 1.5f ? V(0.22f, 0.86f, 1.0f) : V(1.0f, 0.70f, 0.30f);
    return mul(col, mask * glyph_on(cellS, T, m));
}

// scan line, trail on bevels, and the rune flare for one surface point
static v3 scan_fx(float px, float pz, float edge, float mask, float rtype, float cellS, const State *st) {
    v3 c = V(0, 0, 0);
    if (st->trail <= 0 && st->scanOn <= 0) return c;
    float d = px * scanDx + pz * scanDz - st->scanS;
    v3 ice = V(0.30f, 0.88f, 1.0f);
    float line = expf(-(d / 0.018f) * (d / 0.018f)) * 2.6f + expf(-fabsf(d) / 0.09f) * 0.35f;
    c = add(c, mul(ice, line * st->scanOn));
    if (d < 0) c = add(c, mul(ice, st->trail * expf(d / 0.7f) * (0.05f + 1.1f * edge)));
    if (rtype > 0 && st->scanS > cellS) {
        float f = expf(-(st->scanS - cellS) / 1.8f) * fmaxf(st->trail, st->scanOn);
        v3 rc = rtype < 1.5f ? V(0.22f, 0.86f, 1.0f) : V(1.0f, 0.70f, 0.30f);
        c = add(c, mul(rc, mask * f * 4.2f));
    }
    return c;
}

// the hero for one sample ray; returns 1 and colour/depth if the ray hits it before tmax
// The outline on the cap: a rounded hexagon. One light runs round it, starting at the point nearest
// the camera and going round the right side first, until it closes the loop. Its glow is measured as
// the distance to the lit part of the line, so the start is a soft round end like the rest of the line
// (an on/off test by angle cut the glow off there, like an invisible wall).
// Angles are measured on the cap in the screen-aligned frame (gx to the right, gy away from the camera).
#define TR_R 0.82f
#define TR_RC (RC * 0.8f)
#define TR_START (-1.5707963f)                            // the front, nearest the camera
static inline float tr_sd(float x, float z) { return sdRoundHex2(x, z, TR_R, TR_RC); }
static void tr_point(float phi, float *x, float *z) {     // the outline point at angle phi (screen-aligned frame)
    float c = cosf(phi), sn = sinf(phi);
    float dx = c * axr_x + sn * axu_x, dz = c * axr_z + sn * axu_z;
    float lo = 0.5f, hi = 1.1f;
    for (int i = 0; i < 32; i++) { float mid = 0.5f * (lo + hi); if (tr_sd(mid * dx, mid * dz) < 0) lo = mid; else hi = mid; }
    float r = 0.5f * (lo + hi); *x = r * dx; *z = r * dz;
}
static void trace_setup(State *st) {
    st->trPhi = TR_START;
    st->trSpan = st->trace * 6.2831853f;                  // how far round the light has run
    tr_point(TR_START + st->trSpan, &st->trH[0], &st->trH[1]);   // the head
    tr_point(TR_START, &st->trH[2], &st->trH[3]);                // the start
}
static inline float angdiff(float a, float b) { float d = fmodf(fabsf(a - b), 6.2831853f); return d > 3.14159265f ? 6.2831853f - d : d; }
// distance from (x,z) to the lit part of the line, and the head's flare there (long along the line)
static void tr_dist(float x, float z, const State *st, float *dl, float *head) {
    float hd = tr_sd(x, z);
    const float e = 1e-3f;
    float gx = tr_sd(x + e, z) - tr_sd(x - e, z), gz = tr_sd(x, z + e) - tr_sd(x, z - e);
    float gl = sqrtf(gx * gx + gz * gz) + 1e-9f; gx /= gl; gz /= gl;
    float qx = x - gx * hd, qz = z - gz * hd;             // nearest point on the outline
    float phq = atan2f(qx * axu_x + qz * axu_z, qx * axr_x + qz * axr_z);
    float a = fmodf(phq - st->trPhi + 4.0f * 6.2831853f, 6.2831853f);   // how far round from the start
    float dH = hypotf(x - st->trH[0], z - st->trH[1]), dS = hypotf(x - st->trH[2], z - st->trH[3]);
    *dl = (st->trSpan >= 6.2831853f || a <= st->trSpan) ? fabsf(hd) : fminf(dH, dS);
    float along = angdiff(phq, st->trPhi + st->trSpan) * 0.85f;
    *head = expf(-sqrtf((along / 0.08f) * (along / 0.08f) + (hd / 0.026f) * (hd / 0.026f)));
}

static int shade_hero(v3 rd, float tmax, const State *st, v3 *out, float *tout) {
    // ray against the hero column (radius 1, from below the floor to above the cap)
    float a = rd.x * rd.x + rd.z * rd.z, b = 2 * (cam.x * rd.x + cam.z * rd.z), c = cam.x * cam.x + cam.z * cam.z - 1.12f * 1.12f;
    float disc = b * b - 4 * a * c;
    if (disc < 0) return 0;
    float sq = sqrtf(disc), t0 = (-b - sq) / (2 * a), t1 = (-b + sq) / (2 * a);
    float ty = (cam.y - (st->h + 0.05f)) / (-rd.y);
    float t = fmaxf(fmaxf(t0, ty), 0), tend = fminf(t1, tmax + 0.01f);
    float h = st->h;
    int hit = 0;
    for (int i = 0; i < 120 && t < tend; i++) {
        float d = sd_hero(add(cam, mul(rd, t)), h);
        if (d < 5e-5f + 1.2e-4f * t) { hit = 1; break; }
        t += d;
    }
    if (!hit || t > tmax + 1e-3f) return 0;
    v3 p = add(cam, mul(rd, t));
    const float e = 4e-4f;
    v3 n = norm(V(sd_hero(V(p.x + e, p.y, p.z), h) - sd_hero(V(p.x - e, p.y, p.z), h),
                  sd_hero(V(p.x, p.y + e, p.z), h) - sd_hero(V(p.x, p.y - e, p.z), h),
                  sd_hero(V(p.x, p.y, p.z + e), h) - sd_hero(V(p.x, p.y, p.z - e), h)));
    int is_cap = sd_hero_cap(p, h) <= sd_hero_body(p, h) + 1e-4f;
    v3 col;
    v3 vv = mul(rd, -1);
    float gx = p.x * axr_x + p.z * axr_z, gy = p.x * axu_x + p.z * axu_z;
    if (is_cap) {
        float ao = ambocc(p, n, h);
        v3 L0, L1;
        shade_satin(p, n, rd, t, ao, n.y > 0.985f, 1.0f, &L0, &L1, 0, 1);
        col = L0;
        if (n.y > 0.985f) {
            // emblem and the outline trace on the top face
            float d = emblem_dist(gx / 0.92f, gy / 0.92f) * 0.92f;
            float line = smooth(0.0215f, 0.0135f, d), halo = expf(-d / 0.04f);
            v3 gold = V(1.0f, 0.76f, 0.38f);
            v3 eg = mixv(gold, V(0.55f, 0.95f, 1.0f), st->ice);
            col = add(mul(col, 1 - 0.5f * line), mul(eg, st->emb * (3.0f * line + 0.30f * halo) * (1 + 0.35f * st->k)));
        } else {
            // the bevel and the underside catch the glass light
            float under = clampf(-n.y * 0.5f + 0.5f, 0, 1) * smooth(h - 0.02f, h - CAP_T, p.y);
            col = add(col, mul(V(1.0f, 0.68f, 0.30f), st->glow * (0.15f + 1.6f * under)));
        }
        if (st->traceFade > 0) {
            // the outline stroke and its glow, on the top and, fading, over the bevel
            float dl, head;
            tr_dist(p.x, p.z, st, &dl, &head);
            float onTop = smooth(h - 0.07f, h - 0.01f, p.y);
            float headA = smooth(0.0f, 0.03f, st->trace) * (1.0f - smooth(0.88f, 1.0f, st->trace));
            float core = (n.y > 0.985f) ? 2.2f * smooth(0.0175f, 0.0095f, dl) : 0.0f;
            float glow = 0.24f * expf(-dl / 0.045f) + headA * 2.6f * head;
            col = add(col, mul(V(1.0f, 0.76f, 0.38f), st->traceFade * onTop * (core + glow)));
        }
    } else {
        // frosted glass with an inner light: bright core, darker frame, seams at the six corners
        float vy = clampf((p.y - RING_TOP) / fmaxf(h - CAP_T - RING_TOP, 0.05f), 0, 1);
        float ang = atan2f(p.z, p.x);
        float seg = fmodf(ang + 6.2831853f, 1.0471976f) / 1.0471976f;  // 0 at a corner, 0.5 mid-face
        float across = 1 - fabsf(seg - 0.5f) * 2;                                     // 1 mid-face, 0 at corners
        float seam = smooth(0.0f, 0.07f, across);
        float core = smooth(0.0f, 0.55f, across) * smooth(0.0f, 0.18f, vy) * smooth(1.0f, 0.78f, vy);
        float streak = 0.9f + 0.1f * vnoise(ang * 14.0f, 2.0f) + 0.05f * vnoise(ang * 50.0f, p.y * 3.0f);
        float face = 0.55f + 0.45f * fmaxf(dot(n, vv), 0);
        v3 rim = V(1.0f, 0.48f, 0.12f), hot = V(1.0f, 0.80f, 0.50f);
        float I = (0.35f + 2.4f * core) * face * streak * (0.25f + 0.75f * seam);
        v3 e = mixv(rim, hot, smooth(0.15f, 0.9f, core));
        float upf = clampf((h - RING_TOP) / (HERO_UP - RING_TOP), 0, 1);
        float lit = st->glow * (0.35f + 0.65f * smooth(0.0f, 0.2f, upf));   // only a hint leaks through the gaps while flush
        col = mul(e, I * lit * 0.85f);
        // tiny lights along the corner seams
        float mull = (1 - seam);
        col = add(mul(col, 1 - 0.55f * mull), mul(V(1.0f, 0.86f, 0.6f), mull * 0.35f * lit * smooth(0.05f, 0.3f, vy) * smooth(1.0f, 0.8f, vy)));
        // glassy reflection of the key softbox
        v3 r = sub(rd, mul(n, 2 * dot(rd, n)));
        float F = 0.04f + 0.96f * powf(1 - fmaxf(dot(n, vv), 0), 5);
        col = add(col, mul(env_spec(r, 0.08f), F * 0.8f));
    }
    // its sides catch the seam light like every other tile (the six neighbours sit at RING_TOP)
    if (!(is_cap && n.y > 0.985f)) col = add(col, mul(SEAM_COL, SEAM_K * seam_light(RING_TOP - p.y, n.y)));
    // the scan passes over the hero too
    col = add(col, scan_fx(p.x, p.z, is_cap ? (n.y < 0.985f && n.y > 0.08f ? 1.0f : 0.0f) : 0.0f, 0, 0, 0, st));
    *out = col; *tout = t;
    return 1;
}

// ---------------- post: bloom, tone map, vignette, dither ----------------
static void gauss_blur(float *img, int w, int h, float sigma) {
    int r = (int)ceilf(sigma * 3); if (r < 1) r = 1;
    float *k = malloc((2 * r + 1) * sizeof(float)), s = 0;
    for (int i = -r; i <= r; i++) { k[i + r] = expf(-(i * i) / (2 * sigma * sigma)); s += k[i + r]; }
    for (int i = 0; i < 2 * r + 1; i++) k[i] /= s;
    float *tmp = malloc((size_t)w * h * 3 * sizeof(float));
    #pragma omp parallel for
    for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) {
        float a[3] = {0};
        for (int i = -r; i <= r; i++) { int xx = x + i; xx = xx < 0 ? 0 : (xx >= w ? w - 1 : xx); for (int c = 0; c < 3; c++) a[c] += k[i + r] * img[((size_t)y * w + xx) * 3 + c]; }
        for (int c = 0; c < 3; c++) tmp[((size_t)y * w + x) * 3 + c] = a[c];
    }
    #pragma omp parallel for
    for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) {
        float a[3] = {0};
        for (int i = -r; i <= r; i++) { int yy = y + i; yy = yy < 0 ? 0 : (yy >= h ? h - 1 : yy); for (int c = 0; c < 3; c++) a[c] += k[i + r] * tmp[((size_t)yy * w + x) * 3 + c]; }
        for (int c = 0; c < 3; c++) img[((size_t)y * w + x) * 3 + c] = a[c];
    }
    free(tmp); free(k);
}
static inline float aces(float x) { const float a = 2.51f, b = 0.03f, c = 2.43f, d = 0.59f, e = 0.14f; return clampf((x * (a * x + b)) / (x * (c * x + d) + e), 0, 1); }
static inline float srgb(float x) { return x <= 0.0031308f ? 12.92f * x : 1.055f * powf(x, 1 / 2.4f) - 0.055f; }
static float BLOOM_T = 0.22f, BLOOM_W = 0.44f;   // tight and wide glow (was 0 and 0.62)
static void post(float *hdr, unsigned char *out) {
    int qw = W / 4, qh = H / 4;
    float *a = calloc((size_t)qw * qh * 3, 4), *b2 = calloc((size_t)qw * qh * 3, 4);
    #pragma omp parallel for
    for (int y = 0; y < qh; y++) for (int x = 0; x < qw; x++) for (int c = 0; c < 3; c++) {
        float s = 0;
        for (int j = 0; j < 4; j++) for (int i = 0; i < 4; i++) s += fmaxf(hdr[((size_t)(y * 4 + j) * W + x * 4 + i) * 3 + c] - 0.42f, 0);
        a[((size_t)y * qw + x) * 3 + c] = s / 16;
    }
    memcpy(b2, a, (size_t)qw * qh * 12);
    gauss_blur(a, qw, qh, qw / 170.0f);
    gauss_blur(b2, qw, qh, qw / 42.0f);
    // a tight glow at half size, so lights keep a crisp edge instead of only a wide haze
    int hw = W / 2, hh = H / 2;
    float *tg = calloc((size_t)hw * hh * 3, 4);
    #pragma omp parallel for
    for (int y = 0; y < hh; y++) for (int x = 0; x < hw; x++) for (int c = 0; c < 3; c++) {
        float s = 0;
        for (int j = 0; j < 2; j++) for (int i = 0; i < 2; i++) s += fmaxf(hdr[((size_t)(y * 2 + j) * W + x * 2 + i) * 3 + c] - 0.42f, 0);
        tg[((size_t)y * hw + x) * 3 + c] = s / 4;
    }
    gauss_blur(tg, hw, hh, hw / 1400.0f + 0.35f);
    float ar = (float)W / H;
    #pragma omp parallel for
    for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) {
        // bilinear sample of the bloom
        float fx = (x + 0.5f) / 4 - 0.5f, fy = (y + 0.5f) / 4 - 0.5f;
        int x0 = (int)floorf(fx), y0 = (int)floorf(fy); float tx = fx - x0, ty = fy - y0;
        int xa = x0 < 0 ? 0 : (x0 >= qw ? qw - 1 : x0), xb = x0 + 1 >= qw ? qw - 1 : (x0 + 1 < 0 ? 0 : x0 + 1);
        int ya = y0 < 0 ? 0 : (y0 >= qh ? qh - 1 : y0), yb = y0 + 1 >= qh ? qh - 1 : (y0 + 1 < 0 ? 0 : y0 + 1);
        float gxf = (x + 0.5f) / 2 - 0.5f, gyf = (y + 0.5f) / 2 - 0.5f;
        int gx0 = (int)floorf(gxf), gy0 = (int)floorf(gyf); float gtx = gxf - gx0, gty = gyf - gy0;
        int gxa = gx0 < 0 ? 0 : (gx0 >= hw ? hw - 1 : gx0), gxb = gx0 + 1 >= hw ? hw - 1 : (gx0 + 1 < 0 ? 0 : gx0 + 1);
        int gya = gy0 < 0 ? 0 : (gy0 >= hh ? hh - 1 : gy0), gyb = gy0 + 1 >= hh ? hh - 1 : (gy0 + 1 < 0 ? 0 : gy0 + 1);
        float nx = (x / (float)W - 0.55f) * ar * 0.9f, ny = y / (float)H - 0.48f;
        float vig = clampf(1.0f - 0.55f * powf(nx * nx + ny * ny, 1.1f), 0.25f, 1.0f);
        uint32_t hsh = (uint32_t)x * 2654435761u ^ (uint32_t)y * 2246822519u; hsh ^= hsh >> 15; hsh *= 2246822519u; hsh ^= hsh >> 13;
        float dith = ((hsh & 1023) / 1023.0f - 0.5f) * 0.9f;
        for (int c = 0; c < 3; c++) {
            #define BL(buf) ((buf[((size_t)ya * qw + xa) * 3 + c] * (1 - tx) + buf[((size_t)ya * qw + xb) * 3 + c] * tx) * (1 - ty) + (buf[((size_t)yb * qw + xa) * 3 + c] * (1 - tx) + buf[((size_t)yb * qw + xb) * 3 + c] * tx) * ty)
            float tgv = (tg[((size_t)gya * hw + gxa) * 3 + c] * (1 - gtx) + tg[((size_t)gya * hw + gxb) * 3 + c] * gtx) * (1 - gty)
                      + (tg[((size_t)gyb * hw + gxa) * 3 + c] * (1 - gtx) + tg[((size_t)gyb * hw + gxb) * 3 + c] * gtx) * gty;
            float v = hdr[((size_t)y * W + x) * 3 + c] + BLOOM_T * tgv + BLOOM_W * (0.55f * BL(a) + 0.45f * BL(b2));
            v = aces(v * 0.95f) * vig;
            float o = srgb(v) * 255.0f + dith;
            out[((size_t)y * W + x) * 3 + c] = (unsigned char)clampf(o + 0.5f, 0, 255);
        }
    }
    free(a); free(b2); free(tg);
}

// ---------------- frame pass ----------------
static int run_frames(int argc, char **argv) {
    if (argc < 6) { fprintf(stderr, "frames DIR fps t0 nframes [ppm]\n"); return 1; }
    const char *dir = argv[2];
    float fps = atof(argv[3]), t0 = atof(argv[4]);
    int nfr = atoi(argv[5]);
    const char *ppm = argc > 6 ? argv[6] : NULL;
    Meta *m = rfile(dir, "meta.bin", sizeof(Meta));
    if (getenv("SEAM_K")) SEAM_K = atof(getenv("SEAM_K"));                 // for tuning only
    if (getenv("SEAM_GOLD")) SEAM_COL = V(1.0f, 0.66f, 0.30f);
    if (getenv("BLOOM_T")) BLOOM_T = atof(getenv("BLOOM_T"));               // for tuning only
    if (getenv("BLOOM_W")) BLOOM_W = atof(getenv("BLOOM_W"));
    W = m->W; H = m->H; SPP = m->SPP; SQ = (int)roundf(sqrtf((float)SPP));
    yawv = m->yaw * 3.14159265f / 180; pitchv = m->pitch * 3.14159265f / 180; distv = m->dist; fovv = m->fov * 3.14159265f / 180; hxv = m->hx; hyv = m->hy;
    setup_camera();
    hero_hole = 1;
    int RW = m->rx1 - m->rx0, RH = m->ry1 - m->ry0;
    float *L0 = rfile(dir, "L0.bin", (size_t)W * H * 12), *L1 = rfile(dir, "L1.bin", (size_t)W * H * 12);
    float *AUX = rfile(dir, "AUX.bin", (size_t)W * H * 40);
    Sample *ROI = rfile(dir, "ROI.bin", (size_t)RW * RH * SPP * sizeof(Sample));
    float *hdr = malloc((size_t)W * H * 12), *depth = malloc((size_t)W * H * 4);
    unsigned char *out = malloc((size_t)W * H * 3);
    for (int fi = 0; fi < nfr; fi++) {
        float T = t0 + fi / fps;
        State st = state_at(T, m);
        trace_setup(&st);
        #pragma omp parallel for schedule(dynamic, 4)
        for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) {
            size_t i = (size_t)y * W + x;
            float *a = AUX + i * 10;
            int inroi = x >= m->rx0 && x < m->rx1 && y >= m->ry0 && y < m->ry1;
            v3 col;
            float dep = a[0];
            if (!inroi) {
                col = add(V(L0[i * 3], L0[i * 3 + 1], L0[i * 3 + 2]), mul(V(L1[i * 3], L1[i * 3 + 1], L1[i * 3 + 2]), st.k));
                col = add(col, mul(SEAM_COL, SEAM_K * a[8]));
                if (a[0] < 1e8f) col = add(add(col, glyph_light(a[5], a[6], a[7], T, m)), scan_fx(a[1], a[3], a[4], a[5], a[6], a[7], &st));
            } else {
                col = V(0, 0, 0);
                float dmin = 1e9f;
                for (int sy = 0; sy < SQ; sy++) for (int sx = 0; sx < SQ; sx++) {
                    Sample *s = &ROI[((size_t)(y - m->ry0) * RW + (x - m->rx0)) * SPP + sy * SQ + sx];
                    v3 hc; float th;
                    if (shade_hero(sample_dir(x, y, sx, sy), s->depth, &st, &hc, &th)) {
                        col = add(col, hc); if (th < dmin) dmin = th;
                    } else {
                        v3 c = add(V(s->l0[0], s->l0[1], s->l0[2]), mul(V(s->l1[0], s->l1[1], s->l1[2]), st.k));
                        c = add(c, mul(SEAM_COL, SEAM_K * s->gap));
                        if (s->depth < 1e8f) c = add(add(c, glyph_light(s->mask, s->rtype, s->cellS, T, m)), scan_fx(s->pos[0], s->pos[2], s->edge, s->mask, s->rtype, s->cellS, &st));
                        col = add(col, c); if (s->depth < dmin) dmin = s->depth;
                    }
                }
                col = mul(col, 1.0f / SPP);
                dep = dmin;
            }
            hdr[i * 3] = col.x; hdr[i * 3 + 1] = col.y; hdr[i * 3 + 2] = col.z;
            depth[i] = dep;
        }
        // embers: emitted around the cap rim while the hero glows, rising and fading
        const float P = 0.12f, LIFE = 2.8f;
        int jn = (int)floorf((T - LIFE) / P), jx = (int)floorf(T / P);
        float spr = 1.15f * W / 1920.0f;
        for (int j = jn; j <= jx; j++) {
            float tb = j * P, tau = T - tb;
            if (tau < 0 || tau >= LIFE) continue;
            int jj = ((j % 150) + 150) % 150;
            State sb = state_at(tb, m);
            if (sb.k < 0.02f) continue;
            float r1 = hash2(jj, 11), r2 = hash2(jj, 12), r3 = hash2(jj, 13), r4 = hash2(jj, 14);
            float ang = r1 * 6.2831853f + tau * (0.35f + 0.3f * r4);
            float rad = 0.95f + 0.18f * r2 + tau * 0.07f;
            v3 q = V(rad * cosf(ang), sb.h - 0.15f - 0.35f * r3 + tau * (0.42f + 0.3f * r2), rad * sinf(ang));
            float life = tau / LIFE;
            float br = smooth(0.0f, 0.12f, life) * powf(1 - life, 1.6f) * 3.2f * sb.k;
            v3 ec = r4 < 0.25f ? V(0.45f, 0.9f, 1.0f) : V(1.0f, 0.78f, 0.42f);
            float px, py; float td = project(q, &px, &py);
            if (td < 0) continue;
            int cx = (int)floorf(px), cy = (int)floorf(py);
            int wr = (int)ceilf(3.5f * spr) + 1;           // the whole soft dot, not a fixed 7x7 box
            for (int yy = cy - wr; yy <= cy + wr; yy++) for (int xx = cx - wr; xx <= cx + wr; xx++) {
                if (xx < 0 || yy < 0 || xx >= W || yy >= H) continue;
                size_t i = (size_t)yy * W + xx;
                if (td > depth[i] - 0.05f) continue;
                float dx = xx + 0.5f - px, dy = yy + 0.5f - py;
                float g = expf(-(dx * dx + dy * dy) / (2 * spr * spr)) * br;
                hdr[i * 3] += ec.x * g; hdr[i * 3 + 1] += ec.y * g; hdr[i * 3 + 2] += ec.z * g;
            }
        }
        post(hdr, out);
        if (ppm) {
            FILE *f = fopen(ppm, "wb"); fprintf(f, "P6\n%d %d\n255\n", W, H); fwrite(out, 1, (size_t)W * H * 3, f); fclose(f);
        } else {
            fwrite(out, 1, (size_t)W * H * 3, stdout); fflush(stdout);
        }
        if (fi % 24 == 0) fprintf(stderr, "frame %d/%d t=%.2f h=%.2f k=%.2f glow=%.2f emb=%.2f hit=%.2f\n", fi, nfr, T, st.h, st.k, st.glow, st.emb, st.tHit);
    }
    return 0;
}

int main(int argc, char **argv) {
    build_glyphs();
    if (argc > 1 && !strcmp(argv[1], "static")) return run_static(argc, argv);
    if (argc > 1 && !strcmp(argv[1], "frames")) return run_frames(argc, argv);
    fprintf(stderr, "usage: hexfield2 static ... | hexfield2 frames ...\n");
    return 1;
}
