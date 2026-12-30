// Claude Talk. Idea and design: mikeoverbay. Copyright (c) 2026 mikeoverbay. MIT license, see LICENSE.
// The installer, one file with everything inside. It installs for the person who starts it, needs no administrator and downloads nothing. The same file, copied beside the program, is the uninstaller.
//   --uninstall            removes Claude Talk (also when the file is called "Uninstall Claude Talk.exe")
//   --quiet                no window and no questions; 0 done, 1 failed, 3 the face is open
//   --autostart            with --quiet: start the face together with Windows
//   --test folder          everything goes below this folder, also the Start menu, and registry.dat there takes the place of the registry. For tests: nothing of the real Windows is touched
//   --picture file.png     with --test: draws the window out of sight, presses Install and draws it again (file.png.done.png)
#define UNICODE
#define NOMINMAX
#include <windows.h>
#include <appmodel.h>
#include <commctrl.h>
#include <knownfolders.h>
#include <shlobj.h>
#include <shlwapi.h>
#include <wrl/client.h>
#include <algorithm>
#include <string>
#include <vector>
using std::min; using std::max;
#include <gdiplus.h>
#include "../version.h"
#pragma comment(lib, "user32")
#pragma comment(lib, "gdi32")
#pragma comment(lib, "gdiplus")
#pragma comment(lib, "ole32")
#pragma comment(lib, "shell32")
#pragma comment(lib, "shlwapi")
#pragma comment(lib, "advapi32")
#pragma comment(lib, "comctl32")
#pragma comment(linker, "\"/manifestdependency:type='win32' name='Microsoft.Windows.Common-Controls' version='6.0.0.0' processorArchitecture='*' publicKeyToken='6595b64144ccf1df' language='*'\"")
using Microsoft::WRL::ComPtr;
typedef std::wstring Text;

static const wchar_t* const FACE = L"Claude Talk.exe", * const GONE = L"Uninstall Claude Talk.exe", * const SETTINGS = L"Claude Talk.ini";
static const struct { int id; const wchar_t* name; } FILES[] = { { 101, FACE }, { 102, L"help.html" }, { 103, L"face.png" }, { 104, L"LICENSE.txt" }, { 105, L"call_words.py" }, { 106, L"make_video.bat" }, { 107, L"film_example.txt" } };
static const wchar_t* const RUN = L"Software\\Microsoft\\Windows\\CurrentVersion\\Run", * const APPS = L"Software\\Microsoft\\Windows\\CurrentVersion\\Uninstall\\Claude Talk", * const RUN_NAME = L"Claude Talk";
static const struct { const wchar_t* link, * file, * tip; } ENTRIES[] = { { L"Claude Talk.lnk", FACE, L"A green face that moves its mouth with Claude's voice" }, { L"Claude Talk Help.lnk", L"help.html", L"How to use Claude Talk" } };

static Text self, dir, menu, test, problem, remark; static HKEY root = HKEY_CURRENT_USER; static bool quiet = false;
enum { DONE = 0, FAILED_ = 1, OPEN = 3 };

static bool exists(const Text& p) { return GetFileAttributesW(p.c_str()) != INVALID_FILE_ATTRIBUTES; }
static bool same(const Text& a, const Text& b) { return CompareStringOrdinal(a.c_str(), -1, b.c_str(), -1, TRUE) == CSTR_EQUAL; }
static bool inside(const Text& p) { return p.size() > dir.size() + 1 && p[dir.size()] == L'\\' && same(p.substr(0, dir.size()), dir); }
static Text known(REFKNOWNFOLDERID id) { PWSTR p = nullptr; Text r; if (SUCCEEDED(SHGetKnownFolderPath(id, KF_FLAG_CREATE, nullptr, &p))) r = p; CoTaskMemFree(p); return r; }
static std::string inner(int id) { HRSRC r = FindResourceW(nullptr, MAKEINTRESOURCEW(id), RT_RCDATA); return r ? std::string((const char*)LockResource(LoadResource(nullptr, r)), SizeofResource(nullptr, r)) : std::string(); }
static std::string read(const Text& p) { std::string s; HANDLE h = CreateFileW(p.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr); if (h == INVALID_HANDLE_VALUE) return s; char b[65536]; DWORD n; while (ReadFile(h, b, sizeof b, &n, nullptr) && n) s.append(b, n); CloseHandle(h); return s; }
static bool write(const Text& p, const std::string& s) { HANDLE h = CreateFileW(p.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr); if (h == INVALID_HANDLE_VALUE) return false; DWORD n = 0; bool ok = WriteFile(h, s.data(), (DWORD)s.size(), &n, nullptr) && n == s.size(); CloseHandle(h); return ok; }
static bool inUse(const Text& p) { // a program that runs cannot be opened for writing. A virus scanner may hold it for a moment, so try again
    for (int i = 0; i < 10; i++, Sleep(100)) { HANDLE h = CreateFileW(p.c_str(), GENERIC_WRITE, 0, nullptr, OPEN_EXISTING, 0, nullptr); if (h != INVALID_HANDLE_VALUE) { CloseHandle(h); return false; } if (GetLastError() != ERROR_SHARING_VIOLATION && GetLastError() != ERROR_ACCESS_DENIED) return false; } return true;
}
static Text value(const wchar_t* key, const wchar_t* name) { wchar_t b[2000]; DWORD n = sizeof b; return RegGetValueW(root, key, name, RRF_RT_REG_SZ, nullptr, b, &n) ? Text() : Text(b); }
static bool put(const wchar_t* key, const wchar_t* name, const Text& v) { return !RegSetKeyValueW(root, key, name, REG_SZ, v.c_str(), (DWORD)(v.size() + 1) * 2); }
static bool put(const wchar_t* key, const wchar_t* name, DWORD v) { return !RegSetKeyValueW(root, key, name, REG_DWORD, &v, 4); }
static Text target(const Text& link) { ComPtr<IShellLinkW> s; ComPtr<IPersistFile> f; wchar_t b[2000] = L""; if (FAILED(CoCreateInstance(CLSID_ShellLink, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&s))) || FAILED(s.As(&f)) || FAILED(f->Load(link.c_str(), STGM_READ)) || FAILED(s->GetPath(b, 2000, nullptr, SLGP_RAWPATH))) return {}; return b; }
static bool makeLink(const Text& link, const Text& to, const wchar_t* tip) {
    ComPtr<IShellLinkW> s; ComPtr<IPersistFile> f; return SUCCEEDED(CoCreateInstance(CLSID_ShellLink, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&s))) && SUCCEEDED(s->SetPath(to.c_str())) && SUCCEEDED(s->SetWorkingDirectory(dir.c_str())) && SUCCEEDED(s->SetDescription(tip)) && SUCCEEDED(s->SetIconLocation((dir + L"\\" + FACE).c_str(), 0)) && SUCCEEDED(s.As(&f)) && SUCCEEDED(f->Save(link.c_str(), TRUE));
}
static int no(const Text& why, int code = FAILED_) { problem = why; return code; }

static int uninstall() { // exactly what install() made, and the settings the face wrote. Anything else in the folder stays, and then the folder stays too
    if (inUse(dir + L"\\" + FACE)) return no(L"Claude Talk is open. Close it first: click on the face and press Esc.", OPEN);
    for (auto& e : ENTRIES) { Text p = menu + L"\\" + e.link; if (exists(p) && inside(target(p))) DeleteFileW(p.c_str()); }
    if (same(value(RUN, RUN_NAME), L"\"" + dir + L"\\" + FACE + L"\"")) RegDeleteKeyValueW(root, RUN, RUN_NAME);
    bool all = true; auto away = [&](const Text& n) { Text p = dir + L"\\" + n; if (exists(p) && !DeleteFileW(p.c_str())) { all = false; problem = L"This file could not be removed:\n" + p; } };
    for (auto& f : FILES) { away(f.name); away(Text(f.name) + L".new"); } away(SETTINGS); away(Text(GONE) + L".new"); if (!all) return FAILED_;
    RegDeleteTreeW(root, APPS); RegDeleteKeyW(root, APPS);
    if (!same(self, dir + L"\\" + GONE)) { away(GONE); RemoveDirectoryW(dir.c_str()); return all ? DONE : FAILED_; }
    // this very file is still running: a command line waits until it is gone, removes it, and then the folder if it is empty
    wchar_t sys[MAX_PATH]; GetSystemDirectoryW(sys, MAX_PATH); SetEnvironmentVariableW(L"TALK_FILE", self.c_str()); SetEnvironmentVariableW(L"TALK_DIR", dir.c_str()); Text cmd = Text(sys) + L"\\cmd.exe";
    Text line = L"\"" + cmd + L"\" /d /s /c \"for /l %i in (1,1,30) do if exist \"%TALK_FILE%\" (del /f /q \"%TALK_FILE%\" >nul 2>nul & if exist \"%TALK_FILE%\" (ping -n 2 127.0.0.1 >nul) else rd \"%TALK_DIR%\" 2>nul)\"";
    STARTUPINFOW si{ sizeof si }; PROCESS_INFORMATION pi; if (!CreateProcessW(cmd.c_str(), line.data(), nullptr, nullptr, FALSE, CREATE_NO_WINDOW, nullptr, sys, &si, &pi)) return no(L"Only this file is left, please delete it:\n" + self); CloseHandle(pi.hThread); CloseHandle(pi.hProcess); return DONE;
}
static int install(bool autostart) {
    UINT32 n = 0; if (test.empty() && GetCurrentPackageFullName(&n, nullptr) != APPMODEL_ERROR_NO_PACKAGE) return no(L"Another app has started this file, and Windows would hide the installation inside that app. Please open it by double click in the Explorer.");
    if (dir.size() < 4 || menu.size() < 4) return no(L"Windows did not say where programs belong."); const bool fresh = !exists(dir + L"\\" + GONE);
    if (exists(dir + L"\\" + FACE) && inUse(dir + L"\\" + FACE)) return no(L"Claude Talk is open. Close it first: click on the face and press Esc. Then press Install again.", OPEN);
    if (int e = SHCreateDirectoryExW(nullptr, dir.c_str(), nullptr); e && e != ERROR_ALREADY_EXISTS && e != ERROR_FILE_EXISTS) return no(L"This folder could not be made:\n" + dir);
    std::vector<std::pair<Text, std::string>> all; for (auto& f : FILES) all.push_back({ dir + L"\\" + f.name, inner(f.id) }); all.push_back({ dir + L"\\" + GONE, read(self) }); DWORD bytes = 0; bool ok = true;
    for (auto& [p, s] : all) { bytes += (DWORD)s.size(); if (ok && (s.empty() || !write(p + L".new", s))) { ok = false; problem = L"This file could not be written:\n" + p; } }
    for (auto& [p, s] : all) { if (ok && !MoveFileExW((p + L".new").c_str(), p.c_str(), MOVEFILE_REPLACE_EXISTING)) { ok = false; problem = L"This file could not be replaced:\n" + p; } if (!ok) DeleteFileW((p + L".new").c_str()); }
    SHCreateDirectoryExW(nullptr, menu.c_str(), nullptr); remark.clear();
    for (auto& e : ENTRIES) { if (!ok) break; Text p = menu + L"\\" + e.link; if (exists(p) && !inside(target(p))) { remark = L"The Start menu already had an entry of this name. It was left as it is."; continue; } if (!makeLink(p, dir + L"\\" + e.file, e.tip)) { ok = false; problem = L"The entry in the Start menu could not be made."; } }
    Text un = L"\"" + dir + L"\\" + GONE + L"\" --uninstall" + (test.empty() ? L"" : L" --test \"" + test + L"\"");
    if (ok && !(put(APPS, L"DisplayName", L"Claude Talk") && put(APPS, L"DisplayVersion", L"" TALK_VERSION) && put(APPS, L"Publisher", L"" TALK_AUTHOR) && put(APPS, L"Comments", L"" TALK_IDEA) && put(APPS, L"URLInfoAbout", L"" TALK_HOME) && put(APPS, L"DisplayIcon", dir + L"\\" + FACE) && put(APPS, L"InstallLocation", dir) && put(APPS, L"UninstallString", un) && put(APPS, L"QuietUninstallString", un + L" --quiet") && put(APPS, L"EstimatedSize", bytes / 1024) && put(APPS, L"NoModify", 1) && put(APPS, L"NoRepair", 1))) { ok = false; problem = L"The entry under Apps could not be made."; }
    if (ok && autostart && !put(RUN, RUN_NAME, L"\"" + dir + L"\\" + FACE + L"\"")) remark = L"Starting together with Windows could not be switched on. The menu of the face has the same switch.";
    if (!ok) { if (fresh) { Text why = problem; uninstall(); problem = why; } return FAILED_; } return DONE;
}

// ---- the window ----
static HWND win, checkBox, button, instructions, state, place; static HFONT big, bold, normal; static bool installed = false; static int dpi = 96; static Gdiplus::Bitmap* face = nullptr;
static int px(int v) { return MulDiv(v, dpi, 96); }
static HFONT font(int size, int weight) { return CreateFontW(-px(size), 0, 0, 0, weight, 0, 0, 0, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, L"Segoe UI"); }
static HWND part(const wchar_t* kind, const Text& s, DWORD style, int x, int y, int w, int h, int id, HFONT f, DWORD ex = 0) { HWND c = CreateWindowExW(ex, kind, s.c_str(), WS_CHILD | WS_VISIBLE | style, px(x), px(y), px(w), px(h), win, (HMENU)(INT_PTR)id, GetModuleHandleW(nullptr), nullptr); SendMessageW(c, WM_SETFONT, (WPARAM)f, TRUE); return c; }
static Text license() { // each paragraph as one line, the window breaks it where it fits
    std::string s = inner(104), o; std::erase(s, '\r'); while (!s.empty() && s.back() == '\n') s.pop_back(); for (size_t i = 0; i < s.size(); i++) if (s[i] != '\n') o += s[i]; else if (i + 1 < s.size() && s[i + 1] == '\n') { o += "\r\n\r\n"; i++; } else o += ' '; return Text(o.begin(), o.end());
}
static void build() {
    big = font(32, FW_SEMIBOLD); bold = font(19, FW_SEMIBOLD); normal = font(15, FW_NORMAL); const int X = 280, W = 490;
    part(L"STATIC", L"Claude Talk", 0, X, 16, W, 44, 20, big); part(L"STATIC", L"" TALK_IDEA, 0, X, 62, W, 27, 21, bold); part(L"STATIC", L"" TALK_COPYRIGHT L"   Version " TALK_VERSION, 0, X, 90, W, 22, 22, normal);
    part(L"SysLink", L"<a>" TALK_HOME L"</a>", WS_TABSTOP, X, 112, W, 22, 13, normal);
    part(L"STATIC", L"A face of green light whose mouth moves with Claude's voice. A private hobby project, not made by Anthropic.", 0, X, 142, W, 42, 23, normal);
    part(L"EDIT", license(), WS_VSCROLL | WS_TABSTOP | ES_MULTILINE | ES_READONLY, X, 192, W, 134, 10, normal, WS_EX_CLIENTEDGE);
    state = part(L"STATIC", L"The instructions will be in the Start menu under \"Claude Talk Help\". Claude Talk is installed only for you, into", SS_NOPREFIX, X, 338, W, 44, 24, normal); place = part(L"STATIC", dir, SS_NOPREFIX | SS_PATHELLIPSIS, X, 384, W, 24, 25, normal);
    checkBox = part(L"BUTTON", L"Start the face together with Windows", BS_AUTOCHECKBOX | WS_TABSTOP, X, 426, W, 26, 11, normal);
    instructions = part(L"BUTTON", L"Open the instructions", WS_TABSTOP, X, 464, 200, 36, 12, normal); ShowWindow(instructions, SW_HIDE); button = part(L"BUTTON", L"Install", BS_DEFPUSHBUTTON | WS_TABSTOP, X + W - 200, 464, 200, 36, IDOK, normal); SetFocus(button);
}
static void open(const Text& f) { if (!test.empty()) { printf("would open %ls\n", f.c_str()); return; } ShellExecuteW(win, L"open", (dir + L"\\" + f).c_str(), nullptr, dir.c_str(), SW_SHOWNORMAL); }
static void home() { if (!test.empty()) printf("would open " TALK_HOME "\n"); else ShellExecuteW(win, L"open", L"" TALK_HOME, nullptr, nullptr, SW_SHOWNORMAL); }
static void press() {
    if (installed) { open(FACE); DestroyWindow(win); return; } EnableWindow(button, FALSE); HCURSOR was = SetCursor(LoadCursorW(nullptr, IDC_WAIT)); int r = install(SendMessageW(checkBox, BM_GETCHECK, 0, 0) == BST_CHECKED); SetCursor(was); EnableWindow(button, TRUE);
    if (r) { if (test.empty()) MessageBoxW(win, problem.c_str(), L"Claude Talk Setup", MB_ICONWARNING); else printf("%ls\n", problem.c_str()); SetFocus(button); return; }
    installed = true; SetWindowTextW(state, (L"Installed. You find \"Claude Talk\" and \"Claude Talk Help\" in the Start menu. To remove it: Windows Settings, Apps." + (remark.empty() ? L"" : L"\n" + remark)).c_str()); ShowWindow(checkBox, SW_HIDE); ShowWindow(place, SW_HIDE); SetWindowPos(state, nullptr, 0, 0, px(490), px(84), SWP_NOMOVE | SWP_NOZORDER); ShowWindow(instructions, SW_SHOW); SetWindowTextW(button, L"Start Claude Talk"); SetFocus(button);
}
static LRESULT CALLBACK proc(HWND w, UINT m, WPARAM a, LPARAM b) {
    switch (m) {
    case WM_CREATE: win = w; build(); return 0;
    case WM_COMMAND: if (LOWORD(a) == IDOK) press(); if (LOWORD(a) == IDCANCEL) DestroyWindow(w); if (LOWORD(a) == 12) open(L"help.html"); return 0;
    case WM_NOTIFY: { auto* h = (NMHDR*)b; if (h->idFrom == 13 && (h->code == NM_CLICK || h->code == NM_RETURN)) home(); return 0; }
    case WM_CTLCOLORSTATIC: SetBkColor((HDC)a, RGB(255, 255, 255)); return (LRESULT)GetStockObject(WHITE_BRUSH);
    case WM_PRINTCLIENT: case WM_PAINT: { PAINTSTRUCT p; HDC d = m == WM_PAINT ? BeginPaint(w, &p) : (HDC)a; RECT r; GetClientRect(w, &r); r.right = px(256); FillRect(d, &r, (HBRUSH)GetStockObject(BLACK_BRUSH)); if (face) { Gdiplus::Graphics g(d); g.SetInterpolationMode(Gdiplus::InterpolationModeHighQualityBicubic); int W = px(240), H = W * 600 / 430; g.DrawImage(face, Gdiplus::Rect(px(8), (r.bottom - H) / 2, W, H), 22, 0, 430, 600, Gdiplus::UnitPixel); } if (m == WM_PAINT) EndPaint(w, &p); return 0; }
    case WM_DESTROY: PostQuitMessage(0); return 0;
    }
    return DefWindowProcW(w, m, a, b);
}
static void picture(const Text& to) { RECT r; GetWindowRect(win, &r); RedrawWindow(win, nullptr, nullptr, RDW_INVALIDATE | RDW_UPDATENOW | RDW_ALLCHILDREN); HDC s = GetDC(nullptr), d = CreateCompatibleDC(s); HBITMAP b = CreateCompatibleBitmap(s, r.right - r.left, r.bottom - r.top); HGDIOBJ o = SelectObject(d, b); PrintWindow(win, d, 2); SelectObject(d, o); { Gdiplus::Bitmap p(b, nullptr); const CLSID png = { 0x557cf406, 0x1a04, 0x11d3, { 0x9a, 0x73, 0x00, 0x00, 0xf8, 0x1e, 0xf3, 0x2e } }; p.Save(to.c_str(), &png, nullptr); } DeleteObject(b); DeleteDC(d); ReleaseDC(nullptr, s); }
static void show(const Text& pic) {
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_SYSTEM_AWARE); dpi = GetDpiForSystem(); INITCOMMONCONTROLSEX ic{ sizeof ic, ICC_STANDARD_CLASSES | ICC_LINK_CLASS }; InitCommonControlsEx(&ic); ULONG_PTR gdi; Gdiplus::GdiplusStartupInput gi; Gdiplus::GdiplusStartup(&gdi, &gi, nullptr); std::string f = inner(103); ComPtr<IStream> s; s.Attach(SHCreateMemStream((const BYTE*)f.data(), (UINT)f.size())); face = Gdiplus::Bitmap::FromStream(s.Get());
    WNDCLASSW c{}; c.lpfnWndProc = proc; c.hInstance = GetModuleHandleW(nullptr); c.lpszClassName = L"ClaudeTalkSetup"; c.hbrBackground = (HBRUSH)GetStockObject(WHITE_BRUSH); c.hCursor = LoadCursorW(nullptr, IDC_ARROW); c.hIcon = LoadIconW(c.hInstance, MAKEINTRESOURCEW(1)); RegisterClassW(&c); const DWORD style = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX | WS_CLIPCHILDREN;
    RECT r{ 0, 0, px(790), px(516) }, work; AdjustWindowRectExForDpi(&r, style, FALSE, 0, dpi); SystemParametersInfoW(SPI_GETWORKAREA, 0, &work, 0); int W = r.right - r.left, H = r.bottom - r.top; bool out = !pic.empty(); HWND w = CreateWindowExW(out ? WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE : 0, c.lpszClassName, L"Claude Talk Setup", style, out ? -9000 : (work.left + work.right - W) / 2, out ? -9000 : (work.top + work.bottom - H) / 2, W, H, nullptr, nullptr, c.hInstance, nullptr);
    ShowWindow(w, out ? SW_SHOWNOACTIVATE : SW_SHOW); if (out) { UpdateWindow(w); picture(pic); SendMessageW(button, BM_CLICK, 0, 0); picture(pic + L".done.png"); SendMessageW(instructions, BM_CLICK, 0, 0); HWND l = GetDlgItem(w, 13); SendMessageW(l, WM_LBUTTONDOWN, MK_LBUTTON, MAKELPARAM(px(30), px(9))); SendMessageW(l, WM_LBUTTONUP, 0, MAKELPARAM(px(30), px(9))); SendMessageW(button, BM_CLICK, 0, 0); }
    MSG m; while (GetMessageW(&m, nullptr, 0, 0) > 0) if (!IsDialogMessageW(w, &m)) { TranslateMessage(&m); DispatchMessageW(&m); } delete face; Gdiplus::GdiplusShutdown(gdi);
}
int main() {
    int n; LPWSTR* a = CommandLineToArgvW(GetCommandLineW(), &n); wchar_t me[4000]; GetModuleFileNameW(nullptr, me, 4000); self = me; bool away = same(self.substr(self.find_last_of(L'\\') + 1), GONE), autostart = false; Text pic; if (FAILED(CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED))) return FAILED_;
    for (int i = 1; i < n; i++) { Text s = a[i]; if (s == L"--uninstall") away = true; else if (s == L"--quiet") quiet = true; else if (s == L"--autostart") autostart = true; else if (s == L"--test" && i + 1 < n) { wchar_t b[4000]; GetFullPathNameW(a[++i], 4000, b, nullptr); test = b; while (test.size() > 3 && test.back() == L'\\') test.pop_back(); } else if (s == L"--picture" && i + 1 < n) pic = a[++i]; else return FAILED_; }
    if (!pic.empty() && test.empty()) return FAILED_;
    if (test.empty()) { dir = known(FOLDERID_UserProgramFiles); menu = known(FOLDERID_Programs); if (dir.empty() || menu.empty()) dir.clear(); else dir += L"\\Claude Talk"; }
    else { SHCreateDirectoryExW(nullptr, test.c_str(), nullptr); dir = test + L"\\Programs\\Claude Talk"; menu = test + L"\\Start Menu"; if (LSTATUS e = RegLoadAppKeyW((test + L"\\registry.dat").c_str(), &root, KEY_ALL_ACCESS, 0, 0)) { printf("registry.dat: error %ld\n", e); return FAILED_; } }
    if (!away && !quiet) { show(pic); return installed ? DONE : FAILED_; }
    if (away && dir.empty()) return FAILED_;
    if (away && !quiet && MessageBoxW(nullptr, L"Remove Claude Talk from this PC?\n\nThe program, its help, its settings and its entries in the Start menu go away. Files of your own stay.", L"Claude Talk", MB_YESNO | MB_ICONQUESTION) != IDYES) return FAILED_;
    int r = away ? uninstall() : install(autostart); const Text say = r ? problem : away ? Text(L"Claude Talk is removed.") : L"Claude Talk is installed. " + remark;
    if (quiet) { printf("%ls\n", say.c_str()); fflush(stdout); } else MessageBoxW(nullptr, say.c_str(), L"Claude Talk", r ? MB_ICONWARNING : MB_ICONINFORMATION); return r;
}
