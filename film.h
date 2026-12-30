// Claude Talk. Idea and design: mikeoverbay. Copyright (c) 2026 mikeoverbay. MIT license, see LICENSE.
#pragma once
// Makes an MP4 of the face speaking a script, without any sound in the room: the voice is made in memory, the pictures go straight into ffmpeg.
// Script: one line per sentence, mood|sentence. An empty line is a short pause.
#include <fstream>
#include "draw.h"
#include "speak.h"
#include "caption.h"
static bool writeWav(const std::wstring& to, const std::vector<float>& x) {
    std::ofstream o(to.c_str(), std::ios::binary); unsigned n = (unsigned)x.size() * 2; auto put = [&](unsigned v, int bytes) { o.write((const char*)&v, bytes); }; o.write("RIFF", 4); put(36 + n, 4); o.write("WAVEfmt ", 8); put(16, 4); put(1, 2); put(1, 2); put(48000, 4); put(96000, 4); put(2, 2); put(16, 2); o.write("data", 4); put(n, 4);
    std::vector<short> s(x.size()); for (size_t i = 0; i < x.size(); i++) s[i] = (short)std::clamp(x[i] * 32767.f, -32767.f, 32767.f); o.write((const char*)s.data(), n); return o.good();
}
static int makeFilm(Painter& painter, const std::wstring& script, const std::wstring& mp4, int W, int H, const std::string& voice, bool subtitles) {
    W &= ~1; H &= ~1; if (W < 160 || H < 96 || W > 3840 || H > 2160) { printf("the size must be between 160x96 and 3840x2160\n"); return 1; } std::ifstream in(script.c_str()); if (!in) { printf("cannot read the script\n"); return 1; }
    if (subtitles && !Caption::fits(W, H)) { printf("subtitles need a wide picture, for example 1280x720\n"); return 1; }
    struct Part { double from, to; int mood; std::string text; Pace pace; }; std::vector<Part> parts; std::vector<Timed> way; std::vector<float> all(57600, 0.f); std::string row; bool first = true;
    while (std::getline(in, row)) {
        if (first && row.starts_with("\xEF\xBB\xBF")) row.erase(0, 3); first = false; if (!row.empty() && row.back() == '\r') row.pop_back(); if (row.empty()) { all.resize(all.size() + 38400, 0.f); continue; }
        auto b = row.find('|'); int mood = b == row.npos ? -1 : moodOf(row.substr(0, b)); std::string t = mood < 0 ? row : row.substr(b + 1); if (mood < 0) mood = t.find('?') != t.npos ? WONDERING : CALM; std::string say = marked(t, false); std::vector<float> x; if (!synthesize({ "", say, voice }, x)) { printf("the Windows voice does not work\n"); return 1; }
        size_t e = x.size(); while (e > 0 && std::abs(x[e - 1]) < .002f) e--; x.resize(std::min(x.size(), e + 2400)); double at = all.size() / 48000.; Lips l; Script words; Pace pace; words.add(say); for (size_t i = 0; i < x.size(); i++) if (l.put(x[i])) { words.step(l); pace.step(l, (i + 1) / 48000.); l.mix(); way.push_back({ at + (i + 1) / 48000., l.want, l.ear.level }); }
        way.push_back({ at + x.size() / 48000. + .02, {}, 0 }); all.insert(all.end(), x.begin(), x.end()); if (subtitles) pace.find(say); parts.push_back({ at, all.size() / 48000., mood, pace.at.empty() ? marked(t, true) : t, pace }); all.resize(all.size() + (mood == THINKING ? 43200 : 24000), 0.f);
    }
    if (parts.empty()) { printf("the script is empty\n"); return 1; } all.resize(all.size() + 96000, 0.f); std::wstring wav = mp4 + L".sound.wav"; if (!writeWav(wav, all)) { printf("cannot write next to the film\n"); return 1; }
    std::wstring size = std::to_wstring(W) + L"x" + std::to_wstring(H), cmd = L"\"ffmpeg -y -hide_banner -loglevel error -f rawvideo -pix_fmt bgr0 -s " + size + L" -r 30 -i - -i \"" + wav + L"\" -vf vflip -c:v libx264 -preset medium -crf 17 -pix_fmt yuv420p -c:a aac -b:a 160k -shortest -movflags +faststart \"" + mp4 + L"\"\"";
    FILE* pipe = _wpopen(cmd.c_str(), L"wb"); if (!pipe) { DeleteFileW(wav.c_str()); return 1; } Life life; std::vector<Line> lines; size_t k = 0; int frames = (int)(all.size() / 1600); bool ok = true; Caption cap; size_t told = 0; if (subtitles) { cap.onlyClaude(); cap.side = 1; painter.after = [&] { cap.draw(W, H); }; }
    for (int f = 0; f < frames && ok; f++) {
        for (int j = 0; j < 2; j++) { double t = f / 30. + j / 60. + Speaker::LEAD; while (k + 1 < way.size() && way[k + 1].at <= t) k++; Timed m = way[k].at <= t ? way[k] : Timed{}; int mood = CALM; for (auto& p : parts) if (t > p.from - .35 && t < p.to + .45) mood = p.mood; life.step(1 / 60.f, m.mouth, m.level, mood); }
        if (subtitles) { double t = f / 30.; while (told < parts.size() && t >= parts[told].from - 1) { cap.add(parts[told].text, CLAUDE_SAYS, parts[told].pace, parts[told].from); told++; } cap.step(1 / 30.f, t, W, H, true); }
        lines.clear(); Artist art(lines, life.pose, W, H, cap.center(), cap.seen); art.all(); auto p = painter.picture(lines, W, H); ok = fwrite(p.data(), 1, p.size(), pipe) == p.size();
    }
    painter.after = nullptr; int r = _pclose(pipe); DeleteFileW(wav.c_str()); if (r || !ok) { printf("ffmpeg could not make the film\n"); return 1; } printf("film ready: %.1f seconds, %d pictures of %d x %d\n", all.size() / 48000., frames, W, H); return 0;
}
