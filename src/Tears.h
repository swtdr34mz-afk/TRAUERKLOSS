/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 swtdr34mz (TRAUERKLOSS) */
/* Living water over the rendered panel (no JUCE in here). The breath condenses on the cold wood: drops grow, become too heavy and run down between the knobs, and where they ran the wood is wiped dry.
 * At the lips of the reed a tear swells; when the player sobs or stops it falls, rolls over the table and into the heavy drop, which trembles.
 * A drop is a lens: what lies under it is read from the picture, bent; the light it gathers, the window and the candle in it are those of tools/design/tears.py. Always 1500 wide. */
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <vector>

namespace wet {
inline float clip(float x, float a, float b) { return x < a ? a : x > b ? b : x; }
inline float sm(float a, float b, float x) { const float t = clip((x - a) / (b - a), 0, 1); return t * t * (3 - 2 * t); }
inline float tone(float z) { z = std::max(z, 0.f); return std::pow(clip(z * (2.51f * z + .03f) / (z * (2.43f * z + .59f) + .14f), 0, 1), 1 / 2.2f); }
struct Dice { uint32_t s = 1234567; uint32_t next() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s; } float u() { return (float)(next() >> 8) / 16777216.f; } float un(float a, float b) { return a + (b - a) * u(); } };
/* a piece of the panel that the water covers, ARGB with the colours multiplied */
struct Layer { int x = 0, y = 0, w = 0, h = 0; std::vector<uint32_t> p; bool fresh = false, empty = true; void size(int X, int Y, int W, int H) { x = X; y = Y; w = W; h = H; p.assign((size_t)(W * H), 0); } };

class Water
{
public:
    static constexpr int W = 1500, H = 960, DRYTOP = 596;
    std::vector<uint8_t> plate, dry;        /* the panel, W x H x 3; the instrument without rain, W x (H - DRYTOP) x 3 */
    Layer kloss, rain, roll;
    struct Drop { float x, y, r, to, vy = 0, hold = 0, wob = 0; bool runs = false; int lane = 0; float heavy = 7; };
    std::vector<Drop> drops; struct Tear { float x, y, r, v; float phase; }; std::vector<Tear> rolling; float lip = 6.5f;
    int fell = 0;                           /* (for the tests) */
    bool busy() const { return !rolling.empty() || shake > .012f || glow > .01f || std::any_of(drops.begin(), drops.end(), [](const Drop &d) { return d.runs; }); }

    float gold = 54;                        /* how far the gold around a knob reaches */
    void start(const float *knobX, int nk, float cx, float cy, float radius)
    {
        cX = cx; cY = cy; R = radius; kloss.size((int)cx - 216, (int)cy - 212, 432, 424); rain.size(0, DRYTOP + 8, W, H - DRYTOP - 8); roll.size(886, (int)cy - 46, 176, 92); wiped.assign((size_t)(rain.w * rain.h), 0.f);
        lanes.clear(); lanes.push_back({ 20, 9.5f }); for (int i = 0; i + 1 < nk; i++) if (i % 4 != 3) lanes.push_back({ .5f * (knobX[i] + knobX[i + 1]), 6.1f }); lanes.push_back({ W - 20.f, 9.5f }); knobs.assign(knobX, knobX + nk);
        for (int i = 0; i < 26; i++) add(true); near.assign((size_t)(kloss.w * kloss.h), 0.f); for (int y = 0; y < kloss.h; y++) for (int x = 0; x < kloss.w; x++) near[(size_t)(y * kloss.w + x)] = std::hypot((float)(x + kloss.x) + .5f - cX, ((float)(y + kloss.y) + .5f - cY) / .985f) / R;
        paintRain(); paintRoll(); paintKloss();
    }
    /* breath 0 to 1, vib -1 to 1, sob: the lip gave way, ended: the line is over */
    void step(float dt, float breath, float vib, bool sob, bool ended)
    {
        clock += dt; dt = clip(dt, 0, .06f); glow += (breath - glow) * (1 - std::exp(-dt / (breath > glow ? .10f : .45f))); tremble += (vib * breath - tremble) * (1 - std::exp(-dt / .03f));
        /* the wood: more breath, more water */
        due += dt * (breath > .02f ? .5f + 3.4f * breath : 0); while (due > 1) { due -= 1; if (drops.size() < 90) add(false); }
        for (auto &d : drops) {
            if (!d.runs) { d.r += (d.to - d.r) * (1 - std::exp(-dt * (.25f + 1.1f * breath))); if (breath > .02f && d.lane >= 0) d.to += dt * (.25f + 1.5f * breath); if (d.lane >= 0 && d.r > d.heavy) { d.runs = true; d.vy = 8; } if (breath <= .02f || d.lane < 0) d.to = std::max(0.f, d.to - dt * (d.lane < 0 ? .10f : .01f)); continue; }
            /* it runs, stops at a grain of dust, gathers, runs on */
            if (d.hold > 0) { d.hold -= dt; d.vy *= std::exp(-dt * 9); } else { const float want = 60 + 22 * d.r; d.vy += (want - d.vy) * (1 - std::exp(-dt * 2.2f)); if (dice.u() < dt * .55f) d.hold = dice.un(.15f, 1.1f); }
            const float before = d.y; d.y += d.vy * dt * std::max(.35f, squash(d.y)); d.x += ((lanes[(size_t)d.lane].x + 2.2f * std::sin(d.y * .045f + d.wob)) - d.x) * (1 - std::exp(-dt * 6)); const float way = d.y - before; d.r = std::max(2.2f, d.r - way * .0045f);
            for (float y = before; y < d.y + .5f; y += 1.f) wipe(d.x, y, d.r * .86f);
            for (auto &e : drops) if (&e != &d && !e.runs && e.r > 0 && std::hypot(e.x - d.x, e.y - d.y) < d.r + e.r * .6f) { d.r = std::min(d.heavy * 1.35f, std::cbrt(d.r * d.r * d.r + e.r * e.r * e.r)); e.r = -1; d.hold = 0; }      /* it takes along what lies in its way */
            left += way; if (left > dice.un(14, 60)) { left = 0; if (dice.u() < .7f) born.push_back({ d.x + dice.un(-1.2f, 1.2f), d.y - d.r * 1.8f, dice.un(.8f, 1.9f), 0, 0, 0, 0, false, -1, 99 }); }
        }
        for (auto &d : born) { d.to = d.r; drops.push_back(d); } born.clear(); drops.erase(std::remove_if(drops.begin(), drops.end(), [](const Drop &d) { return d.y > H + 14 || d.r < .5f; }), drops.end());
        for (auto &m : wiped) if (m > 0) m = std::max(0.f, m - dt * .045f);
        /* the tear at the lips */
        lip += ((breath > .02f ? 13.f : 6.0f) - lip) * (1 - std::exp(-dt * (breath > .02f ? .16f + .34f * breath : .10f))); if ((sob && lip > 6.8f) || (ended && lip > 6.2f)) { rolling.push_back({ LIPX + 2, lipY(), lip * .92f, 20, dice.un(0, 6) }); lip = 2.4f; ++fell; }
        for (auto &t : rolling) { t.v += (230 - t.v) * (1 - std::exp(-dt * 2.6f)); t.x += t.v * dt; t.phase += t.v * dt * .10f; t.y += (cY + 1.5f * std::sin(t.phase) - t.y) * (1 - std::exp(-dt * 3)); if (t.x > cX - R + 3) { wave[turn] = { cX - R * .96f, cY, 0, clip(t.r / 11, .3f, 1.2f) }; turn = (turn + 1) % 3; shake = 1; t.r = -1; } }
        rolling.erase(std::remove_if(rolling.begin(), rolling.end(), [](const Tear &t) { return t.r < 0; }), rolling.end());
        shake = 0; for (auto &w : wave) { w.t += dt; w.a *= std::exp(-dt / .55f); if (w.a < .01f) w.a = 0; shake = std::max(shake, w.a); }
    }
    void paint() { paintRain(); paintRoll(); paintKloss(); }

private:
    struct Lane { float x, heavy; }; std::vector<Lane> lanes; std::vector<float> knobs, wiped, near, ox, oy; std::vector<Drop> born; Dice dice; float cX = 1215, cY = 322, R = 186, due = 0, left = 0, clock = 0, glow = 0, tremble = 0, shake = 0; struct Wave { float x = 0, y = 0, t = 0, a = 0; } wave[3]; int turn = 0;
    static constexpr float LIPX = 917, CYLY = 794, CYLR = 190;
    float lipY() const { return cY - 1; }
    /* the wood is round: what lies near its upper edge is seen from the side */
    static float squash(float y) { const float s = clip((y - CYLY) / CYLR, -.97f, .97f); return std::sqrt(1 - s * s); }
    void add(bool atStart)
    {
        const int l = (int)(dice.next() % lanes.size()); const auto &L = lanes[(size_t)l]; Drop d; const float wide = L.heavy > 8 ? 10.f : 4.f; d.x = L.x + dice.un(-wide, wide); d.y = dice.un(620, 676); d.lane = l; d.heavy = L.heavy * dice.un(.86f, 1.12f); d.wob = dice.un(0, 6.28f); d.r = atStart ? dice.un(1.5f, 4.6f) : .7f; d.to = atStart ? d.r : dice.un(2.5f, 5.f);
        if (atStart && dice.u() < .35f) { d.y = dice.un(850, 945); d.lane = -1; d.r = d.to = dice.un(1.2f, 3.2f); }
        for (auto &e : drops) if (std::hypot(e.x - d.x, e.y - d.y) < e.r + d.r + 2) { e.to += .9f; return; }      /* there is one already: it gets the water */
        drops.push_back(d);
    }
    void wipe(float x, float y, float r)
    {
        const int a = std::max(0, (int)(y - r - 1) - rain.y), b = std::min(rain.h - 1, (int)(y + r + 1) - rain.y), c = std::max(0, (int)(x - r - 1)), e = std::min(rain.w - 1, (int)(x + r + 1));
        for (int j = a; j <= b; j++) for (int i = c; i <= e; i++) { bool under = false; for (float k : knobs) under = under || std::hypot((float)i + .5f - k, (float)(j + rain.y) + .5f - 772) < gold; if (under) continue;      /* (the gold sheds the water) */
            const float q = std::hypot((float)i + .5f - x, (float)(j + rain.y) + .5f - y), v = 1 - sm(r * .35f, r + 1.2f, q); auto &m = wiped[(size_t)(j * rain.w + i)]; m = std::max(m, v); }
    }
    static void read(const std::vector<uint8_t> &im, int h, float x, float y, float *o)
    {
        x = clip(x - .5f, 0, W - 1.01f); y = clip(y - .5f, 0, (float)h - 1.01f); const int i = (int)x, j = (int)y; const float p = x - (float)i, q = y - (float)j; const uint8_t *a = &im[(size_t)((j * W + i) * 3)], *b = a + W * 3;
        for (int z = 0; z < 3; z++) o[z] = ((float)a[z] * (1 - p) + (float)a[z + 3] * p) * (1 - q) + ((float)b[z] * (1 - p) + (float)b[z + 3] * p) * q;
    }
    static void put(Layer &l, int x, int y, const float *c, float a)      /* laid over what is there */
    {
        auto &d = l.p[(size_t)(y * l.w + x)]; const float k = 1 - a; const uint32_t o = d; auto ch = [&](int s, float v) { return (uint32_t)clip((float)(o >> s & 255) * k + v * a + .5f, 0, 255); }; const uint32_t A = (uint32_t)clip((float)(o >> 24) * k + 255 * a + .5f, 0, 255);
        d = A << 24 | std::min(A, ch(16, c[0])) << 16 | std::min(A, ch(8, c[1])) << 8 | std::min(A, ch(0, c[2]));
    }
    /* one drop: sq = how flat it looks from here, tail = how far it is drawn out upwards (running down) or to the left (rolling) */
    void lens(Layer &l, float x, float y, float r, float sq, float tail, bool sideways, const std::vector<uint8_t> &im, int imTop, int imH)
    {
        const float rx = sideways ? r * (1 + tail * .5f) : r, ry = sideways ? r : r * sq; const int m = (int)(std::max(rx, ry * (1 + tail)) + 7), X0 = std::max(0, (int)x - m - l.x), X1 = std::min(l.w - 1, (int)x + m - l.x), Y0 = std::max(0, (int)y - m - l.y), Y1 = std::min(l.h - 1, (int)y + m - l.y);
        for (int j = Y0; j <= Y1; j++) for (int i = X0; i <= X1; i++) {
            const float px = (float)(i + l.x) + .5f - x, py = (float)(j + l.y) + .5f - y; float dx = px / rx, dy = py / ry; if (!sideways && dy < 0) { dy /= 1 + tail; dx *= 1 + .55f * tail * dy * dy; } if (sideways && dx < 0) { dx /= 1 + tail * .6f; dy *= 1 + .5f * tail * dx * dx; }
            const float q = std::sqrt(dx * dx + dy * dy), in = clip((1 - q) * std::min(rx, ry) + .5f, 0, 1), away = dx * .72f + dy * .69f;      /* away from the window, which is up at the left */
            if (in < 1) { const float s = .34f * (1 - sm(.85f, 1.65f, q)) * sm(-.6f, .8f, away); if (s > .01f) { const float black[3] = { 0, 0, 0 }; put(l, i, j, black, s); } }
            if (in <= 0) continue;
            float c[3]; const float bend = .30f + .42f * q * q; read(im, imH, x + px * (1 - bend), y - (float)imTop + py * (1 - bend), c);
            const float light = .74f + .16f * away + 1.15f * sm(.05f, .85f, away) * sm(.25f, .80f, q) * (1 - .55f * sm(.86f, 1, q)), rim = sm(.72f, 1, q), up = sm(.1f, .9f, -dy * .8f - dx * .4f);
            for (float &v : c) v = v * light * (1 - .34f * rim * (1 - up)) + 5;
            const float fres = rim * up; c[0] += 34 * fres; c[1] += 48 * fres; c[2] += 62 * fres;
            if (r > 2.2f) {      /* the window with its bars, the candle */
                const float wx = (dx + .40f) / .17f + .22f * (dy + .42f) / .2f, wy = (dy + .42f) / .23f; const float soft = clip(3.2f / r, .16f, .8f); float w = (1 - sm(1 - soft, 1 + soft, std::abs(wx))) * (1 - sm(1 - soft, 1 + soft, std::abs(wy))); if (r > 7) w *= 1 - .75f * (1 - sm(.06f, .20f, std::min(std::abs(wx), std::abs(wy)))); c[0] += 205 * w; c[1] += 220 * w; c[2] += 232 * w;
                const float fx = (dx - .52f) / .10f, fy = (dy - .40f) / .15f, f = std::exp(-(fx * fx + fy * fy)) * clip(r / 6, .3f, 1); c[0] += 210 * f; c[1] += 140 * f; c[2] += 60 * f; }
            else { const float w = std::exp(-((dx + .35f) * (dx + .35f) + (dy + .4f) * (dy + .4f)) * 9); c[0] += 90 * w; c[1] += 100 * w; c[2] += 108 * w; }
            for (float &v : c) v = std::min(v, 255.f); put(l, i, j, c, in);
        }
    }
    void paintRain()
    {
        std::fill(rain.p.begin(), rain.p.end(), 0u); const int off = rain.y - DRYTOP;
        for (int y = 0; y < rain.h; y++) for (int x = 0; x < W; x++) { const float m = wiped[(size_t)(y * W + x)]; if (m <= .004f) continue; const float a = sm(0, .55f, m); const uint8_t *s = &dry[(size_t)(((y + off) * W + x) * 3)]; const float thread = m > .55f ? sm(.35f, 1, std::sin((float)y * .083f + (float)x * .4f) * std::sin((float)y * .031f + (float)(x / 40) * 1.7f)) * (x > 0 && wiped[(size_t)(y * W + x - 1)] < m - .02f ? 1.f : .25f) : 0, sheen = 26 * thread * a * sm(0, .5f, m); const float c[3] = { std::min(255.f, (float)s[0] * .97f + sheen * .8f), std::min(255.f, (float)s[1] * .97f + sheen * .95f), std::min(255.f, (float)s[2] * .98f + sheen * 1.1f) }; put(rain, x, y, c, a); }
        for (int pass = 0; pass < 2; pass++) for (auto &d : drops) if (d.runs == (pass == 1) && d.r > .5f) { const float sq = std::max(.42f, squash(d.y)); lens(rain, d.x, d.y, d.r, sq, d.runs ? .25f + .9f * clip(d.vy / 200, 0, 1) : .10f, false, plate, 0, H); }
        rain.fresh = true; rain.empty = false;
    }
    void paintRoll()
    {
        std::fill(roll.p.begin(), roll.p.end(), 0u); const float w = 1 + .05f * std::sin(clock * 2.3f) + .10f * tremble; lens(roll, LIPX + lip * .35f, lipY(), lip, w, .12f, true, plate, 0, H); for (auto &t : rolling) lens(roll, t.x, t.y, t.r, 1, .25f + .5f * clip(t.v / 230, 0, 1), true, plate, 0, H); roll.fresh = true; roll.empty = false;
    }
    /* the heavy drop: waves in it shift what is seen through it; the breath puts light into it */
    void paintKloss()
    {
        const bool still = shake < .012f && glow < .01f; if (still && kloss.empty) return; if (still) { std::fill(kloss.p.begin(), kloss.p.end(), 0u); kloss.empty = kloss.fresh = true; return; }
        const int gw = kloss.w / 4 + 2, gh = kloss.h / 4 + 2; ox.assign((size_t)(gw * gh), 0); oy = ox;
        for (int j = 0; j < gh; j++) for (int i = 0; i < gw; i++) {      /* the slope of the surface, on a coarse grid */
            const float x = (float)(kloss.x + 4 * i), y = (float)(kloss.y + 4 * j), ex = x - cX, ey = y - cY, q = std::sqrt(ex * ex + ey * ey) / R; if (q > 1.12f) continue; const float rim = 1 - sm(.80f, 1.10f, q); float sx = 0, sy = 0;
            const float t = 5.2f * tremble * std::sin(q * 9.5f) * (.35f + q); sx += t * ex / (R * std::max(q, .05f)); sy += t * ey / (R * std::max(q, .05f));
            const float idle = glow * 1.1f; sx += idle * std::sin(y * .031f + clock * 2.1f) * std::cos(x * .017f - clock * 1.3f); sy += idle * std::sin(x * .027f - clock * 1.7f);
            for (auto &w : wave) if (w.a > 0) { const float a = x - w.x, b = y - w.y, d = std::sqrt(a * a + b * b) + 1, front = 560 * w.t, e = w.a * 7.5f * std::sin((d - front) * .085f) * (1 - sm(front, front + 26, d)) * sm(front - 330, front - 60, d); sx += e * a / d; sy += e * b / d; }
            ox[(size_t)(j * gw + i)] = sx * rim; oy[(size_t)(j * gw + i)] = sy * rim; }
        for (int y = 0; y < kloss.h; y++) for (int x = 0; x < kloss.w; x++) {
            const float q = near[(size_t)(y * kloss.w + x)]; auto &d = kloss.p[(size_t)(y * kloss.w + x)]; if (q > 1.12f) { d = 0; continue; }
            const float u = (float)x * .25f, v = (float)y * .25f; const int i = (int)u, j = (int)v; const float p = u - (float)i, r = v - (float)j; const size_t a = (size_t)(j * gw + i), b = a + (size_t)gw; auto mixd = [&](const std::vector<float> &g) { return (g[a] * (1 - p) + g[a + 1] * p) * (1 - r) + (g[b] * (1 - p) + g[b + 1] * p) * r; };
            const float sx = mixd(ox), sy = mixd(oy); float c[3]; read(plate, H, (float)(x + kloss.x) + .5f + sx, (float)(y + kloss.y) + .5f + sy, c);
            const float bump = clip(1 - .045f * (sx + sy) * (q < 1 ? 1.f : 0.f), .6f, 1.6f), rim = (q - .955f) / .050f, g = glow * (1 - sm(1.00f, 1.05f, q)) * (.17f * (1 - q * q) + .10f * q * q) + glow * .20f * std::exp(-rim * rim), al = 1 - sm(1.06f, 1.12f, q);
            c[0] = c[0] * bump + 44 * g; c[1] = c[1] * bump + 150 * g; c[2] = c[2] * bump + 205 * g; const uint32_t A = (uint32_t)(255 * al + .5f); auto pre = [&](float z) { return std::min(A, (uint32_t)(clip(z, 0, 255) * al + .5f)); }; d = A << 24 | pre(c[0]) << 16 | pre(c[1]) << 8 | pre(c[2]); }
        kloss.empty = false; kloss.fresh = true;
    }
};
}
