// Claude Talk. Idea and design: mikeoverbay. Copyright (c) 2026 mikeoverbay. MIT license, see LICENSE.
#pragma once
// The face: points in space joined by lines of light. x to the right, y up, z towards you; the chin is at y = -1, the crown at y = 1.16.
#include <string>
#include "mood.h"
struct P3 { float x, y, z; }; struct P2 { float x, y; };
struct Line { float x0, y0, x1, y1, width, b0, b1, pad; }; // in dots of the picture, brightness at both ends
struct Pose { Mouth mouth; Look look; float yaw = 0, pitch = 0, roll = 0, blink = 0, lookX = 0, lookY = 0, brow = 0, level = 0, glow = 1, time = 0; std::array<float, 64> wave{}; }; // wave: how loud it was, 1/40 s per step, newest first

static float smooth(float a, float b, float x) { x = std::clamp((x - a) / (b - a), 0.f, 1.f); return x * x * (3 - 2 * x); }
struct Cut { float x, top, bottom, outerTop, outerBottom; }; struct Lips3 { Mouth m; float W = 0, open = 0; std::array<Cut, 29> c{}; }; // the lips from the left corner to the right one: the opening and the outer line
static Lips3 lipsOf(const Pose& p) {
    Mouth m = p.mouth; const Look& g = p.look; float still = 1 - std::min(1.f, p.level * 4); m.press = std::max(m.press, g.purse * still * .8f); m.round = std::max(m.round, g.purse * still * .35f); const int n = 28; float W = .235f * (1 + .24f * m.wide - .44f * m.round + .15f * g.smile), open = std::max(m.open, 0.f), base = -.50f - .02f * open - .018f * g.smile, corner = .012f + .022f * m.wide - .035f * open; float squeeze = 1 - .72f * m.press, T = .060f * squeeze * (1 + .25f * m.round), L = .078f * squeeze * (1 + .25f * m.round) * (1 - .45f * m.tuck); float o = std::min(1.f, open * 6);
    float hu = open * (.062f + .015f * m.round) + .012f * m.tuck, hl = open * (.200f - .03f * m.round) - .012f * m.tuck; std::array<Cut, 29> c{};
    for (int i = 0; i <= n; i++) {
        float u = -1 + 2.f * i / n, a = std::abs(u), x = u * W, in = std::clamp(u * W / (W * (.80f + .12f * m.wide * o)), -1.f, 1.f), k = std::pow(std::max(1 - in * in, 0.f), .62f), y = base + (corner + .062f * g.smile * (1 - .3f * open) + (u > 0 ? .060f * g.skew : -.012f * g.skew)) * a * a;
        float bow = std::pow(std::max(1 - std::pow(a, 1.7f), 0.f), .9f) * (1 - .30f * std::exp(-u * u / .018f) * (1 - .5f * m.round)); float ko = std::max(k, std::pow(std::max(1 - a * a, 0.f), .5f)); c[i] = { x, y + hu * k, y - hl * k, y + hu * ko + T * bow, y - hl * ko - L * std::pow(std::max(1 - a * a, 0.f), .7f) }; // the outer line goes all around the opening
        c[i].bottom = std::min(c[i].bottom, c[i].top); // lips never cross
    }
    return { m, W, open, c };
}
static float lidAt(const Pose& p, float u, bool top) { const Look& k = p.look; float up = .088f + .015f * p.brow + .024f * k.lids + .006f * k.cheek, under = .050f * (1 - 1.35f * k.cheek), low = -under * (1 - std::pow(std::abs(u), 2.4f)), high = up * (1 - std::pow(std::abs(u), 2.1f)); return .205f + .018f * u + (top ? high + (low - high) * p.blink : low); } // the edge of a lid, u: -1 at the nose, 1 outside
static std::array<float, 4> browOf(const Pose& p, bool right) { const Look& k = p.look; float r = .035f * p.brow, in = right ? k.innerR : k.innerL, outer = right ? k.outerR : k.outerL; return { r * .7f + in, r + .7f * in + .3f * outer, r + outer, r * .6f + .55f * outer }; } // how far the four points of a brow go up
struct Eye { float x = 0, y = 0, r = 1, top = 0, low = 0, open = 0, spark = 0; }; // an iris on the screen, and how far away the lids are in units of its size. The eyes are blue, everything else is green
struct Artist {
    Eye eye[2]; void look(int e, P2 c, P2 rim, P2 top, P2 low) { Eye& q = eye[e]; q.x = c.x; q.y = c.y; q.r = std::max(std::hypot(rim.x - c.x, rim.y - c.y), .5f); q.top = (c.y - top.y) / q.r; q.low = (low.y - c.y) / q.r; q.open = 1 - smooth(.55f, .95f, p.blink); q.spark = smooth(.40f, .70f, q.top) * smooth(-.2f, .2f, q.low); }
    std::vector<Line>& out; const Pose& p; float w, h, unit, thick; float cy, sy, cp, sp, cr, sr, middle, room;
    Artist(std::vector<Line>& o, const Pose& q, int W, int H, float mid = .5f, float words = 0) : out(o), p(q), w((float)W), h((float)H), middle(mid), room(1 - smooth(0, .6f, words)) { unit = std::min(h / 2.40f, w / 2.0f); thick = std::max(unit / 209, .55f); cy = std::cos(p.yaw); sy = std::sin(p.yaw); cp = std::cos(p.pitch); sp = std::sin(p.pitch); cr = std::cos(p.roll); sr = std::sin(p.roll); }
    P2 flat(P3 a) const { float k = 5.2f / (5.2f - a.z); return { w * middle + a.x * k * unit, h / 2 - (a.y - .02f) * k * unit }; }
    P3 turn(P3 a) const { a.y += .75f; a.z += .35f; float x = a.x * cy + a.z * sy, z = -a.x * sy + a.z * cy, y = a.y * cp - z * sp; z = a.y * sp + z * cp; float x2 = x * cr - y * sr, y2 = x * sr + y * cr; return { x2, y2 - .75f, z - .35f }; }
    P3 flesh(P3 a) const { // the jaw goes down, the cheeks follow the corners of the mouth
        float j = 1 - smooth(-.86f, -.42f, a.y); a.y -= p.mouth.open * .115f * j; a.x *= 1 - .03f * p.mouth.open * j; float c = std::exp(-(std::pow(std::abs(a.x) - .33f, 2.f) + std::pow(a.y + .46f, 2.f)) / .03f); a.x += (a.x > 0 ? 1.f : -1.f) * c * (.045f * p.mouth.wide - .05f * p.mouth.round + .03f * p.look.smile); a.y += c * (.02f * p.mouth.wide + .035f * p.look.smile); float ch = std::exp(-(std::pow(std::abs(a.x) - .40f, 2.f) + std::pow(a.y + .12f, 2.f)) / .03f); a.y += ch * .035f * p.look.cheek; return a; }
    void line(P2 a, P2 b, float width, float b0, float b1) { out.push_back({ a.x, a.y, b.x, b.y, width * thick, b0 * p.glow, b1 * p.glow, 0 }); }
    float depth(float z) const { return .45f + .55f * smooth(-.45f, .35f, z); } // what is further away is darker
    void path(const std::vector<P3>& v, float width, float b, bool both, bool head = true) { // both: also mirrored
        for (int s = 0; s < (both ? 2 : 1); s++) for (size_t i = 0; i + 1 < v.size(); i++) { P3 a = v[i], c = v[i + 1]; if (s) a.x = -a.x, c.x = -c.x; if (head) a = turn(flesh(a)), c = turn(flesh(c)); line(flat(a), flat(c), width, b * depth(a.z), b * depth(c.z)); }
    }
    void dot(P3 a, float size, float b, bool head = true) { if (head) a = turn(flesh(a)); P2 q = flat(a); line(q, { q.x + .01f, q.y }, size, b, b); }

    void circuits() { // from behind the head to the edges of the screen; the voice runs outwards in them
        static const float at[][5] = { { 1.02f, .60f, 1.10f, .06f, 1 }, { .86f, .72f, 1.00f, .10f, 0 }, { .68f, .80f, 1.22f, .10f, 0 }, { .48f, .84f, 1.05f, -.08f, 1 }, { .28f, .90f, 1.36f, .06f, 0 }, { .10f, .92f, 1.14f, -.05f, 0 }, { -.06f, .90f, 1.30f, -.10f, 1 }, { -.26f, .82f, 1.02f, -.10f, 0 }, { -.46f, .76f, 1.24f, -.08f, 0 }, { -.66f, .68f, .96f, -.12f, 1 }, { -.88f, .54f, .92f, -.09f, 0 } };
        if (w / 2 / unit + .1f < 1.05f) return;
        for (int s = -1; s <= 1; s += 2) for (auto& q : at) {
            if (s > 0 && room < .02f) continue; // the words stand there
            float edge = w * (s > 0 ? 1 - middle : middle) / unit + .1f;
            float end = q[4] ? q[2] + .28f + .1f * std::sin(q[0] * 40) : edge; std::vector<P2> v = { { q[1], q[0] }, { q[2], q[0] }, { q[2] + std::abs(q[3]), q[0] + q[3] }, { std::max(end, q[2] + .2f), q[0] + q[3] } }; float run = 0;
            for (size_t i = 0; i + 1 < v.size(); i++) { float dx = v[i + 1].x - v[i].x, dy = v[i + 1].y - v[i].y, len = std::hypot(dx, dy); int n = std::max(1, (int)(len / .06f)); for (int k = 0; k < n; k++) { auto lit = [&](float r) { float e = p.wave[std::clamp((int)(r * 26), 0, 63)]; return (.10f + .75f * e * e) * smooth(0, .25f, r) * (s > 0 ? room : 1.f); }; float a = k / (float)n, b = (k + 1) / (float)n; line(flat({ s * (v[i].x + dx * a), v[i].y + dy * a, -.5f }), flat({ s * (v[i].x + dx * b), v[i].y + dy * b, -.5f }), .55f, lit(run + len * a), lit(run + len * b)); } run += len; }
            if (q[4]) { P2 c = flat({ s * (v[3].x + .025f), v[3].y, -.5f }); float e = p.wave[std::clamp((int)(run * 26), 0, 63)], b = (.2f + .9f * e * e) * (s > 0 ? room : 1.f); for (int i = 0; i < 6; i++) { float a = i * 1.0472f, n = a + 1.0472f, r = .025f * unit; line({ c.x + r * std::cos(a), c.y + r * std::sin(a) }, { c.x + r * std::cos(n), c.y + r * std::sin(n) }, .55f, b, b); } }
        }
    }
    void skull() {
        path({ {0,1.16f,-.05f},{.26f,1.12f,-.08f},{.50f,.98f,-.14f},{.66f,.74f,-.2f},{.71f,.42f,-.22f},{.69f,.14f,-.2f},{.665f,-.12f,-.16f},{.60f,-.42f,-.1f},{.46f,-.76f,.02f},{.22f,-.99f,.12f},{0,-1.03f,.15f} }, 1.35f, 1.15f, true);
        path({ {.705f,.30f,-.26f},{.79f,.26f,-.32f},{.815f,.02f,-.34f},{.765f,-.19f,-.32f},{.665f,-.21f,-.2f} }, .9f, .8f, true); path({ {.735f,.19f,-.28f},{.77f,.16f,-.3f},{.775f,.0f,-.32f},{.735f,-.09f,-.28f},{.735f,.19f,-.28f} }, .6f, .5f + .7f * p.level, true); // ears
        path({ {0,.80f,.20f},{.20f,.82f,.17f},{.43f,.71f,.05f},{.57f,.50f,-.04f},{.60f,.30f,-.05f},{.69f,.14f,-.2f} }, .75f, .6f, true); path({ {.26f,1.12f,-.08f},{.20f,.82f,.17f} }, .6f, .4f, true); path({ {.50f,.98f,-.14f},{.43f,.71f,.05f} }, .6f, .4f, true); path({ {.66f,.74f,-.2f},{.57f,.50f,-.04f} }, .6f, .4f, true); // forehead
        float g = .55f + 1.1f * p.level; path({ {0,.80f,.20f},{0,.70f,.26f} }, .6f, .5f, false); path({ {0,.70f,.26f},{.055f,.64f,.28f},{.055f,.57f,.30f},{0,.51f,.32f} }, .9f, g, true); dot({ 0,.605f,.30f }, 1.6f, g); path({ {.055f,.605f,.29f},{.17f,.605f,.27f},{.23f,.66f,.22f},{.36f,.66f,.12f} }, .55f, .35f + .5f * p.level, true); dot({ .375f,.66f,.11f }, 1.3f, .5f + .5f * p.level); dot({ -.375f,.66f,.11f }, 1.3f, .5f + .5f * p.level);
        path({ {.075f,.33f,.33f},{.055f,.12f,.42f},{.075f,-.07f,.50f},{.125f,-.165f,.42f},{.075f,-.215f,.45f},{0,-.235f,.50f} }, .9f, .8f, true); path({ {.075f,-.07f,.50f},{0,-.11f,.58f} }, .55f, .45f, true); path({ {0,-.11f,.58f},{0,-.235f,.50f} }, .55f, .45f, false); // nose
        path({ {.055f,.12f,.42f},{.17f,.0f,.30f},{.34f,-.05f,.25f},{.52f,.02f,.10f},{.60f,.30f,-.05f} }, .65f, .5f, true); path({ {.665f,-.12f,-.16f},{.47f,-.19f,.17f},{.34f,-.05f,.25f} }, .65f, .5f, true); path({ {.47f,-.19f,.17f},{.40f,-.47f,.20f},{.46f,-.76f,.02f} }, .6f, .45f, true); path({ {.125f,-.165f,.42f},{.27f,-.29f,.32f},{.40f,-.47f,.20f} }, .6f, .42f, true); // cheeks
        path({ {.22f,-.99f,.12f},{.15f,-.83f,.28f},{0,-.80f,.32f} }, .7f, .55f, true); path({ {.15f,-.83f,.28f},{.40f,-.47f,.20f} }, .55f, .3f, true); // chin
        path({ {.42f,-.93f,-.28f},{.40f,-1.04f,-.3f},{.42f,-1.4f,-.3f} }, .8f, .4f, true, false);
    }
    void eyes() {
        for (int s = -1; s <= 1; s += 2) {
            const float cx = .305f, cyy = .205f, hw = .158f; const Look& k = p.look; float shut = p.blink; auto lid = [&](float u, bool top) { return lidAt(p, u, top); };
            auto at = [&](float x, float y) { float u = (x - cx) / hw; return flat(turn({ s * x, y, .27f - .07f * u - .05f * u * u })); }; P2 a, b; const int n = 18;
            for (int t = 0; t < 2; t++) for (int i = 0; i < n; i++) { float u = -1 + 2.f * i / n, v = -1 + 2.f * (i + 1) / n; a = at(cx + u * hw, lid(u, t)); b = at(cx + v * hw, lid(v, t)); line(a, b, t ? 1.25f : .85f, t ? 1.25f : .8f, t ? 1.25f : .8f); }
            float ix = cx + s * p.lookX * .045f, iy = cyy + .018f + p.lookY * .03f; auto ring = [&](float r, float width, float bright, int parts, float gap, float turnBy) { // the lids cut the ring
                for (int i = 0; i < parts; i++) { float q0 = turnBy + 6.2831853f * i / parts, q1 = q0 + 6.2831853f / parts * (1 - gap); float x0 = ix + r * std::cos(q0), y0 = iy + r * std::sin(q0), x1 = ix + r * std::cos(q1), y1 = iy + r * std::sin(q1); auto in = [&](float x, float& y) { float u = std::clamp((x - cx) / hw, -1.f, 1.f), lo = lid(u, false), hi = lid(u, true); bool ok = y > lo && y < hi; y = std::clamp(y, lo, std::max(hi, lo)); return ok; }; bool i0 = in(x0, y0), i1 = in(x1, y1); if (i0 || i1) line(at(x0, y0), at(x1, y1), width, bright, bright); } };
            look(s > 0, at(ix, iy), at(ix, iy + .068f), at(ix, lid((ix - cx) / hw, true)), at(ix, lid((ix - cx) / hw, false))); float g = 1.05f + .5f * p.level; ring(.068f, 1.f, g, 24, 0, 0); ring(.047f, .8f, .75f * g, 8, .4f, p.time * .5f * s); ring(.022f, 1.6f, 1.5f * g, 10, 0, 0); if (shut < .55f) { P2 c = at(ix, iy); line(c, { c.x + .01f, c.y }, 2.6f, 1.7f * g, 1.7f * g); }
            float in = s < 0 ? k.innerL : k.innerR, f = .022f * k.frown; auto [b0, b1, b2, b3] = browOf(p, s > 0); path({ { s * (.085f - f),.355f + b0,.35f },{ s * (.20f - f),.425f + b1 - f,.33f },{ s * .38f,.435f + b2,.24f },{ s * .53f,.335f + b3,.08f } }, 1.5f, 1.1f, false); path({ { s * (.10f - f),.33f + b0,.34f },{ s * (.20f - f),.39f + b1 - f,.33f },{ s * .37f,.40f + b2,.24f },{ s * .53f,.335f + b3,.08f } }, .6f, .5f, false);
            if (k.frown > .05f) path({ { s * .030f,.30f,.38f },{ s * .036f,.39f + .3f * in,.36f } }, .8f, .75f * k.frown, false); // two small folds between the brows
        }
    }
    void mouth() {
        const auto [m, W, open, c] = lipsOf(p); const int n = 28;
        auto at = [&](float x, float y, float in = 0) { return flat(turn({ x, y, .45f + .07f * m.round - 1.5f * x * x - in })); };
        auto curve = [&](auto y, float width, float b, float in = 0) { for (int i = 0; i < n; i++) line(at(c[i].x, y(c[i]), in), at(c[i + 1].x, y(c[i + 1]), in), width, b, b); };
        curve([](const Cut& q) { return q.outerTop; }, 1.35f, 1.3f); curve([](const Cut& q) { return q.outerBottom; }, 1.35f, 1.3f); curve([](const Cut& q) { return q.top; }, 1.15f, 1.15f + .3f * m.press); curve([](const Cut& q) { return q.bottom; }, 1.15f, 1.15f);
        curve([](const Cut& q) { return (q.outerTop + q.top) / 2; }, 1.f, .28f); curve([](const Cut& q) { return (q.outerBottom + q.bottom) / 2; }, 1.f, .28f);
        float show = std::clamp(m.teeth, 0.f, 1.f), reach = .058f; auto inside = [&](float x, float& top, float& bottom) { float f = (x / W + 1) / 2 * n; int i = std::clamp((int)f, 0, n - 1); f -= i; top = c[i].top + (c[i + 1].top - c[i].top) * f; bottom = c[i].bottom + (c[i + 1].bottom - c[i].bottom) * f; return std::abs(x) < W && top - bottom > .012f; };
        if (show > .05f) for (int up = 1; up >= 0; up--) for (int i = -5; i < 5; i++) { // teeth: edge and gaps, cut by the lips
            float step = .036f, a = i * step, b = a + step, t0, b0, t1, b1; if (!inside(a, t0, b0) || !inside(b, t1, b1)) continue; float need = up ? reach : reach * .55f, y0 = up ? std::max(t0 - need, b0) : std::min(b0 + need, t0), y1 = up ? std::max(t1 - need, b1) : std::min(b1 + need, t1), l = (up ? .75f : .5f) * show; if (!up && t0 - b0 < reach * 1.2f) continue;
            line(at(a, y0, .05f), at(b, y1, .05f), .7f, l, l); line(at(a, up ? t0 : b0, .05f), at(a, y0, .05f), .55f, l * .8f, l * .8f);
        }
        if (open > .12f) { float lift = .22f + .5f * m.tongue, b = std::min(1.f, (open - .12f) * 6) * (.35f + .45f * m.tongue); P2 last{}; bool has = false; for (int i = -8; i <= 8; i++) { float x = i / 8.f * W * .62f, t, d; if (!inside(x, t, d)) { has = false; continue; } float y = d + (t - d) * lift * (1 - .75f * (i / 8.f) * (i / 8.f)); P2 q = at(x, y, .1f); if (has) line(last, q, .8f, b, b); last = q; has = true; } }
    }
    void text(const char* s, float x, float y, float size, float b) { // letters of straight lines, 4 wide and 6 high
        static const char* const g[] = { "0004 0444 4440 0242", "0006 0636 3645 4544 4433 0333 3342 4241 4130 3000", "4606 0600 0040", "0006 0626 2644 4442 4220 2000", "4606 0600 0040 0333", "4606 0600 0333", "4606 0600 0040 4043 4323", "0006 4046 0343", "2026", "4641 4130 3010 1001", "0006 4603 0340", "0600 0040", "0006 0623 2346 4640", "0006 0640 4046", "0006 0646 4640 4000", "0006 0646 4643 4303", "0006 0646 4640 4000 2240", "0006 0646 4643 4303 1340", "4606 0603 0343 4340 4000", "0646 2620", "0600 0040 4046", "0620 2046", "0600 0023 2340 4046", "0046 0640", "0623 2346 2320", "0646 4600 0040", // A..Z
            "0006 0646 4640 4000", "2026", "0646 4643 4303 0300 0040", "0646 4640 4000 0343", "0603 0343 4640", "4606 0603 0343 4340 4000", "4606 0600 0040 4043 4303", "0646 4620", "0006 0646 4640 4000 0343", "4303 0306 0646 4640 4000" };
        float u = size / 6, wide = 0; for (const char* c = s; *c; c++) wide += 6; x -= wide * u / 2;
        for (; *s; s++, x += 6 * u) { char c = (char)std::toupper(*s); const char* q = c >= 'A' && c <= 'Z' ? g[c - 'A'] : c >= '0' && c <= '9' ? g[26 + c - '0'] : c == '-' ? "1333" : c == '+' ? "1333 2224" : c == ':' ? "2222 2424" : ""; if (c == 'A') q = "0004 0426 2644 4440 0242"; for (; *q; q += 4) { line({ x + (q[0] - '0') * u, y - (q[1] - '0') * u }, { x + (q[2] - '0') * u + .01f, y - (q[3] - '0') * u }, .8f, b, b); if (!q[4]) break; q++; } }
    }
    void all() { circuits(); skull(); eyes(); mouth(); }
};

// What the face does by itself: breathing, blinking, looking around, nodding along with the voice
struct Life {
    Pose pose; Soft soft; float t = 0, nextBlink = 2, blinkAt = -9, nextLook = 1, lx = 0, ly = 0, tx = 0, ty = 0, energy = 0, slow = 0, nod = 0, brow = 0, waveLeft = 0; unsigned seed = 12345; std::array<float, MOODS> mix{ 1, 0, 0, 0 };
    float dice(float a, float b) { seed = seed * 1664525 + 1013904223; return a + (b - a) * ((seed >> 8) & 0xffff) / 65535.f; }
    void step(float dt, const Mouth& want, float level, int mood = CALM) {
        t += dt; soft.step(want, dt); auto to = [&](float& x, float y, float rate) { x += (y - x) * (1 - std::exp(-dt * rate)); }; to(energy, level, level > energy ? 30.f : 9.f); to(slow, level, 1.2f); bool talking = slow > .12f;
        if (t > nextBlink) { blinkAt = t; nextBlink = t + (dice(0, 1) < .15f ? .28f : dice(2.2f, 5.5f)); } float b = t - blinkAt; float blink = b < .07f ? b / .07f : b < .10f ? 1 : std::max(0.f, 1 - (b - .10f) / .13f);
        if (t > nextLook) { bool home = dice(0, 1) < (talking ? .7f : .5f); tx = home ? 0 : dice(-.8f, .8f); ty = home ? 0 : dice(-.5f, .5f); nextLook = t + (home ? dice(1.2f, 3.5f) : dice(.5f, 1.4f)); } to(lx, tx, 28); to(ly, ty, 28);
        to(nod, std::max(0.f, energy - slow), 7); to(brow, std::clamp((energy - slow) * 1.6f, 0.f, 1.f) + (talking ? .15f : 0.f), 6); float a = talking ? 1.5f : 1.f;
        pose.mouth = soft.now; pose.blink = blink * blink * (3 - 2 * blink); pose.lookX = lx; pose.lookY = ly; pose.brow = brow; pose.level = energy; pose.time = t; pose.glow = .93f + .05f * std::sin(t * 1.3f) + .14f * energy;
        pose.yaw = a * (.075f * std::sin(t * .37f) + .035f * std::sin(t * .91f + 1)) + .05f * lx; pose.pitch = a * (.022f * std::sin(t * .53f + 2) + .010f * std::sin(t * 1.21f)) - .02f * ly + .055f * nod; pose.roll = a * .018f * std::sin(t * .29f + .5f);
        float all = 0; for (int i = 0; i < MOODS; i++) { to(mix[i], i == mood ? 1.f : 0.f, 3.2f); all += mix[i]; } float* k = (float*)&pose.look; for (int j = 0; j < LOOKS; j++) { k[j] = 0; for (int i = 0; i < MOODS; i++) k[j] += mix[i] / all * ((const float*)&lookOf[i])[j]; }
        float away = std::min(1.f, std::abs(pose.look.gazeX) + std::abs(pose.look.gazeY)); pose.look.gazeX *= 1 - 1.5f * mix[THINKING] * smooth(.55f, .95f, std::sin(t * .8f)); // while thinking the eyes wander from one side to the other
        pose.lookX = pose.look.gazeX + lx * (1 - .7f * away); pose.lookY = pose.look.gazeY + ly * (1 - .7f * away); pose.roll += pose.look.roll; pose.pitch += pose.look.pitch; pose.yaw += pose.look.yaw; pose.glow += .06f * mix[HAPPY];
        for (waveLeft += dt; waveLeft > .025f; waveLeft -= .025f) { std::copy_backward(pose.wave.begin(), pose.wave.end() - 1, pose.wave.end()); pose.wave[0] = energy; }
    }
};
