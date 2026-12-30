// Claude Talk. Idea and design: mikeoverbay. Copyright (c) 2026 mikeoverbay. MIT license, see LICENSE.
#pragma once
// From sound to mouth. Every 10 ms: loudness and spectrum of the last 20 ms, a very small network (lips_net.h, taught by tools/learn.py) that says
// how much each of the 11 mouth shapes fits, and a soft mix of those shapes. No sound is kept: only the last 512 samples are in memory.
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

// ---- the mouth shapes ----
enum Shape { REST, MBP, AA, EH, IY, OH, UW, FV, SZ, TL, SR, SHAPES };
static const char* const shapeName[SHAPES] = { "rest", "m b p", "ah", "eh", "ee", "oh", "oo", "f v", "s z", "t d n l th", "sh ch r" };
struct Mouth { float open = 0, wide = 0, round = 0, press = 0, teeth = 0, tongue = 0, tuck = 0; }; // open: jaw. press: lips rolled in. teeth: how much shows. tuck: lower lip under the upper teeth
constexpr int MOUTHS = sizeof(Mouth) / sizeof(float);
static const Mouth shapeOf[SHAPES] = {
    //        open  wide  round press teeth tongue tuck
    /*rest*/ { .00f, .00f, .00f, .10f, .0f, .0f, .0f },
    /*mbp */ { .00f, .04f, .05f, 1.0f, .0f, .0f, .0f },
    /*ah  */ { 1.0f, .10f, .00f, .00f, .5f, .2f, .0f },
    /*eh  */ { .55f, .35f, .00f, .00f, .7f, .2f, .0f },
    /*ee  */ { .28f, .95f, .00f, .00f, 1.f, .0f, .0f },
    /*oh  */ { .72f, -.3f, .75f, .00f, .1f, .0f, .0f },
    /*oo  */ { .30f, -.5f, 1.0f, .00f, .0f, .0f, .0f },
    /*fv  */ { .14f, .15f, .00f, .00f, 1.f, .0f, 1.0f },
    /*sz  */ { .16f, .60f, .00f, .00f, 1.f, .0f, .0f },
    /*tl  */ { .32f, .25f, .00f, .00f, .7f, 1.f, .0f },
    /*sr  */ { .26f, -.2f, .60f, .00f, .8f, .0f, .0f } };
// the 22 visemes of Windows speech -> shape at the start, shape at the end (two for ow, oy, ai)
static const int visemeShape[22][2] = { {REST,REST},{AA,AA},{AA,AA},{OH,OH},{EH,EH},{SR,SR},{IY,IY},{UW,UW},{OH,UW},{AA,UW},{OH,IY},{AA,IY},{EH,EH},{SR,SR},{TL,TL},{SZ,SZ},{SR,SR},{TL,TL},{FV,FV},{TL,TL},{EH,EH},{MBP,MBP} };

// ---- the ear ----
constexpr int RATE = 16000, HOP = 160, WIN = 320, FFT = 512, BANDS = 20, LAGS = 4, INPUTS = (BANDS + 1) * LAGS;
constexpr int lagOf[LAGS] = { 0, 1, 3, 6 };
constexpr float DEAF = -84; // dB: below this there is nobody. Low, because Windows hands over the sound after the volume knob
struct Ear {
    std::array<float, FFT> hann{}, ring{}; std::array<std::array<float, FFT / 2>, BANDS> mel{}; int at = 0, fresh = 0;
    std::array<float, BANDS> usual; std::array<std::array<float, BANDS + 1>, 8> past{}; int n = 0;
    float loud = -30, db = -100, level = 0; bool quiet = true, met = false; // loud: how loud this voice is at its loudest, in dB. level: 0..1 for the drawing
    Ear() {
        for (int i = 0; i < WIN; i++) hann[i] = .5f - .5f * std::cos(6.2831853f * (i + .5f) / WIN);
        auto m = [](float f) { return 1127 * std::log(1 + f / 700); }; float a = m(80), b = m(7600);
        for (int k = 0; k < BANDS; k++) { float lo = a + (b - a) * k / (BANDS + 1), mid = a + (b - a) * (k + 1) / (BANDS + 1), hi = a + (b - a) * (k + 2) / (BANDS + 1); for (int i = 1; i < FFT / 2; i++) { float x = m(i * (float)RATE / FFT); mel[k][i] = std::max(0.f, std::min((x - lo) / (mid - lo), (hi - x) / (hi - mid))); } }
        for (int k = 0; k < BANDS; k++) usual[k] = -14 - .9f * k;
        for (auto& p : past) p.fill(-3);
    }
    int tone = 0; // 2: a chime, a few thin lines and nothing low. 1: one single line, that may also be a hum. 0: a voice, a hiss or noise
    void listenForTones(const float* re, const float* im) {
        float p[FFT / 2]{}, all = 1e-12f, low = 0, lines = 0, one = 0; for (int i = 2; i < FFT / 2; i++) { all += p[i] = re[i] * re[i] + im[i] * im[i]; if (i * RATE / FFT < 350) low += p[i]; }
        for (int k = 0; k < 3; k++) { int t = (int)(std::max_element(p, p + FFT / 2) - p); for (int i = std::max(0, t - 4); i <= std::min(FFT / 2 - 1, t + 4); i++) { lines += p[i]; p[i] = 0; } if (!k) one = lines; }
        tone = low < .005f * all && lines > .9f * all ? 2 : one > .985f * all ? 1 : 0;
    }
    bool hear(float s) { ring[at] = s; at = (at + 1) % FFT; if (++fresh < HOP) return false; fresh = 0; look(); return true; } // true: a new step of 10 ms
    void look() {
        float re[FFT]{}, im[FFT]{}, sum = 0; for (int i = 0; i < WIN; i++) { float s = ring[(at + FFT - WIN + i) % FFT]; sum += s * s; re[i] = s * hann[i]; }
        db = 10 * std::log10(sum / WIN + 1e-10f); quiet = db < DEAF || (met && db < loud - 48 && db < -60);
        if (!quiet && !met) { met = true; loud = std::min(db + 8, -6.f); } // the first sound: a guess to begin with
        if (!quiet) loud = db > loud ? loud + (db - loud) * .35f : std::max(loud - (db < loud - 20 ? .12f : .05f), db); // up in 30 ms, down 5 to 12 dB a second, stays in silence
        else if (db >= DEAF) loud -= .12f; // something soft goes on: maybe that is the voice now
        fft(re, im); listenForTones(re, im); auto& now = past[++n % 8];
        for (int k = 0; k < BANDS; k++) {
            float e = 1e-10f; for (int i = 1; i < FFT / 2; i++) e += mel[k][i] * (re[i] * re[i] + im[i] * im[i]); float d = 10 * std::log10(e) - 20 - loud; // relative to the voice
            if (!quiet && db > loud - 22) usual[k] += (d - usual[k]) * .003f; // slowly learns how this voice, speaker or line sounds on average
            now[k] = quiet ? -3.f : std::clamp((d - usual[k]) / 12, -3.f, 3.f);
        }
        now[BANDS] = quiet ? -3.f : std::clamp((db - loud) / 12 + .5f, -3.f, 1.f); level += ((quiet ? 0 : std::clamp(1 + (db - loud) / 30, 0.f, 1.f)) - level) * .3f;
    }
    void inputs(float* x) const { for (int l = 0; l < LAGS; l++) for (int k = 0; k <= BANDS; k++) *x++ = past[(n - lagOf[l] + 80000) % 8][k]; }
    static void fft(float* re, float* im) {
        static const auto tw = [] { std::array<float, FFT> t{}; for (int i = 0; i < FFT / 2; i++) { t[i] = std::cos(6.2831853f * i / FFT); t[i + FFT / 2] = -std::sin(6.2831853f * i / FFT); } return t; }();
        for (int i = 1, j = 0; i < FFT; i++) { int b = FFT / 2; for (; j & b; b /= 2) j ^= b; j ^= b; if (i < j) { std::swap(re[i], re[j]); std::swap(im[i], im[j]); } }
        for (int len = 2; len <= FFT; len *= 2) for (int i = 0; i < FFT; i += len) for (int k = 0; k < len / 2; k++) { float c = tw[k * (FFT / len)], s = tw[k * (FFT / len) + FFT / 2]; int a = i + k, b = a + len / 2; float r = re[b] * c - im[b] * s, m = re[b] * s + im[b] * c; re[b] = re[a] - r; im[b] = im[a] - m; re[a] += r; im[a] += m; }
    }
};
struct Down { // 48000 -> 16000 per second, 36 point low pass at 7400 Hz
    std::array<float, 36> h, z{}; int at = 0, k = 0;
    Down() { float sum = 0; for (int i = 0; i < 36; i++) { float x = (i - 17.5f), w = .5f - .5f * std::cos(6.2831853f * (i + .5f) / 36); h[i] = std::sin(6.2831853f * 7400 / 48000 * x) / x * w; sum += h[i]; } for (float& v : h) v /= sum; }
    bool put(float s, float& out) { z[at] = s; at = (at + 1) % 36; if (++k < 3) return false; k = 0; out = 0; for (int i = 0; i < 36; i++) out += h[i] * z[(at + i) % 36]; return true; }
};

// ---- the network and the soft mouth ----
#include "lips_net.h"
struct Lips {
    Ear ear; Down down; std::array<float, SHAPES> fit{}; Mouth want; // want: the mouth for the newest 10 ms
    std::array<float, SHAPES> hint{}; bool hinted = false;            // words.h may add what the text says
    bool wary = false, shut = false; // wary: live sound, where chimes come in between, such as the microphone tones of a call. shut: this is no voice, the mouth stays closed
    int voice = 0, chime = 0, still = 0; float loud = 0; bool met = false; std::array<float, BANDS> usual{};
    void doubt() { // after a silence the mouth waits for three steps (30 ms) that are no chime
        if (ear.quiet) { chime = 0; if (++still == 10) voice = 0; } else if (ear.tone) { still = 0; if (++chime >= (ear.tone == 2 ? 3 : 6) || voice < 3) voice = 0; } else { still = chime = 0; voice = std::min(voice + 1, 3); }
        shut = voice < 3; if (!shut) return; if (ear.quiet || ear.tone) { if (ear.quiet && !ear.tone) { loud = ear.loud; met = ear.met; usual = ear.usual; } else { ear.loud = loud; ear.met = met; ear.usual = usual; } } ear.level = 0; // a chime does not change what is known about the voice
    }
    bool put(float s48) { float s; if (!down.put(s48, s) || !ear.hear(s)) return false; if (wary) doubt(); think(); return true; }
    void think() {
        float x[INPUTS], a[NET1], b[NET2], z[SHAPES]; ear.inputs(x);
        auto layer = [](const float* in, int n, float* out, int m, const float* W, const float* B, bool cut) { for (int j = 0; j < m; j++) out[j] = B[j]; for (int i = 0; i < n; i++) for (int j = 0; j < m; j++) out[j] += in[i] * W[i * m + j]; if (cut) for (int j = 0; j < m; j++) out[j] = std::max(out[j], 0.f); };
        layer(x, INPUTS, a, NET1, netW0, netB0, true); layer(a, NET1, b, NET2, netW1, netB1, true); layer(b, NET2, z, SHAPES, netW2, netB2, false);
        float top = *std::max_element(z, z + SHAPES), sum = 0; for (int i = 0; i < SHAPES; i++) sum += fit[i] = std::exp(z[i] - top); for (float& f : fit) f /= sum;
        if (ear.quiet || shut) { fit.fill(0); fit[REST] = 1; }
    }
    void mix() { // fit (and the hint of the text) -> want
        std::array<float, SHAPES> p = fit; if (hinted && !ear.quiet && !shut) for (int i = 0; i < SHAPES; i++) p[i] = .25f * p[i] + .75f * hint[i];
        p[MBP] *= 1.5f; float sum = 0; for (float& v : p) { v = std::pow(v, 1.35f); sum += v; } // a little more decided than the plain average, or everything becomes one half open mouth
        float* w = (float*)&want; for (int k = 0; k < MOUTHS; k++) { w[k] = 0; for (int i = 0; i < SHAPES; i++) w[k] += p[i] / sum * ((const float*)&shapeOf[i])[k]; }
        float l = ear.quiet || shut ? 0 : std::clamp(1.12f + (ear.db - ear.loud) / 45, .35f, 1.12f); want.open *= l * 1.1f; // loud words open wider
    }
};
struct Soft { // moves the drawn mouth to the wanted one like a weight on a spring that never overshoots
    Mouth now, speed;
    void step(const Mouth& want, float dt, float quick = 1) {
        for (int k = 0; k < MOUTHS; k++) { float &x = ((float*)&now)[k], &v = ((float*)&speed)[k], t = ((const float*)&want)[k]; float w = quick * (k == 3 && t > x ? 150.f : k == 0 && t < x ? 95.f : 120.f); for (float left = dt; left > 1e-6f; left -= .002f) { float h = std::min(left, .002f), a = w * w * (t - x) - 2 * w * v; v += a * h; x += v * h; } }
    }
};
