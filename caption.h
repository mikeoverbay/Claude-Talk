// Claude Talk. Idea and design: mikeoverbay. Copyright (c) 2026 mikeoverbay. MIT license, see LICENSE.
#pragma once
// The subtitles beside the face: your words at the top right in amber, Claude's at the bottom right in green.
// When you speak again after a pause, everything fades out and a clean page begins with your words.
// Every line fades in at the bottom of its area. Newer lines push it up, and at the top it fades out. Without newer lines it stays.
// If a voice speaks the text, each line comes in with its first word. Only in memory: the last few texts, until subtitles are switched off or the face is closed.
#include <deque>
#include <mutex>
#include "draw.h"
#include "speak.h"
enum Who { ME, CLAUDE_SAYS };
struct Caption {
    struct Word { std::string text; Who who; Pace pace; double from; bool old = false; }; // from: when the voice starts, below 0: now. old: was on the screen before, so it stands there at once
    struct Row { std::wstring text; double due; bool timed; float at = 0; double born = 0; int slot = 0; }; // at: where the scroll stood when it came in
    struct Area { float y0, y1; std::deque<Row> waiting, rows; std::deque<std::string> kept; float scroll = 0, speed = 0; float last() const { return std::max(1.f, std::floor((y1 - y0) / LINE) - 1); } }; // last: this many rows up a line is gone // y0, y1, LINE, LETTER, PAD: for a picture 480 high
    static constexpr float LEFT = .485f, RIGHT = .985f, LINE = 35, LETTER = 29, PAD = 7; static constexpr double EARLY = .5; static constexpr size_t KEEP = 60;
    std::mutex m; std::deque<Word> news; Area area[2] = { { 8, 222 }, { 232, 446 } }; std::atomic<bool> on{ true }; double clock = 0, still = -1, wipe = -1; std::atomic<float> pause{ 0 }; Who lastWho = ME; static constexpr double FADE = .3; float side = 0, seen = 0; int madeFor = 0, texW = 0, texH = 0, slotH = 0; bool dirty = false; GLuint prog = 0, tex = 0;
    void add(const std::string& t, Who who, const Pace& pace = {}, double from = -1, bool old = false) { if (!on) return; std::lock_guard g(m); if (news.size() < 100) news.push_back({ t.substr(0, 6000), who, pace, from, old }); }
    void clear() { for (auto& a : area) { a.waiting.clear(); a.rows.clear(); a.scroll = a.speed = 0; } }
    // pause: so many seconds without new words and the talk is over, 0: never. still: since when nothing came in. wipe: since when all fades out
    bool newTalk(const Word& q, double now) const { // only your words can begin a new talk
        if (q.who != ME || pause <= 0 || (area[0].rows.empty() && area[1].rows.empty() && area[1].waiting.empty())) return false; if (!area[CLAUDE_SAYS].waiting.empty()) return true; // you speak into an old answer
        double silent = now - still; if (lastWho == ME) silent -= q.text.size() / 14.; return silent >= pause; } // your words arrive when the sentence is over: a second sentence of yours, itself seconds long, does not wipe the first
    void forget() { std::lock_guard g(m); news.clear(); wipe = -1; clear(); for (auto& a : area) a.kept.clear(); }
    std::vector<std::pair<Who, std::string>> remembered() { std::lock_guard g(m); std::vector<std::pair<Who, std::string>> o; for (int q = 0; q < 2; q++) { if (wipe < 0) for (auto& t : area[q].kept) o.push_back({ (Who)q, t }); for (auto& w : news) if (w.who == q) o.push_back({ w.who, w.pace.at.empty() ? w.text : marked(w.text, true) }); } return o; }
    void stand(Area& a) { for (auto& r : a.waiting) { r.at = a.rows.empty() ? a.scroll : a.rows.back().at + 1; r.born = -9; a.rows.push_back(r); a.scroll = r.at; } a.waiting.clear(); a.speed = 0; dirty = true; } // all at once, without moving
    void hush() { std::lock_guard g(m); for (auto& a : area) std::erase_if(a.waiting, [](const Row& r) { return r.timed; }); } // the voice was stopped
    void onlyClaude() { area[ME].y1 = area[ME].y0; area[CLAUDE_SAYS].y0 = 8; } // a film with one speaker: the whole height
    static bool fits(int w, int h) { return w * 2 >= h * 3; }
    static std::unique_ptr<Gdiplus::Font> font(float k) { auto f = std::make_unique<Gdiplus::Font>(L"Bahnschrift", LETTER * k, Gdiplus::FontStyleRegular, Gdiplus::UnitPixel); if (!f->IsAvailable()) f = std::make_unique<Gdiplus::Font>(L"Segoe UI", LETTER * k, Gdiplus::FontStyleRegular, Gdiplus::UnitPixel); return f; }
    void wrap(const Word& q, int w, int h, double now) { // words -> rows that fit beside the face, each with its moment
        Gdiplus::Bitmap b(8, 8, PixelFormat32bppPARGB); Gdiplus::Graphics g(&b); g.SetTextRenderingHint(Gdiplus::TextRenderingHintAntiAlias); auto f = font(h / 480.f); auto* how = Gdiplus::StringFormat::GenericTypographic(); float room = (RIGHT - LEFT) * w;
        auto wide1 = [&](const std::wstring& s) { Gdiplus::RectF r; g.MeasureString(s.c_str(), (int)s.size(), f.get(), Gdiplus::PointF(0, 0), how, &r); return r.Width; };
        auto& a = area[q.who]; std::wstring row, word; std::string before; size_t rowFrom = 0, wordFrom = 0; bool timed = !q.pace.at.empty(); double start = q.from < 0 ? now : q.from;
        auto push = [&] { if (row.empty()) return; a.waiting.push_back({ row, timed ? start + q.pace.of(before.substr(0, rowFrom)) : start, timed }); row.clear(); };
        auto place = [&] { while (!word.empty()) { std::wstring t = row.empty() ? word : row + L" " + word; if (wide1(t) <= room) { if (row.empty()) rowFrom = wordFrom; row = t; break; } if (!row.empty()) { push(); continue; } size_t n = word.size(); while (n > 1 && wide1(word.substr(0, n)) > room) n--; rowFrom = wordFrom; row = word.substr(0, n); word.erase(0, n); push(); } word.clear(); };
        auto put = [&](const std::string& t, bool say) { for (wchar_t c : wide(t)) { if (say) before += c == 0x2019 ? '\'' : c < 128 ? (char)c : ' '; if (c == L'*' || c == L'`' || c == L'#') continue; if (iswspace(c) || c < 32) { place(); continue; } if (word.empty()) wordFrom = before.size() - say; word += c; } };
        std::string plain; size_t eq, end; for (size_t i = 0; i < q.text.size(); i++) if (timed && markAt(q.text, i, eq, end)) { put(plain, true); plain.clear(); put(q.text.substr(i + 1, eq - i - 1), false); before += q.text.substr(eq + 1, end - eq - 1); i = end; } else plain += q.text[i]; put(plain, true); place(); push();
        while (a.waiting.size() > KEEP) a.waiting.pop_front();
    }
    void step(float dt, double now, int w, int h, bool home) { // side: 0 the face is in the middle, 1 on the left. seen: there are words. home: it fills a screen and stays on the left as long as subtitles are on
        std::lock_guard g(m); clock = now; if (madeFor != w * 10000 + h) { if (madeFor) { clear(); if (fits(w, h)) for (int q = 0; q < 2; q++) { for (auto& t : area[q].kept) wrap({ t, (Who)q, {}, -1 }, w, h, now); stand(area[q]); } } madeFor = w * 10000 + h; } 
        if (still < 0) still = now; if (wipe >= 0 && now - wipe >= FADE) { wipe = -1; clear(); for (auto& a : area) a.kept.clear(); }
        while (wipe < 0 && !news.empty()) {
            auto& q = news.front(); if (!q.old && newTalk(q, now)) { wipe = now; for (auto& a : area) a.waiting.clear(); break; } // first everything fades out, then the new words come
            auto& a = area[q.who]; a.kept.push_back(q.pace.at.empty() ? q.text : marked(q.text, true)); if (a.kept.size() > 12) a.kept.pop_front(); lastWho = q.who; still = now; if (fits(w, h)) { wrap(q, w, h, now); if (q.old) stand(a); } news.pop_front();
        } bool any = false;
        for (auto& a : area) {
            bool press = !a.waiting.empty() && a.waiting.front().due - EARLY <= now, timed = press && a.waiting.front().timed; float goal = a.rows.empty() ? a.scroll : a.rows.back().at + press, todo = goal - a.scroll; // only a new line pushes the others up. Without one they stand still and stay
            float want = todo <= 0 ? 0 : std::min(timed ? 3.6f : std::min(5.f, 2 + .15f * a.waiting.size()), (todo + (!timed && a.waiting.size() > 1)) * 8 + .3f); a.speed += (want - a.speed) * (1 - std::exp(-dt * 14)); if (todo <= 0) a.speed = 0; a.scroll = std::min(goal, a.scroll + a.speed * dt);
            if (press && a.scroll >= goal - .001f) { Row r = a.waiting.front(); a.waiting.pop_front(); r.at = a.scroll = goal; r.born = now; a.rows.push_back(r); dirty = true; }
            while (!a.rows.empty() && a.scroll - a.rows.front().at > a.last() - .001f) a.rows.pop_front(); if (a.scroll > 1000) { a.scroll -= 1000; for (auto& r : a.rows) r.at -= 1000; } any |= !a.rows.empty(); if (!a.waiting.empty() || (!a.rows.empty() && a.scroll < a.rows.back().at - .001f)) still = now;
        }
        bool there = on && fits(w, h); side += ((there && (any || home) ? 1.f : 0.f) - side) * (1 - std::exp(-dt * 3.2f)); seen += ((there && any ? 1.f : 0.f) - seen) * (1 - std::exp(-dt * (any ? 7 : 2.5f)));
    }
    float light(const Area& a, const Row& r) const { float up = a.scroll - r.at; return (wipe < 0 ? 1 : 1 - smooth(0, (float)FADE, (float)(clock - wipe))) * smooth(0, .45f, (float)(clock - r.born)) * (1 - smooth(a.last() - 1, a.last(), up)); }
    float center() const { float s = side * side * (3 - 2 * side); return .5f - .262f * s; } // where the middle of the face is
    void draw(int w, int h) { // over the finished face
        size_t n = area[0].rows.size() + area[1].rows.size(); float k = h / 480.f, base = smooth(.55f, 1, side); if (!n || base <= 0) return; GLint old = 0; glGetIntegerv(0x8CA6, &old);
        if (!prog) { prog = program("uniform vec4 r; out vec2 t; void main(){ vec2 c=vec2(gl_VertexID&1,gl_VertexID>>1); t=c; gl_Position=vec4(mix(r.x,r.z,c.x),mix(r.y,r.w,c.y),0,1); }", "in vec2 t; out vec4 o; uniform sampler2D a; uniform vec4 v; uniform vec4 d; void main(){ float y=v.x+t.y*v.y; vec4 c=texture(a,vec2(t.x,y)), g=vec4(0); for(int i=0;i<12;i++){ float q=float(i)*.5236; g+=texture(a,vec2(t.x,y)+vec2(cos(q),sin(q))*d.xy*(i%2==0?2.5:5.)); } o=vec4((c.rgb+g.rgb*.045)*v.z,1); }"); glUseProgram(prog); glUniform1i(glGetUniformLocation(prog, "a"), 0); }
        if (dirty) { // each row has its own strip with dark around it, so that it can shine by itself
            dirty = false; slotH = (int)std::ceil((LINE + 2 * PAD) * k); texW = (int)((RIGHT - LEFT) * w + 2 * PAD * k); texH = (int)n * slotH; Gdiplus::Bitmap b(texW, texH, PixelFormat32bppPARGB); { Gdiplus::Graphics g(&b); g.Clear(Gdiplus::Color(255, 0, 0, 0)); g.SetTextRenderingHint(Gdiplus::TextRenderingHintAntiAlias); auto f = font(k); Gdiplus::SolidBrush ink[] = { Gdiplus::Color(255, 255, 170, 40), Gdiplus::Color(255, 95, 255, 150) }; int i = 0; for (int q = 0; q < 2; q++) for (auto& r : area[q].rows) { r.slot = i++; g.DrawString(r.text.c_str(), (int)r.text.size(), f.get(), Gdiplus::PointF(PAD * k, r.slot * slotH + PAD * k), Gdiplus::StringFormat::GenericTypographic(), &ink[q]); } }
            Gdiplus::Rect all(0, 0, texW, texH); Gdiplus::BitmapData d; if (b.LockBits(&all, Gdiplus::ImageLockModeRead, PixelFormat32bppPARGB, &d) != Gdiplus::Ok) return; if (!tex) glGenTextures(1, &tex); glActiveTexture(0x84C0); glBindTexture(GL_TEXTURE_2D, tex); glPixelStorei(GL_UNPACK_ROW_LENGTH, d.Stride / 4); glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, texW, texH, 0, 0x80E1, GL_UNSIGNED_BYTE, d.Scan0); glPixelStorei(GL_UNPACK_ROW_LENGTH, 0); b.UnlockBits(&d);
            for (GLenum p : { GL_TEXTURE_MIN_FILTER, GL_TEXTURE_MAG_FILTER }) glTexParameteri(GL_TEXTURE_2D, p, GL_LINEAR); const float black[4]{}; for (GLenum p : { GL_TEXTURE_WRAP_S, GL_TEXTURE_WRAP_T }) glTexParameteri(GL_TEXTURE_2D, p, 0x812D); glTexParameterfv(GL_TEXTURE_2D, 0x1004, black); // outside of the picture: nothing
        }
        glBindFramebuffer(0x8D40, (GLuint)old); glViewport(0, 0, w, h); glUseProgram(prog); glActiveTexture(0x84C0); glBindTexture(GL_TEXTURE_2D, tex); glUniform4f(glGetUniformLocation(prog, "d"), 1.f / texW, 1.f / texH, 0, 0); GLint ur = glGetUniformLocation(prog, "r"), uv = glGetUniformLocation(prog, "v"); glEnable(GL_BLEND); glBlendEquation(0x8006); glBlendFunc(GL_ONE, GL_ONE);
        for (auto& a : area) for (auto& r : a.rows) { float v = light(a, r) * base; if (v < .004f) continue; float x0 = LEFT * w - PAD * k, x1 = x0 + texW, y0 = (a.y1 - LINE * (1 + a.scroll - r.at) - PAD) * k, y1 = y0 + slotH; glUniform4f(ur, x0 / w * 2 - 1, 1 - y0 / h * 2, x1 / w * 2 - 1, 1 - y1 / h * 2); glUniform4f(uv, r.slot * slotH / (float)texH, slotH / (float)texH, v, 0); glDrawArraysInstanced(GL_TRIANGLE_STRIP, 0, 4, 1); }
        glDisable(GL_BLEND);
    }
};
