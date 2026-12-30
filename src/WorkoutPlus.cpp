// Workout Plus by OfficerDoofy: a realistic program for the treadmill and the exercise bike (level 3).
// GTA VI 1.0.2.1, VISE plugin. Changes some numbers of the gym's script in memory, never a file.
#include <vise.hpp>
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <atomic>
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <cstring>

namespace {
constexpr char NAME[] = "workout-plus", VERSION[] = "0.1.0";
constexpr uint32_t SCRIPT = 0x9EDAAB12u, SCRIPT_SIZE = 2350285u;  // the script with the gym in it
constexpr uint64_t CODE = 0x180;                                  // its code starts here
// The game's program for level 3 is a list of 11 parts {speed, seconds}: slow, medium, fast, slow, fast, slow ...
// The first four are slow, medium, fast and slow, just what is needed: they get new times and the other seven are skipped.
// How fast you get tired: the game has a rate for each level while the button is down, one for all levels while it is up
// and a much higher one when you are not at the right speed. Level 3 now has one rate of its own for all three. Levels 1
// and 2 stay as they are.
enum What : uint8_t { FIXED, SEC0, SEC1, SEC2, SEC3, RATE };
struct Site { uint8_t machine; What what; uint32_t at; uint8_t len, hole; uint64_t hash; uint8_t put[128]; }; // in the order they are written
constexpr Site SITES[] = {
    {0, FIXED, 0x16754D, 6, 0, 0xE542EADDF2421FCAull, {0x2C, 0x95, 0x1C, 0xF1, 0xA7, 0xB6}},
    {0, SEC0, 0x1674AB, 6, 2, 0x8D3B5A8ED08B00EAull, {0xF6, 0xC2, 0x85, 0x94, 0xA7, 0xB6}},
    {0, SEC1, 0x1674D5, 6, 2, 0x8DDE9A8ED115CEFAull, {0xF6, 0xC2, 0x85, 0x94, 0xA7, 0xB6}},
    {0, SEC2, 0x1674FF, 6, 2, 0x906B778ED340CBC1ull, {0xF6, 0xC2, 0x85, 0x94, 0xA7, 0xB6}},
    {0, SEC3, 0x167529, 6, 2, 0x906B778ED340CBC1ull, {0xF6, 0xC2, 0x85, 0x94, 0xA7, 0xB6}},
    {0, RATE, 0x14115B, 105, 48, 0x1A802E666F5F82D3ull, {0x7A, 0x08, 0xFB, 0x3C, 0x19, 0xF1, 0x20, 0xA6, 0x58, 0x7A, 0x08, 0xFB, 0x3C, 0x19, 0xF1, 0x57, 0x14, 0x86, 0x34, 0x20, 0xA6, 0x96, 0x7A, 0x08, 0xF6, 0xC2, 0x9A, 0x8B, 0xF8, 0xF6, 0x69, 0x19, 0xD9, 0x7A, 0x08, 0xF6, 0xC2, 0x85, 0x94, 0x47, 0xF6, 0x69, 0x19, 0x80, 0x7A, 0x08, 0xF6, 0xC2, 0x85, 0x94, 0xA7, 0xB6, 0x69, 0x19, 0x2B, 0x7A, 0x08, 0xFB, 0x3C, 0x19, 0xF1, 0x57, 0x14, 0x86, 0x34, 0x20, 0xA6, 0x68, 0x7A, 0x08, 0xF6, 0xC2, 0x85, 0x94, 0x27, 0xF6, 0xE4, 0x37, 0x71, 0xF1, 0x2C, 0x95, 0xD1, 0x94, 0xA7, 0xB6, 0x7A, 0x08, 0xFB, 0x3C, 0x19, 0xF1, 0x57, 0x14, 0x86, 0x34, 0x20, 0xA6, 0x37, 0x2C, 0x95, 0x9C, 0x94, 0xA7, 0xB6}},
    {0, FIXED, 0x14109D, 6, 0, 0x31C629B9C99C9CC7ull, {0x09, 0xA1, 0x5A, 0x94, 0xA7, 0xB6}},
    {0, FIXED, 0x1410AF, 6, 0, 0x150D3BDCFDAEE4DCull, {0x2D, 0x6E, 0x40, 0x94, 0xA7, 0xB6}},
    {0, FIXED, 0x1411D9, 6, 0, 0x6CCE88B753D19C03ull, {0x9A, 0xAE, 0xEB, 0x0F, 0x3C, 0x2D}},
    {0, FIXED, 0x1411F1, 6, 0, 0x75374FB81EA291AFull, {0x6A, 0xF2, 0x73, 0x0F, 0x3C, 0x2D}},
    {0, FIXED, 0x16749C, 3, 0, 0xE060311AB42664E4ull, {0xB9, 0x3E, 0x11}},
    {1, FIXED, 0x171468, 6, 0, 0xE542EADDF2421FCAull, {0x2C, 0x95, 0x1C, 0xF1, 0xA7, 0xB6}},
    {1, SEC0, 0x1713C6, 6, 2, 0x8D3B5A8ED08B00EAull, {0xF6, 0xC2, 0x85, 0x94, 0xA7, 0xB6}},
    {1, SEC1, 0x1713F0, 6, 2, 0x8DDE9A8ED115CEFAull, {0xF6, 0xC2, 0x85, 0x94, 0xA7, 0xB6}},
    {1, SEC2, 0x17141A, 6, 2, 0x8DDE9A8ED115CEFAull, {0xF6, 0xC2, 0x85, 0x94, 0xA7, 0xB6}},
    {1, SEC3, 0x171444, 6, 2, 0x906B778ED340CBC1ull, {0xF6, 0xC2, 0x85, 0x94, 0xA7, 0xB6}},
    {1, RATE, 0x11E7EF, 115, 44, 0x65E658FE1308F97Dull, {0x7A, 0x08, 0xFB, 0x3C, 0x41, 0xF1, 0x20, 0xA6, 0xCC, 0x7A, 0x08, 0xFB, 0x3C, 0x41, 0xF1, 0x57, 0x14, 0x86, 0x34, 0x20, 0xA6, 0xFA, 0x7A, 0x08, 0x7C, 0xBA, 0x69, 0x19, 0x15, 0x7A, 0x08, 0xF6, 0xC2, 0x85, 0x94, 0x47, 0xF6, 0x69, 0x19, 0xBC, 0x7A, 0x08, 0xF6, 0xC2, 0x85, 0x94, 0xA7, 0xB6, 0x69, 0x19, 0x67, 0x7A, 0x08, 0xFB, 0x3C, 0x41, 0xF1, 0x57, 0x14, 0x86, 0x34, 0x20, 0xA6, 0x68, 0x7A, 0x08, 0xF6, 0xC2, 0x85, 0x94, 0x27, 0xF6, 0x69, 0x19, 0xEF, 0x7A, 0x08, 0xFB, 0x3C, 0x41, 0xF1, 0x20, 0xA6, 0x30, 0x7A, 0x08, 0xFB, 0x3C, 0x41, 0xF1, 0x57, 0x14, 0x86, 0x34, 0x20, 0xA6, 0x6D, 0x69, 0x19, 0x1A, 0x7A, 0x08, 0xF6, 0xC2, 0x47, 0xC9, 0xFA, 0x6D, 0xE4, 0x37, 0x6D, 0xF1, 0x69, 0x19, 0xD5}},
    {1, FIXED, 0x11E7B7, 6, 0, 0x46DB02532889DA82ull, {0xE3, 0x21, 0x60, 0x94, 0xA7, 0xB6}},
    {1, FIXED, 0x11E7D7, 6, 0, 0xE6CAF7FF9A703163ull, {0x09, 0xA1, 0x48, 0x94, 0xA7, 0xB6}},
    {1, FIXED, 0x11E7E9, 6, 0, 0x73E9ABEEC11922D4ull, {0x2D, 0x6E, 0x36, 0x94, 0xA7, 0xB6}},
    {1, FIXED, 0x1713B7, 3, 0, 0xE060311AB42664E4ull, {0xB9, 0x3E, 0x11}},
};
constexpr int N = int(sizeof SITES / sizeof SITES[0]);
constexpr float GAME_SECONDS[2] = {78, 86};            // how long the game's own level 3 takes
constexpr float TIRED_AFTER[2] = {80, 60};             // the game: seconds until you are worn out, at rate 1
constexpr float TIRED_AT_END = 0.6f;                  // the long hard part must be possible: this tired after it, 1 = worn out
const char* const MACHINE[2] = {"treadmill", "bike"};

vise::Host g_host{nullptr};
int g_length = 150, g_part[4] = {20, 20, 50, 10};
float g_sec[2][4], g_rate[2];
uint8_t g_was[N][128];
std::atomic<bool> g_stop{false};
HANDLE g_thread = nullptr;

void say(const char* fmt, ...) {
    char b[400]; va_list a; va_start(a, fmt); int n = vsnprintf(b, sizeof b, fmt, a); va_end(a);
    if (n > 0) g_host.log(VISE_LOG_INFO, std::string_view(b, size_t(n) < sizeof b ? size_t(n) : sizeof b - 1));
}
bool rd(uint64_t a, void* out, size_t n) {
    SIZE_T got = 0;
    return a > 0x10000 && ReadProcessMemory(GetCurrentProcess(), reinterpret_cast<const void*>(a), out, n, &got) && got == n;
}
bool wr(uint64_t a, const void* in, size_t n) {
    SIZE_T put = 0;
    return a > 0x10000 && WriteProcessMemory(GetCurrentProcess(), reinterpret_cast<void*>(a), in, n, &put) && put == n;
}
template <class T> T get(uint64_t a) { T v{}; if (!rd(a, &v, sizeof v)) v = T{}; return v; }

void settings() {
    char path[MAX_PATH]; HMODULE me = nullptr;
    if (GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, reinterpret_cast<const char*>(&settings), &me)) {
        DWORD n = GetModuleFileNameA(me, path, sizeof path);
        if (n > 4 && n < sizeof path) {
            memcpy(path + n - 4, ".ini", 5);
            auto one = [&](const char* name, int& v, int lo, int hi) { int x = int(GetPrivateProfileIntA("Workout", name, v, path)); v = x < lo ? lo : x > hi ? hi : x; };
            one("Length", g_length, 50, 400);
            one("WarmUp", g_part[0], 1, 100);
            one("Medium", g_part[1], 1, 100);
            one("Max", g_part[2], 1, 100);
            one("CoolDown", g_part[3], 1, 100);
        }
    }
    const float sum = float(g_part[0] + g_part[1] + g_part[2] + g_part[3]);
    for (int m = 0; m < 2; ++m) {
        for (int i = 0; i < 4; ++i) g_sec[m][i] = GAME_SECONDS[m] * float(g_length) / 100 * float(g_part[i]) / sum;
        g_rate[m] = TIRED_AT_END * TIRED_AFTER[m] / (g_sec[m][1] + g_sec[m][2]);
        if (g_rate[m] > 2.5f) g_rate[m] = 2.5f; // never harder than the game
    }
}
uint64_t fnv(const uint8_t* p, size_t n) {
    uint64_t x = 0xCBF29CE484222325ull;
    for (size_t i = 0; i < n; ++i) x = (x ^ p[i]) * 0x100000001B3ull;
    return x;
}
void make(const Site& t, uint8_t* to) { // the new instructions, with the number where it belongs
    memcpy(to, t.put, t.len);
    if (t.what == FIXED) return;
    const float f = t.what == RATE ? g_rate[t.machine] : g_sec[t.machine][t.what - SEC0];
    uint32_t v;
    memcpy(&v, &f, 4);
    for (uint32_t i = 0; i < 4; ++i) to[t.hole + i] = uint8_t(uint8_t((v >> (8 * i)) & 255) * 0x65u) ^ uint8_t(0x85u ^ (0x11u * i));
}
enum { OTHER, GAME, OURS };
int state(uint64_t script) {
    if (get<uint32_t>(script + 0x10) != SCRIPT || get<uint32_t>(script + 0xF8) != SCRIPT_SIZE || get<uint64_t>(script + 0xE8) != script + CODE) return OTHER;
    int game = 0, ours = 0;
    for (const Site& t : SITES) {
        uint8_t b[128], w[128];
        if (!rd(script + CODE + t.at, b, t.len)) return OTHER;
        make(t, w);
        if (!memcmp(b, w, t.len)) ++ours;
        else if (fnv(b, t.len) == t.hash) ++game;
    }
    return ours == N ? OURS : game + ours == N ? GAME : OTHER;
}
uint64_t search() { // a script file lies at a round address
    MEMORY_BASIC_INFORMATION m{};
    for (uint64_t a = 0x10000; !g_stop && VirtualQuery(reinterpret_cast<void*>(a), &m, sizeof m) == sizeof m;) {
        const uint64_t from = reinterpret_cast<uint64_t>(m.BaseAddress), to = from + m.RegionSize;
        if (to <= a) break;
        if (m.State == MEM_COMMIT && m.Type != MEM_IMAGE && !(m.Protect & (PAGE_GUARD | PAGE_NOACCESS | PAGE_NOCACHE | PAGE_WRITECOMBINE)))
            for (uint64_t b = (from + 0xFFFF) & ~0xFFFFull; b + 0x1000 <= to && !g_stop; b += 0x10000)
                if (get<uint32_t>(b + 0x10) == SCRIPT && state(b) != OTHER) return b;
        a = to;
    }
    return 0;
}
bool put(uint64_t script) {
    for (int i = 0; i < N; ++i) if (!rd(script + CODE + SITES[i].at, g_was[i], SITES[i].len)) return false;
    for (const Site& t : SITES) {
        uint8_t w[128];
        make(t, w);
        if (!wr(script + CODE + t.at, w, t.len)) return false;
    }
    return state(script) == OURS;
}
void take_back(uint64_t script) {
    for (int i = N; i-- > 0;) wr(script + CODE + SITES[i].at, g_was[i], SITES[i].len);
}
void nap(int ms) { for (; ms > 0 && !g_stop; ms -= 50) Sleep(50); }
DWORD WINAPI work(void*) {
    uint64_t script = 0;
    bool failed = false, have = false;
    while (!g_stop) {
        if (!script) {
            script = search();
            have = false;
            nap(script ? 1500 : 4000); // not while the game still loads it
            continue;
        }
        const int st = state(script);
        if (st == OTHER) { script = 0; continue; }
        if (st == GAME && !failed) {
            if (put(script)) { have = true; say("%s: treadmill and bike, level 3: new program is in", NAME); }
            else { take_back(script); failed = true; say("%s: the program could not be written", NAME); }
        }
        nap(1000);
    }
    if (script && have && state(script) == OURS) take_back(script);
    return 0;
}
} // namespace

VISE_PLUGIN_ENTRY(const vise_host_api_v1* host, vise_plugin_info_v1* info) {
    const vise::Host api(host);
    if (const auto st = api.check(); st != VISE_OK) return st;
    if (g_host) return VISE_ERR_ALREADY_REGISTERED;
    if (const auto st = vise::fill_info(info, NAME, VERSION, "OfficerDoofy"); st != VISE_OK) return st;
    g_host = api;
    settings();
    say("%s: v%s loaded, length %d%%", NAME, VERSION, g_length);
    for (int m = 0; m < 2; ++m) say("%s: %s: %.0f s slow, %.0f s medium, %.0f s fast, %.0f s slow, tired rate %.2f", NAME, MACHINE[m], g_sec[m][0], g_sec[m][1], g_sec[m][2], g_sec[m][3], g_rate[m]);
    g_stop = false;
    g_thread = CreateThread(nullptr, 0, &work, nullptr, 0, nullptr);
    return VISE_OK;
}
VISE_PLUGIN_SHUTDOWN(const vise_host_api_v1* host) {
    if (!g_host || g_host.get() != host) return;
    g_stop = true;
    if (g_thread) { WaitForSingleObject(g_thread, 5000); CloseHandle(g_thread); g_thread = nullptr; }
    g_host = vise::Host{nullptr};
}
