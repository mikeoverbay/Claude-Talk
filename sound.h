// Claude Talk. Idea and design: mikeoverbay. Copyright (c) 2026 mikeoverbay. MIT license, see LICENSE.
#pragma once
// The ear on the PC: hears what the speakers play (never the microphone). First choice: only the sound of the Claude app; else everything.
// Nothing is saved: each packet goes through the network in lips.h and is gone.
#include <audioclient.h>
#include <audioclientactivationparams.h>
#include <audiopolicy.h>
#include <endpointvolume.h>
#include <mmdeviceapi.h>
#include <wrl/client.h>
#include <wrl/ftm.h>
#include <wrl/implements.h>
#include <atomic>
#include <functional>
#include <mutex>
#include <thread>
#include "lips.h"
using Microsoft::WRL::ComPtr;

// For tests on a PC that has everything: set TALK_TRY=onescreen,novoice,nospeech,noprocess,hidden to see what happens where something is missing
static bool trying(const char* what) { char b[200]; DWORD n = GetEnvironmentVariableA("TALK_TRY", b, 200); return n && n < 200 && strstr(b, what); }
static double seconds() { static const double f = [] { LARGE_INTEGER q; QueryPerformanceFrequency(&q); return 1. / q.QuadPart; }(); LARGE_INTEGER q; QueryPerformanceCounter(&q); return q.QuadPart * f; }

struct Timed { double at = -1; Mouth mouth; float level = 0; }; // the mouth for the sound that left at this second (clock of seconds())
struct Track { // the last 1.3 s of mouths, so the picture can be shown later than the sound
    std::array<Timed, 128> ring{}; size_t n = 0; std::mutex m; 
    void put(const Timed& t) { std::lock_guard g(m); ring[n++ % 128] = t; }
    bool get(double when, Timed& o) { std::lock_guard g(m); for (size_t k = 0; k < std::min<size_t>(n, 128); k++) { const Timed& t = ring[(n - 1 - k) % 128]; if (t.at <= when) { o = t; return when - t.at < .12; } } return false; }
};

enum Source { CLAUDE, ALL }; // what the user wants to listen to
struct Sound {
    Track track; Lips lips; std::function<void(Lips&)> eachStep; std::atomic<int> want{ CLAUDE }; std::atomic<int> state{ 0 }; // state: 0 nothing, 1 the Claude app only, 2 everything, 3 waiting for the Claude app to open its sound
    std::atomic<DWORD> only{ 0 }; std::atomic<double> packetAge{ 0 }; std::atomic<bool> stop{ false }; std::atomic<int> opened{ 0 }, refused{ 0 }; std::thread worker; HANDLE wake = CreateEventW(nullptr, FALSE, FALSE, nullptr);

    void start() { worker = std::thread([this] { CoInitializeEx(nullptr, COINIT_MULTITHREADED); SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_ABOVE_NORMAL); while (!stop) { if (!listen()) WaitForSingleObject(wake, 400); } CoUninitialize(); }); }
    void end() { stop = true; SetEvent(wake); if (worker.joinable()) worker.join(); }
    void listenTo(int w) { want = w; SetEvent(wake); }

    static std::wstring pathOf(DWORD pid) { std::wstring p(1024, 0); DWORD n = 1024; HANDLE h = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid); if (!h) return {}; if (!QueryFullProcessImageNameW(h, 0, p.data(), &n)) n = 0; CloseHandle(h); p.resize(n); return p; }
    static bool isClaude(DWORD pid) { std::wstring p = pathOf(pid); for (auto& c : p) c = towlower(c); return p.ends_with(L"\\claude.exe") && (p.find(L"\\windowsapps\\claude_") != p.npos || p.find(L"\\anthropicclaude\\") != p.npos); } // the desktop app, not the programs it starts
    static DWORD claudeSpeaks(IMMDeviceEnumerator* all) { // the process of the Claude app that has a sound session open
        ComPtr<IMMDeviceCollection> c; UINT n = 0; if (FAILED(all->EnumAudioEndpoints(eRender, DEVICE_STATE_ACTIVE, &c))) return 0; c->GetCount(&n); DWORD found = 0;
        for (UINT i = 0; i < n; i++) {
            ComPtr<IMMDevice> d; ComPtr<IAudioSessionManager2> m; ComPtr<IAudioSessionEnumerator> e; int k = 0; if (FAILED(c->Item(i, &d)) || FAILED(d->Activate(__uuidof(IAudioSessionManager2), CLSCTX_ALL, nullptr, &m)) || FAILED(m->GetSessionEnumerator(&e))) continue; e->GetCount(&k);
            for (int j = 0; j < k; j++) { ComPtr<IAudioSessionControl> s; ComPtr<IAudioSessionControl2> s2; DWORD pid = 0; AudioSessionState st; if (FAILED(e->GetSession(j, &s)) || FAILED(s.As(&s2)) || FAILED(s2->GetProcessId(&pid)) || !pid || FAILED(s->GetState(&st)) || st == AudioSessionStateExpired || !isClaude(pid)) continue; if (st == AudioSessionStateActive) return pid; found = pid; }
        }
        return found;
    }
    struct Ready : Microsoft::WRL::RuntimeClass<Microsoft::WRL::RuntimeClassFlags<Microsoft::WRL::ClassicCom>, Microsoft::WRL::FtmBase, IActivateAudioInterfaceCompletionHandler> { HANDLE e = CreateEventW(nullptr, TRUE, FALSE, nullptr); ~Ready() { CloseHandle(e); } STDMETHOD(ActivateCompleted)(IActivateAudioInterfaceAsyncOperation*) override { SetEvent(e); return S_OK; } };
    static HRESULT openProcess(DWORD pid, ComPtr<IAudioClient>& out) { // the sound of one program. Microsoft names Windows 10 build 20348 for it; without it the face hears everything
        if (trying("noprocess")) return E_NOTIMPL;
        AUDIOCLIENT_ACTIVATION_PARAMS p{}; p.ActivationType = AUDIOCLIENT_ACTIVATION_TYPE_PROCESS_LOOPBACK; p.ProcessLoopbackParams = { pid, PROCESS_LOOPBACK_MODE_INCLUDE_TARGET_PROCESS_TREE }; PROPVARIANT v{}; v.vt = VT_BLOB; v.blob = { sizeof p, (BYTE*)&p };
        auto done = Microsoft::WRL::Make<Ready>(); ComPtr<IActivateAudioInterfaceAsyncOperation> op; HRESULT hr = ActivateAudioInterfaceAsync(VIRTUAL_AUDIO_DEVICE_PROCESS_LOOPBACK, __uuidof(IAudioClient), &v, done.Get(), &op), r = E_FAIL; if (FAILED(hr)) return hr;
        if (WaitForSingleObject(done->e, 3000) != WAIT_OBJECT_0) return E_FAIL; ComPtr<IUnknown> u; hr = op->GetActivateResult(&r, &u); return FAILED(hr) ? hr : FAILED(r) ? r : u.As(&out);
    }
    void feed(const float* x, UINT32 n, double t, bool silent) { // two channels, t: when the first one left
        for (UINT32 i = 0; i < n; i++) if (lips.put(silent ? 0.f : .5f * (x[2 * i] + x[2 * i + 1]))) step(t + (i + 1) / 48000.);
    }
    void step(double t) { if (eachStep) eachStep(lips); lips.mix(); track.put({ t, lips.want, lips.ear.level }); }
    bool listen() { // until something changes; false: could not start
        ComPtr<IMMDeviceEnumerator> all; if (FAILED(CoCreateInstance(__uuidof(MMDeviceEnumerator), nullptr, CLSCTX_ALL, IID_PPV_ARGS(&all)))) return false;
        ComPtr<IAudioClient> c; ComPtr<IAudioCaptureClient> get; WAVEFORMATEX f{ WAVE_FORMAT_IEEE_FLOAT, 2, 48000, 48000 * 8, 8, 32, 0 }; const int wanted = want; DWORD pid = wanted == CLAUDE ? (only ? only.load() : claudeSpeaks(all.Get())) : 0; std::wstring device; int as = 2;
        if (wanted == CLAUDE && !pid && claudeRuns()) { state = 3; return false; }
        if (pid && SUCCEEDED(openProcess(pid, c)) && SUCCEEDED(c->Initialize(AUDCLNT_SHAREMODE_SHARED, AUDCLNT_STREAMFLAGS_LOOPBACK | AUDCLNT_STREAMFLAGS_EVENTCALLBACK, 0, 0, &f, nullptr))) { as = 1; refused = 0; }
        else {
            if (pid) refused++;
            c.Reset(); pid = 0; ComPtr<IMMDevice> d; if (FAILED(all->GetDefaultAudioEndpoint(eRender, eConsole, &d)) || FAILED(d->Activate(__uuidof(IAudioClient), CLSCTX_ALL, nullptr, &c))) { state = 0; return false; }
            if (FAILED(c->Initialize(AUDCLNT_SHAREMODE_SHARED, AUDCLNT_STREAMFLAGS_LOOPBACK | AUDCLNT_STREAMFLAGS_EVENTCALLBACK | AUDCLNT_STREAMFLAGS_AUTOCONVERTPCM | AUDCLNT_STREAMFLAGS_SRC_DEFAULT_QUALITY, 200000, 0, &f, nullptr))) { state = 0; return false; } device = idOf(d.Get());
        }
        HANDLE e = CreateEventW(nullptr, FALSE, FALSE, nullptr); bool ok = SUCCEEDED(c->SetEventHandle(e)) && SUCCEEDED(c->GetService(IID_PPV_ARGS(&get))) && SUCCEEDED(c->Start()); if (!ok) { CloseHandle(e); state = 0; return false; }
        state = as; opened++; double looked = seconds(), heard = looked, quietTo = looked; bool good = true;
        while (good && !stop && want == wanted) {
            HANDLE h[2] = { e, wake }; WaitForMultipleObjects(2, h, FALSE, 30); UINT32 n = 0; double now = seconds();
            while (SUCCEEDED(get->GetNextPacketSize(&n)) && n) {
                BYTE* b; DWORD fl; UINT64 q = 0; if (FAILED(get->GetBuffer(&b, &n, &fl, nullptr, &q))) { good = false; break; }
                double t = (fl & AUDCLNT_BUFFERFLAGS_TIMESTAMP_ERROR) || !q ? now - n / 48000. : q * 1e-7; if (t > now || t < now - .5) t = now - n / 48000.; packetAge = now - t; feed((const float*)b, n, t, fl & AUDCLNT_BUFFERFLAGS_SILENT); get->ReleaseBuffer(n); heard = quietTo = t + n / 48000.;
            }
            for (now = seconds(); now - heard > .06 && now - quietTo > .02; quietTo += .01) { static const float zero[960]{}; feed(zero, 480, quietTo, true); } // nobody plays anything: Windows sends nothing, that is silence
            if (now - looked > 1) { // once a second: is this still the right place to listen?
                looked = now; UINT32 pad; if (as == 2 && FAILED(c->GetCurrentPadding(&pad))) good = false; if (wanted == CLAUDE && !only) { DWORD p = claudeSpeaks(all.Get()); if (as == 1 ? p != pid : refused < 3 && (p || claudeRuns())) good = false; } if (as == 1 && only != 0 && only != pid) good = false;
                if (as == 2) { ComPtr<IMMDevice> d; if (FAILED(all->GetDefaultAudioEndpoint(eRender, eConsole, &d)) || idOf(d.Get()) != device) good = false; }
            }
        }
        c->Stop(); CloseHandle(e); return true;
    }
    static std::wstring idOf(IMMDevice* d) { LPWSTR s = nullptr; d->GetId(&s); std::wstring r = s ? s : L""; CoTaskMemFree(s); return r; }
    static bool claudeRuns() { // a window of the Claude app exists
        static double at = -9; static bool yes = false; if (seconds() - at < 3) return yes; at = seconds(); yes = false;
        EnumWindows([](HWND w, LPARAM) -> BOOL { wchar_t c[64]; if (IsWindowVisible(w) && GetClassNameW(w, c, 64) && !wcscmp(c, L"Chrome_WidgetWin_1")) { DWORD p; GetWindowThreadProcessId(w, &p); if (isClaude(p)) { yes = true; return FALSE; } } return TRUE; }, 0); return yes;
    }
};
