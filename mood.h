// Claude Talk. Idea and design: mikeoverbay. Copyright (c) 2026 mikeoverbay. MIT license, see LICENSE.
#pragma once
// Expressions: calm, happy, wondering, thinking. They lie on top of the talking mouth and flow softly into each other.
#include "lips.h"
enum Mood { CALM, HAPPY, WONDERING, THINKING, MOODS };
static const char* const moodName[MOODS] = { "calm", "happy", "wondering", "thinking" }; constexpr float moodLasts[MOODS] = { 1, 6, 6, 60 }; // seconds, then calm again
static int moodOf(const std::string& s) { for (int i = 0; i < MOODS; i++) if (s == moodName[i]) return i; return s == "questioning" ? WONDERING : -1; }
struct Look { // left and right as you see it. inner, outer: ends of the brows up. lids: wider open. cheek: lower lids up. smile: corners of the mouth up. skew: only the right one. purse: lips together while silent
    float innerL = 0, innerR = 0, outerL = 0, outerR = 0, frown = 0, lids = 0, cheek = 0, smile = 0, skew = 0, purse = 0, gazeX = 0, gazeY = 0, roll = 0, pitch = 0, yaw = 0; };
constexpr int LOOKS = sizeof(Look) / sizeof(float);
static const Look lookOf[MOODS] = {
    //            innerL innerR outerL outerR frown  lids  cheek smile  skew  purse gazeX gazeY  roll   pitch   yaw
    /*calm     */ { 0,    0,     0,     0,     0,     0,    0,    0,     0,    0,    0,    0,     0,     0,      0 },
    /*happy    */ { .030f,.030f, .050f, .050f, 0,     0,    1.f,  1.f,   0,    0,    0,    0,     .03f,  -.03f,  0 },
    /*wondering*/ { .015f,.120f, -.030f,.150f, 0,     1.f,  0,    -.05f, .55f, .45f, .30f, .40f,  -.17f, -.03f,  .09f },
    /*thinking */ { -.025f,.005f, .000f, .050f, .8f,  -.45f,.30f, -.08f, -.40f,.80f, -.85f,.95f,  .085f, -.080f, -.13f } };

struct Melody { // hears whether a sentence goes up at its end, as in "Are you sure?". Only the last seconds of pitch numbers are kept
    std::array<float, 400> pitch{}; int n = 0, calm = 0, voiced = 0, k = 0;
    static float hear(const Ear& e) { // Hz, 0: no clear tone
        float x[FFT]; float mean = 0; for (int i = 0; i < FFT; i++) mean += x[i] = e.ring[(e.at + i) % FFT]; mean /= FFT; for (float& v : x) v -= mean; constexpr int LO = 40, HI = 220, W = FFT - HI; float a0 = 1e-9f; for (int i = 0; i < W; i++) a0 += x[i] * x[i];
        std::array<float, HI + 1> c{}; float best = 0; for (int l = LO; l <= HI; l++) { float s = 0, b = 1e-9f; for (int i = 0; i < W; i++) { s += x[i] * x[i + l]; b += x[i + l] * x[i + l]; } c[l] = s / std::sqrt(a0 * b); best = std::max(best, c[l]); } if (best < .6f) return 0;
        for (int l = LO + 1; l < HI; l++) if (c[l] > .88f * best && c[l] >= c[l - 1] && c[l] >= c[l + 1]) return (float)RATE / l; return 0;
    }
    bool step(const Ear& e, bool shut = false) { // every 10 ms; true: a question just ended
        bool on = !shut && !e.quiet && e.db > e.loud - 30; calm = on ? 0 : calm + 1; if (on && ++k % 2 == 0) if (float f = hear(e); f > 0) { pitch[n++ % 400] = f; voiced++; }
        if (calm != 22) return false; int all = std::min(voiced, 150); voiced = 0; if (all < 20) return false; // 0.2 s of silence: the sentence is over
        auto middle = [&](int from, int many) { std::vector<float> v; for (int i = 0; i < many; i++) v.push_back(pitch[(n - 1 - from - i + 4000000) % 400]); std::nth_element(v.begin(), v.begin() + v.size() / 2, v.end()); return v[v.size() / 2]; }; float end = middle(0, 3), low = end; for (int i = 3; i < std::min(24, all - 3); i++) low = std::min(low, middle(i, 3));
        return end > 1.13f * low && end > .90f * middle(0, all) && end >= middle(4, 3); // plain sentences end at their lowest tone, questions climb out of it
    }
};
