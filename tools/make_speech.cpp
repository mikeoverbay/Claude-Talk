// Claude Talk. Idea and design: mikeoverbay. Copyright (c) 2026 mikeoverbay. MIT license, see LICENSE.
// Makes practice speech on this computer: every line of a text file spoken by a Windows voice, with the exact time of every mouth position (Windows writes those marks into the wav file itself, block EVNT).
//   make_speech voice lines.txt out        voice: 0 David, 1 Zira, 2 Mark.   writes out.wav (48000 Hz mono)
#include <windows.h>
#pragma warning(disable : 4996)
#include <sapi.h>
#include <sphelper.h>
#include <fstream>
#include <string>
#pragma comment(lib, "ole32")
#pragma comment(lib, "sapi")
int wmain(int n, wchar_t** a) {
    if (n < 4) return 1; if (FAILED(CoInitialize(nullptr))) return 2;
    const wchar_t* ids[] = { LR"(HKEY_LOCAL_MACHINE\SOFTWARE\Microsoft\Speech\Voices\Tokens\TTS_MS_EN-US_DAVID_11.0)", LR"(HKEY_LOCAL_MACHINE\SOFTWARE\Microsoft\Speech\Voices\Tokens\TTS_MS_EN-US_ZIRA_11.0)", LR"(HKEY_LOCAL_MACHINE\SOFTWARE\Microsoft\Speech_OneCore\Voices\Tokens\MSTTS_V110_enUS_MarkM)" };
    CComPtr<ISpVoice> v; CComPtr<ISpObjectToken> t; CComPtr<ISpStream> s; if (FAILED(v.CoCreateInstance(CLSID_SpVoice))) return 3;
    if (FAILED(SpGetTokenFromId(ids[_wtoi(a[1])], &t)) || FAILED(v->SetVoice(t))) { wprintf(L"no such voice\n"); return 4; }
    CSpStreamFormat f; f.AssignFormat(SPSF_48kHz16BitMono); std::wstring out = a[3]; if (FAILED(SPBindToFile((out + L".wav").c_str(), SPFM_CREATE_ALWAYS, &s, &f.FormatId(), f.WaveFormatExPtr()))) return 5;
    v->SetNotifyWin32Event(); v->SetOutput(s, FALSE); v->SetInterest(SPFEI(SPEI_VISEME), SPFEI(SPEI_VISEME)); std::ifstream in(a[2]); std::string line; int k = 0; ULONGLONG base = 0;
    while (std::getline(in, line)) {
        if (line.empty()) continue; std::wstring w(line.begin(), line.end()); v->SetRate((k * 7) % 5 - 1); k++; HRESULT hr = v->Speak(w.c_str(), SPF_IS_NOT_XML | SPF_ASYNC, nullptr); v->WaitUntilDone(INFINITE); if (FAILED(hr)) { wprintf(L"speak %08x\n", hr); return 6; }
        LARGE_INTEGER z{}; ULARGE_INTEGER p; s->Seek(z, STREAM_SEEK_CUR, &p); base = p.QuadPart;
    }
    v->SetOutput(nullptr, FALSE); s->Close(); wprintf(L"%d lines, %.1f s\n", k, base / 96000.);
}
