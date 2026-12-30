// Claude Talk. Idea and design: mikeoverbay. Copyright (c) 2026 mikeoverbay. MIT license, see LICENSE.
#pragma once
// If the words are known (someone sends them through the pipe, see README): words -> sounds -> mouth shapes. The sound then only gives the timing.
// Nothing of the text is saved; a sentence is forgotten once it is spoken.
#include <array>
#include <cstring>
#include <map>
#include <mutex>
#include <string>
#include "lips.h"

// One letter per sound:  a father  A cat  e bed  i sit  I see  o law  O go  u book  U blue  @ about  V cup  Y my  W now  X boy  E day  R her
//                        b p m  f v  s z  S she  Z measure  C chair  J job  r  t d n l  T thin  D this  k g  N sing  h w y
struct Sounding { char c; Shape first, last; int ms; };
static const Sounding soundings[] = {
    {'a',AA,AA,130},{'A',AA,AA,130},{'e',EH,EH,90},{'i',IY,IY,70},{'I',IY,IY,110},{'o',OH,OH,130},{'O',OH,UW,140},{'u',EH,EH,80},{'U',UW,UW,110},{'@',AA,AA,55},{'V',AA,AA,85},{'Y',AA,IY,160},{'W',AA,UW,165},{'X',OH,IY,175},{'E',EH,IY,140},{'R',SR,SR,110},
    {'b',MBP,MBP,65},{'p',MBP,MBP,85},{'m',MBP,MBP,70},{'f',FV,FV,95},{'v',FV,FV,60},{'s',SZ,SZ,100},{'z',SZ,SZ,80},{'S',SR,SR,110},{'Z',SR,SR,80},{'C',SR,SR,120},{'J',SR,SR,95},{'r',SR,SR,65},{'t',TL,TL,70},{'d',TL,TL,55},{'n',TL,TL,60},{'l',TL,TL,65},{'T',TL,TL,90},{'D',TL,TL,45},{'k',EH,EH,85},{'g',EH,EH,65},{'N',EH,EH,80},{'h',EH,EH,60},{'w',UW,UW,65},{'y',IY,IY,55} };
static const char* const known = // words that do not follow the rules
    "a @ i Y the D@ of Vv to tU and And in in is iz it it you yU that DAt was wVz for for on an are ar as Az with wiD his hiz they DE be bI at At one wVn have hAv this Dis from frVm or or had hAd by bY hot hat but bVt some sVm what wVt there Der we wI can kAn out Wt other VDR were wR all ol your yor when wen up Vp use yUz how hW said sed an An each IC she SI which wiC do dU their Der if if will wil way wE about @bWt many menI then Den them Dem would wud like lYk so sO these DIz her hR him him has hAz more mor could kud go gO come kVm did did my mY no nO who hU its its now nW people pIp@l made mEd over OvR than DAn first fRst been bin call kol oil Xl find fYnd long loN down dWn day dE get get may mE part part "
    "into intU any enI only OnlI very verI where wer after AftR also olsO well wel should Sud because bikoz does dVz here hIr put put again @gen great grEt through TrU two tU want want eye Y eyes Yz says sez thought Tot give giv live liv move mUv water wotR word wRd work wRk world wRld sure Sur okay OkE yes yes sorry sarI done dVn gone gon none nVn love lVv above @bVv enough inVf rough rVf though DO although olDO caught kot friend frend heart hart money mVnI month mVnT mother mVDR brother brVDR father faDR nothing nVTiN something sVmTiN once wVns ready redI head hed bread bred read rId says sez minute minit business biznis busy bizI build bild built bilt door dor floor flor four for five fYv six siks seven sev@n eight Et nine nYn ten ten three TrI hundred hVndrid thousand TWz@nd zero zIrO eleven ilev@n twelve twelv thirteen TRtIn twenty twentI thirty TRtI forty fortI fifty fiftI million mily@n point pXnt "
    "laugh lAf listen lis@n island Yl@nd answer AnsR half hAf talk tok walk wok hour WR honest anist color kVlR colour kVlR beautiful byUtif@l blood blVd flood flVd foot fut good gud look luk book buk took tuk wood wud shoe SU shoes SUz lose lUz whose hUz woman wum@n women wimin pretty pritI picture pikCR measure meZR machine m@SIn police p@lIs idea YdI@ area erI@ video vidIO audio odIO file fYl files fYlz code kOd claude klod ocean OS@n captain kApt@n voice vXs mouth mWT hello helO small smol notice nOtis noticed nOtist monitor mon@tR monitors mon@tRz laboratory lAbr@torI i'm Ym i'll Yl i've Yv i'd Yd don't dOnt won't wOnt can't kAnt it's its that's DAts let's lets you're yor we're wIr they're Der isn't iz@nt doesn't dVz@nt didn't did@nt there's Derz what's wVts he hI me mI us Vs our WR off of too tU new nU few fyU light lYt right rYt night nYt might mYt every evrI even Iv@n ever evR never nevR under VndR until Vntil open Op@n show SO shown SOn know nO known nOn own On low lO slow slO grow grO window windO follow falO ";
static const char* const rules[] = { // letters=sounds. ^ start of the word, $ its end. The first that fits counts, so long ones come first
    "^kn=n","^gn=n","^wr=r","^ps=s","^wh=w","^wa=wa","^qu=kw","^x=z","^y=y","^ph=f","^a$=@","^ex=eks","^re=ri","^be=bi","^de=di","^c'=k",
    "tion=S@n","ssion=S@n","sion=Z@n","cian=S@n","cious=S@s","tious=S@s","ture$=CR","tures$=CRz","ticed$=tist","sure$=ZR","ough=o","augh=o","eigh=E","igh=Y","tch=C","dge=J","sch=sk","que$=k","ous$=@s","able$=@b@l","ible$=@b@l","ment$=m@nt","ness$=nis","less$=lis","ally$=@lI","ing$=iN","ings$=iNz","ies$=Iz","ied$=Id","ying$=YiN",
    "ted$=tid","ded$=did","ed$=d","ses$=siz","ces$=siz","ges$=Jiz","ches$=Ciz","shes$=Siz","xes$=ksiz","le$=@l","les$=@lz","air=er","are$=er","ear=Ir","eer=Ir","ere$=Ir","ire=YR","ure=yur","our=or","oar=or","ore=or","oor=or","ar=ar","er=R","ir=R","ur=R","or=or",
    "all=ol","alk=ok","aw=o","au=o","ai=E","ay=E","ea=I","ee=I","ei=I","ey$=I","eu=yU","ew=U","ie=I","oa=O","oe$=O","oi=X","oy=X","oo=U","ou=W","ow$=O","ow=W","ue$=U","ui=U","old=Old","ost$=Ost","ind$=Ynd","ild$=Yld",
    "bb=b","cc=k","dd=d","ff=f","gg=g","ll=l","mm=m","nn=n","pp=p","rr=r","ss=s","tt=t","zz=z","ck=k","ch=C","sh=S","th=T","ph=f","gh=","ng=N","nk=Nk","wh=w","qu=kw","mb$=m","mn$=m","ce=s","ci=si","cy=sI","ge$=J","gi=Ji","gy=JI","y$=I","y=i","es$=z","e$=","s$=z",
    "a=A","b=b","c=k","d=d","e=e","f=f","g=g","h=h","i=i","j=J","k=k","l=l","m=m","n=n","o=a","p=p","q=k","r=r","s=s","t=t","u=V","v=v","w=w","x=ks","z=z","'=" };
static std::string soundsOf(const std::string& w) {
    static const std::map<std::string, std::string> dict = [] { std::map<std::string, std::string> m; const char* p = known; auto next = [&] { while (*p == ' ') p++; const char* a = p; while (*p && *p != ' ') p++; return std::string(a, p); }; for (;;) { std::string a = next(), b = next(); if (a.empty()) break; m[a] = b; } return m; }();
    if (auto i = dict.find(w); i != dict.end()) return i->second; std::string out; size_t n = w.size(); auto vowel = [&](size_t i) { return i < n && std::strchr("aeiouy", w[i]); }; auto cons = [&](size_t i) { return i < n && w[i] >= 'a' && w[i] <= 'z' && !vowel(i); };
    for (size_t i = 0; i < n;) {
        size_t s = n && w[n - 1] == 's' ? n - 1 : n; // cake, cakes, hoping: the vowel says its name
        if (vowel(i) && !(i && vowel(i - 1)) && cons(i + 1) && w[i + 1] != 'x' && w[i + 1] != 'r' && ((i + 3 == s && w[i + 2] == 'e') || (i + 5 == n && i && !w.compare(i + 2, 3, "ing")) || (i + 4 == n && !w.compare(i + 2, 2, "ed")))) { out += w[i] == 'a' ? 'E' : w[i] == 'e' ? 'I' : w[i] == 'o' ? 'O' : w[i] == 'u' ? 'U' : 'Y'; i++; continue; }
        size_t used = 1; for (const char* r : rules) { const char* e = std::strchr(r, '='); size_t a = r[0] == '^', z = e[-1] == '$', len = (size_t)(e - r) - a - z; if ((a && i) || (z && i + len != n) || i + len > n || std::strncmp(w.c_str() + i, r + a, len)) continue; out += e + 1; used = len; break; } i += used;
    }
    bool any = false; for (char c : out) any |= std::strchr("aAeiIoOuU@VYWXER", c) != nullptr; if (!any && out.size() > 1) out.insert(1, "@"); return out;
}
static std::string numberWords(unsigned long long v) {
    static const char* const ones[] = { "zero","one","two","three","four","five","six","seven","eight","nine","ten","eleven","twelve","thirteen","fourteen","fifteen","sixteen","seventeen","eighteen","nineteen" }; static const char* const tens[] = { "","","twenty","thirty","forty","fifty","sixty","seventy","eighty","ninety" };
    if (v < 20) return ones[v]; if (v < 100) return std::string(tens[v / 10]) + (v % 10 ? std::string(" ") + ones[v % 10] : ""); if (v < 1000) return std::string(ones[v / 100]) + " hundred" + (v % 100 ? " " + numberWords(v % 100) : "");
    if (v < 1000000) return numberWords(v / 1000) + " thousand" + (v % 1000 ? " " + numberWords(v % 1000) : ""); if (v < 1000000000) return numberWords(v / 1000000) + " million" + (v % 1000000 ? " " + numberWords(v % 1000000) : ""); return "many";
}
static std::vector<std::string> wordsOf(const std::string& t) { // lower case words; "," stands for a pause
    std::vector<std::string> o; std::string w; auto flush = [&] { while (!w.empty() && w.back() == '\'') w.pop_back(); if (!w.empty()) o.push_back(w); w.clear(); };
    for (size_t i = 0; i < t.size(); i++) {
        unsigned char c = t[i]; if (c == 0xE2 && i + 2 < t.size() && (unsigned char)t[i + 1] == 0x80 && ((unsigned char)t[i + 2] | 1) == 0x99) { c = '\''; i += 2; }
        if (std::isdigit(c)) { flush(); std::string d; while (i < t.size() && (std::isdigit((unsigned char)t[i]) || (t[i] == ',' && i + 1 < t.size() && std::isdigit((unsigned char)t[i + 1])))) { if (t[i] != ',') d += t[i]; i++; } i--; if (d.size() < 10) for (auto& q : wordsOf(numberWords(std::stoull(d)))) o.push_back(q); if (i + 2 < t.size() && t[i + 1] == '.' && std::isdigit((unsigned char)t[i + 2])) { o.push_back("point"); i++; } }
        else if (std::isalpha(c) || (c == '\'' && !w.empty())) w += (char)std::tolower(c); else { flush(); if (std::strchr(".,;:!?\n", c) && !o.empty() && o.back() != ",") o.push_back(","); }
    }
    flush(); return o;
}
static const float usualShape[SHAPES] = { .15f, .07f, .16f, .11f, .12f, .05f, .05f, .04f, .08f, .2f, .09f }; // how often each one is seen
// Finds where in the text the voice is now. Every 10 ms each place in the text gets a chance: could the voice be here, and does the sound fit?
struct Script {
    struct Place { Shape s; float stay; bool skip, start; }; // stay: chance to be still here in the next step. skip: may be left out. start: a word begins
    std::vector<Place> way; std::vector<float> p, q; std::mutex m; float trust = 0; int quiet = 0;
    void add(const std::string& text) {
        auto words = wordsOf(text); if (words.empty()) return; std::lock_guard g(m); if (way.size() > 20000) clear(); if (way.empty()) { way.push_back({ REST, .9f, false, false }); p = { 1 }; trust = .3f; quiet = 0; }
        for (auto& w : words) {
            if (w == ",") { way.back().stay = .96f; continue; } bool first = true;
            for (char c : soundsOf(w)) for (auto& s : soundings) if (s.c == c) { bool two = s.first != s.last; float ms = s.ms * (two ? .5f : 1.f) * .9f; way.push_back({ s.first, 1 - 10 / ms, false, first }); if (two) way.push_back({ s.last, 1 - 10 / ms, false, false }); first = false; break; }
            way.push_back({ REST, .5f, true, false });
        }
        p.resize(way.size(), 0.f);
    }
    void clear() { way.clear(); p.clear(); q.clear(); trust = 0; }
    void step(Lips& l) {
        std::lock_guard g(m); l.hinted = false; if (way.empty()) return; size_t n = way.size(); q.assign(n, 0.f); int starts = 0; for (auto& w : way) starts += w.start;
        float e[SHAPES]; for (int i = 0; i < SHAPES; i++) e[i] = std::pow((l.fit[i] + .01f) / usualShape[i], .7f);
        for (size_t i = 0; i < n; i++) if (p[i] > 1e-9f) {
            float stay = i + 1 == n ? 1 : way[i].stay, go = p[i] * (1 - stay); q[i] += p[i] * stay; if (i + 1 < n) { bool s = way[i + 1].skip && i + 2 < n; q[i + 1] += go * (s ? .15f : 1.f); if (s) q[i + 2] += go * .85f; }
        }
        float jump = l.ear.quiet ? 0 : 2e-4f / std::max(starts, 1), sum = 0, agree = 0; for (size_t i = 0; i < n; i++) { if (way[i].start) q[i] += jump; agree += q[i] * l.fit[way[i].s]; q[i] *= e[way[i].s]; sum += q[i]; }
        l.hint.fill(0); for (size_t i = 0; i < n; i++) { q[i] /= sum; l.hint[way[i].s] += q[i]; } p.swap(q);
        if (!l.ear.quiet) trust += (agree - trust) * .02f; l.hinted = trust > .22f; // the voice says something else: forget the text, trust the ear
        quiet = l.ear.quiet ? quiet + 1 : 0; if (quiet > 150 && p[n - 1] > .5f) clear();
    }
};
static bool markAt(const std::string& t, size_t i, size_t& eq, size_t& end) { if (t[i] != '{') return false; end = t.find('}', i); eq = t.find('=', i); return end != t.npos && eq != t.npos && eq < end && end - i < 200; }
static std::string marked(const std::string& t, bool shown) { std::string o; size_t eq, end; for (size_t i = 0; i < t.size(); i++) if (markAt(t, i, eq, end)) { o += shown ? t.substr(i + 1, eq - i - 1) : t.substr(eq + 1, end - eq - 1); i = end; } else o += t[i]; return o; } // {Una=Oona}: shown Una, spoken Oona
struct Pace { // when the voice reaches each place of a text, in seconds from its start. The whole sound is known, so the best way through the whole text is searched
    std::vector<float> at; std::vector<std::array<float, SHAPES>> fits; std::vector<float> when;
    void step(const Lips& l, double t) { fits.push_back(l.fit); when.push_back((float)t); }
    void find(const std::string& text) {
        Script s; s.add(text); size_t n = s.way.size(), T = fits.size(); at.clear(); if (!n || !T || n * T > 40000000) { fits.clear(); return; } std::vector<unsigned char> from(n * T); std::vector<float> a(n, -1e9f), b(n); a[0] = 0;
        for (size_t t = 0; t < T; t++) {
            float e[SHAPES]; for (int i = 0; i < SHAPES; i++) e[i] = .7f * std::log((fits[t][i] + .01f) / usualShape[i]); std::fill(b.begin(), b.end(), -1e9f);
            for (size_t i = 0; i < n; i++) if (a[i] > -1e8f) { auto put = [&](size_t j, float v) { if (j < n && v > b[j]) { b[j] = v; from[t * n + j] = (unsigned char)(j - i); } }; float stay = s.way[i].stay, go = a[i] + std::log(1 - stay); bool k = i + 2 < n && s.way[i + 1].skip; put(i, a[i] + std::log(stay)); put(i + 1, go + (k ? std::log(.15f) : 0)); if (k) put(i + 2, go + std::log(.85f)); }
            for (size_t i = 0; i < n; i++) b[i] += e[s.way[i].s]; a.swap(b);
        }
        at.assign(n, when.back()); size_t i = n - 1; if (a[i] < -1e8f) { at.clear(); fits.clear(); return; } for (size_t t = T; t-- > 0;) { at[i] = when[t]; i -= from[t * n + i]; } for (size_t j = n - 1; j-- > 0;) at[j] = std::min(at[j], at[j + 1]); fits.clear(); when.clear();
    }
    float of(const std::string& before) const { Script s; s.add(before); size_t k = s.way.size(); return at.empty() ? 0 : k < at.size() ? at[k] : at.back(); } // before: the text in front of the word we ask for
};
