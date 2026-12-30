// Claude Talk. Idea and design: mikeoverbay. Copyright (c) 2026 mikeoverbay. MIT license, see LICENSE.
#pragma once
// Lets any Claude session on this PC speak through the one face: "Claude Talk.exe" --say "text" --from "name".
// A Windows voice on this PC speaks it. One sentence after the other, never two at the same time, and never into Claude's own voice on a call.
#include <sapi.h>
#include <condition_variable>
#include <deque>
#include "sound.h"
#include "words.h"
#include "mood.h"

struct Player { // plays a sound on the speakers and knows which moment is heard right now
    ComPtr<IAudioClient> c; ComPtr<IAudioRenderClient> r; ComPtr<IAudioClock> clock; std::thread worker; std::atomic<bool> done{ false }, stop{ false };
    bool start(std::vector<float> x, float volume) {
        ComPtr<IMMDeviceEnumerator> all; ComPtr<IMMDevice> d; WAVEFORMATEX f{ WAVE_FORMAT_IEEE_FLOAT, 2, 48000, 48000 * 8, 8, 32, 0 }; UINT32 size;
        if (FAILED(CoCreateInstance(__uuidof(MMDeviceEnumerator), nullptr, CLSCTX_ALL, IID_PPV_ARGS(&all))) || FAILED(all->GetDefaultAudioEndpoint(eRender, eConsole, &d)) || FAILED(d->Activate(__uuidof(IAudioClient), CLSCTX_ALL, nullptr, &c)) || FAILED(c->Initialize(AUDCLNT_SHAREMODE_SHARED, AUDCLNT_STREAMFLAGS_AUTOCONVERTPCM | AUDCLNT_STREAMFLAGS_SRC_DEFAULT_QUALITY, 2000000, 0, &f, nullptr)) || FAILED(c->GetBufferSize(&size)) || FAILED(c->GetService(IID_PPV_ARGS(&r))) || FAILED(c->GetService(IID_PPV_ARGS(&clock)))) return false;
        worker = std::thread([=, this, x = std::move(x)] { size_t i = 0; bool on = false; while (!stop) { UINT32 pad = 0; if (FAILED(c->GetCurrentPadding(&pad))) break; if (i >= x.size() && !pad) break; UINT32 n = (UINT32)std::min<size_t>(size - pad, x.size() - std::min(i, x.size())); BYTE* b; if (n && SUCCEEDED(r->GetBuffer(n, &b))) { for (UINT32 k = 0; k < n; k++, i++) ((float*)b)[2 * k] = ((float*)b)[2 * k + 1] = x[i] * volume; r->ReleaseBuffer(n, 0); } if (!on) { c->Start(); on = true; } Sleep(20); } c->Stop(); done = true; }); return true;
    }
    double heard() { UINT64 p = 0, q = 0, f = 1; if (!clock || FAILED(clock->GetPosition(&p, &q)) || FAILED(clock->GetFrequency(&f)) || !p) return -1; return p / (double)f + (seconds() - q * 1e-7); }
    ~Player() { stop = true; if (worker.joinable()) worker.join(); }
};
struct Said { std::string from, text, voice; int mood = -1; };
static std::wstring wide(const std::string& s) { std::wstring o(s.size() + 1, 0); o.resize(MultiByteToWideChar(CP_UTF8, 0, s.c_str(), (int)s.size(), o.data(), (int)o.size())); return o; }
static bool synthesize(const Said& s, std::vector<float>& x) { // text -> 48000 Hz in memory, no file
    ComPtr<ISpVoice> v; ComPtr<ISpStream> out; ComPtr<IStream> mem; WAVEFORMATEX f{ WAVE_FORMAT_PCM, 1, 48000, 96000, 2, 16, 0 }; if (FAILED(CoCreateInstance(CLSID_SpVoice, nullptr, CLSCTX_ALL, IID_PPV_ARGS(&v)))) return false;
    if (trying("nospeech")) return false; const wchar_t* id = trying("novoice") ? L"none" : s.voice == "zira" ? LR"(HKEY_LOCAL_MACHINE\SOFTWARE\Microsoft\Speech\Voices\Tokens\TTS_MS_EN-US_ZIRA_11.0)" : s.voice == "david" ? LR"(HKEY_LOCAL_MACHINE\SOFTWARE\Microsoft\Speech\Voices\Tokens\TTS_MS_EN-US_DAVID_11.0)" : LR"(HKEY_LOCAL_MACHINE\SOFTWARE\Microsoft\Speech_OneCore\Voices\Tokens\MSTTS_V110_enUS_MarkM)";
    ComPtr<ISpObjectToken> t; if (SUCCEEDED(CoCreateInstance(CLSID_SpObjectToken, nullptr, CLSCTX_ALL, IID_PPV_ARGS(&t))) && SUCCEEDED(t->SetId(nullptr, id, FALSE))) v->SetVoice(t.Get()); // else the voice Windows has by default
    if (FAILED(CreateStreamOnHGlobal(nullptr, TRUE, &mem)) || FAILED(CoCreateInstance(CLSID_SpStream, nullptr, CLSCTX_ALL, IID_PPV_ARGS(&out))) || FAILED(out->SetBaseStream(mem.Get(), SPDFID_WaveFormatEx, &f)) || FAILED(v->SetOutput(out.Get(), FALSE)) || FAILED(v->Speak(wide(s.text).c_str(), SPF_IS_NOT_XML, nullptr))) return false;
    v->SetOutput(nullptr, FALSE); STATSTG st{}; HGLOBAL h; if (FAILED(mem->Stat(&st, STATFLAG_NONAME)) || FAILED(GetHGlobalFromStream(mem.Get(), &h))) return false; const short* p = (const short*)GlobalLock(h); if (!p) return false; x.resize((size_t)st.cbSize.QuadPart / 2); for (size_t i = 0; i < x.size(); i++) x[i] = p[i] / 32768.f; GlobalUnlock(h); return !x.empty();
}
struct Speaker {
    static constexpr double LEAD = .045; // here the sound is known beforehand, so the mouth can start early and is not late
    std::deque<Said> line; std::mutex m; std::condition_variable news; std::thread worker; std::atomic<bool> end{ false }, allowed{ true }, hush{ false }; float volume = .8f; std::function<bool()> callTalks; std::function<void(const Said&, bool)> log; // log: only for the test
    std::unique_ptr<Player> player; std::vector<Timed> plan; std::string who; std::function<void(int, float)> feel; std::function<void()> noVoice; std::function<void(const std::string&, const Pace&)> words;
    void start() { worker = std::thread([this] { CoInitializeEx(nullptr, COINIT_MULTITHREADED); run(); CoUninitialize(); }); }
    void finish() { end = true; quiet(); news.notify_all(); if (worker.joinable()) worker.join(); }
    bool idle() { std::lock_guard g(m); return line.empty() && !player; }
    void quiet() { std::lock_guard g(m); line.clear(); hush = true; }
    size_t add(Said s) { // whole sentences, so that a call can come in between
        if (s.text.size() > 4000) s.text.resize(4000); if (s.from.size() > 40) s.from.resize(40); std::string part; std::vector<std::string> parts; auto cut = [&] { if (std::any_of(part.begin(), part.end(), [](char c) { return std::isalnum((unsigned char)c) || (c & 128); })) parts.push_back(part); part.clear(); };
        for (size_t i = 0; i < s.text.size(); i++) { char c = s.text[i]; if (std::strchr("*`#_|<>", c)) continue; part += c == '\r' || c == '\t' ? ' ' : c; bool last = i + 1 >= s.text.size() || std::isspace((unsigned char)s.text[i + 1]); if (c == '\n' || (last && (c == '.' || c == '!' || c == '?') && part.size() > 24)) cut(); } cut();
        std::lock_guard g(m); if (!allowed || line.size() > 200) return 0; for (auto& p : parts) line.push_back({ s.from, p, s.voice, s.mood >= 0 ? s.mood : p.find('?') != p.npos ? (int)WONDERING : -1 }); news.notify_all(); return line.size();
    }
    void run() {
        while (!end) {
            Said s; { std::unique_lock g(m); news.wait(g, [&] { return end || !line.empty(); }); if (end) return; s = line.front(); line.pop_front(); hush = false; }
            while (callTalks && callTalks() && !hush && !end) Sleep(50); if (hush || end) continue; std::vector<float> x; Said v = s; v.text = marked(s.text, false); if (!synthesize(v, x)) { if (noVoice) noVoice(); continue; } if (hush) continue; play(s, x);
        }
    }
    void play(const Said& s, const std::vector<float>& x) {
        std::vector<Timed> way; Lips l; Script script; Pace pace; std::string say = marked(s.text, false); script.add(say); for (size_t i = 0; i < x.size(); i++) if (l.put(x[i])) { script.step(l); pace.step(l, (i + 1) / 48000.); l.mix(); way.push_back({ (i + 1) / 48000., l.want, l.ear.level }); }
        if (words) pace.find(say); auto p = std::make_unique<Player>(); if (!p->start(x, volume)) return; if (log) log(s, true); if (words) words(pace.at.empty() ? marked(s.text, true) : s.text, pace); if (feel && s.mood >= 0) feel(s.mood, x.size() / 48000.f + (s.mood == THINKING ? 3.f : 1.5f)); { std::lock_guard g(m); player = std::move(p); plan = std::move(way); who = s.from; } while (!player->done && !hush && !end) Sleep(10); { std::lock_guard g(m); p = std::move(player); } p.reset(); if (log) log(s, false);
    }
    bool now(Timed& o, std::string* name = nullptr) { std::lock_guard g(m); if (!player || plan.empty()) return false; if (name) *name = who; double h = player->heard(); if (h < 0) { o = {}; return true; } auto i = std::upper_bound(plan.begin(), plan.end(), h + LEAD, [](double t, const Timed& q) { return t < q.at; }); o = i == plan.begin() ? Timed{} : *(i - 1); return true; }
};
