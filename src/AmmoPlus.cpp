// Ammo Plus by OfficerDoofy: carry more ammo.
// GTA VI 1.0.2.1, VISE plugin. Where the game keeps an item's record was learned from VISE (MIT).
#include <vise.hpp>
#include <vise_game.hpp>
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <atomic>

namespace {
constexpr char NAME[] = "ammo-plus", VERSION[] = "0.1.1";
constexpr uint32_t AMMO_SLOT = 0xB0117842u;    // SLOTID_AMMO: the ammo you carry
constexpr uint32_t BUILD = 0x6AF783D4u;       // the build stamp of 1.0.2.1, the same in every port
constexpr uint64_t RVA_ITEMS = 0x0ABB75A0u, RVA_LOOKUP = 0x03339ED0u;
constexpr uint8_t LOOKUP[] = {0x48, 0x83, 0xEC, 0x28, 0x48, 0x85, 0xD2, 0x75, 0x19, 0x48, 0x8B, 0x05, 0xC0, 0xD6, 0x87, 0x07};
constexpr uint64_t N_INV_ID = 0x5C09919CEC2DCB5Dull, N_QTY = 0x0368842118780FA2ull;

struct Known { uint32_t key; int64_t game; const char* name; };
constexpr Known AMMO[] = {   // every kind of ammo and the game's own limit
    {0x03B11851u, 8, ""},
    {0x0D05319Fu, 300, "rifle"},
    {0x0FBFDA6Fu, 200, ""},
    {0x171F0CF9u, 6, ""},
    {0x2144350Eu, 5, "grenade"},
    {0x30240037u, 300, ""},
    {0x3DF292D0u, 100, ""},
    {0x4B38F8A1u, 12, ""},
    {0x4C98087Bu, 80, "sniper"},
    {0x5633F9D5u, 5, "molotov"},
    {0x57BD498Fu, 12, ""},
    {0x64356159u, 100, "revolver"},
    {0x67E45803u, 5, ""},
    {0x6AA1343Fu, 200, "mg"},
    {0x6C7D23B8u, 300, "smg"},
    {0x6D3194F3u, 8, ""},
    {0x743D4F54u, 100, "pistol"},
    {0x785B097Bu, 10, ""},
    {0x7BCB8955u, 120, ""},
    {0x7EE6CAA1u, 12, ""},
    {0x8328416Bu, 80, ""},
    {0x90083D3Bu, 100, "shotgun"},
    {0x96A68870u, 5, ""},
    {0x9AAA64ACu, 5, "flashbang"},
    {0x9FC5C882u, 300, "minigun"},
    {0xC2A7045Au, 100, ""},
    {0xF84B15C2u, 5, ""},
};
constexpr int64_t FEW = 12;  // up to this many: grenades, rockets and the like
struct Item { uint64_t where; int64_t odd, count; uint64_t who; bool told; };
constexpr int N = int(sizeof AMMO / sizeof AMMO[0]);
Item g_items[N]{};
int g_ammo = 2, g_explosives = 2, g_at = 0;
int64_t want(int i) { return AMMO[i].game * (AMMO[i].game <= FEW ? g_explosives : g_ammo); }

vise::Host g_host{nullptr};
vise_handle_t g_tick{};
uint64_t g_base = 0;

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
    if (!GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, reinterpret_cast<const char*>(&settings), &me)) return;
    DWORD n = GetModuleFileNameA(me, path, sizeof path);
    if (n < 5 || n >= sizeof path) return;
    memcpy(path + n - 4, ".ini", 5);
    if (GetFileAttributesA(path) == INVALID_FILE_ATTRIBUTES) return;
    auto one = [&](const char* name, int& v) {
        int x = int(GetPrivateProfileIntA("Ammo", name, v, path));
        v = x < 1 ? 1 : x > 30 ? 30 : x;
    };
    one("Ammo", g_ammo);
    one("Explosives", g_explosives);
}
// the game's image: by its build stamp (not by its size, native ports have another one) and by the first bytes of the function that reads the item table
std::atomic<bool> g_stamp{false}; // the right build was seen
void find_game() {
    const auto is_game = [](uint64_t b) {
        const uint32_t pe = get<uint16_t>(b) == 0x5A4D ? get<uint32_t>(b + 0x3C) : 0;
        uint8_t got[sizeof LOOKUP];
        return pe && pe < 0x1000 && get<uint32_t>(b + pe) == 0x4550 && get<uint32_t>(b + pe + 8) == BUILD &&
               (g_stamp = true) && rd(b + RVA_LOOKUP, got, sizeof got) && !memcmp(got, LOOKUP, sizeof got);
    };
    MEMORY_BASIC_INFORMATION m{};
    uint64_t last = 0;
    for (uint64_t a = 0x10000; VirtualQuery(reinterpret_cast<void*>(a), &m, sizeof m) == sizeof m;) {
        uint64_t b = reinterpret_cast<uint64_t>(m.AllocationBase), next = reinterpret_cast<uint64_t>(m.BaseAddress) + m.RegionSize;
        if (m.State == MEM_COMMIT && b && b != last) {
            last = b;
            if (is_game(b)) { g_base = b; break; }
        }
        if (next <= a) break;
        a = next;
    }
}
// the item table: entries of 0x68 bytes, sorted by the item's hash; +0x48 a list of {limit, slot}, +0x50 how many
uint64_t find_limit(uint32_t item, uint32_t slot) {
    uint64_t mgr = get<uint64_t>(g_base + RVA_ITEMS), list = get<uint64_t>(mgr + 0x58);
    int lo = 0, hi = int(get<uint16_t>(mgr + 0x60)) - 1;
    while (list && lo <= hi) {
        int mid = (lo + hi) / 2;
        uint64_t e = list + uint64_t(mid) * 0x68;
        uint32_t key = get<uint32_t>(e);
        if (key < item) lo = mid + 1;
        else if (key > item) hi = mid - 1;
        else {
            uint64_t limits = get<uint64_t>(e + 0x48);
            int n = get<uint16_t>(e + 0x50);
            for (int i = 0; i < n && i < 16; ++i)
                if (get<uint32_t>(limits + i * 16 + 8) == slot) return limits + i * 16;
            return 0;
        }
    }
    return 0;
}
bool keep_limit(int i) {
    Item& it = g_items[i];
    const uint64_t at = find_limit(AMMO[i].key, AMMO_SLOT);
    if (!at) return false;
    const int64_t now = get<int64_t>(at), w = want(i);
    if (now == w) return true;
    if (now != AMMO[i].game) { // not what we know: another mod, or another game version
        it.odd = now;
        return false;
    }
    if (!wr(at, &w, 8)) return false;
    it.odd = 0;
    it.where = at;
    return true;
}
// The game reads a save soon after it starts and cuts the ammo down to the limits it has at that moment. So the limits
// are changed by a thread of our own, as soon as the item table is there and before any save is read.
std::atomic<bool> g_stop{false}, g_ready{false}, g_no_game{false};
std::atomic<int> g_done{0};
HANDLE g_thread = nullptr;
DWORD WINAPI watch(void*) {
    const uint64_t start = GetTickCount64();
    find_game();
    while (!g_base && !g_stop && GetTickCount64() - start < 30000) { Sleep(500); find_game(); }
    if (!g_base) { g_no_game = true; return 0; }
    uint64_t list = 0;
    while (!g_stop) {
        const uint64_t mgr = get<uint64_t>(g_base + RVA_ITEMS), now = get<uint64_t>(mgr + 0x58);
        bool all = now && now == list;
        for (int i = 0; all && i < N; ++i) all = g_items[i].where && get<int64_t>(g_items[i].where) == want(i);
        if (!all && now && get<uint16_t>(mgr + 0x60) >= 1000) {
            int done = 0;
            for (int i = 0; i < N; ++i) done += keep_limit(i);
            g_done = done;
            list = now;
            if (done) g_ready = true;
        }
        Sleep((g_done == N || GetTickCount64() - start > 180000) ? 50 : 1);
    }
    return 0;
}
void VISE_CALL on_tick(void*, double dt) {
    if (!g_host || !(dt > 0) || dt > 10) return;
    static bool told = false;
    if (!told && g_no_game) {
        told = true;
        say(g_stamp ? "%s: this is GTA VI 1.0.2.1, but its code is not where it should be, the limits stay as they are"
                    : "%s: this is not GTA VI 1.0.2.1, the limits stay as they are", NAME);
    }
    if (!g_ready) return;
    if (!told) { told = true; say("%s: %d of %d kinds of ammo changed", NAME, g_done.load(), N); }
    const vise::game::NativeInvoker inv(g_host);
    if (!inv.ready()) return;
    const int i = g_at;
    g_at = (g_at + 1) % N;
    if (g_items[i].odd && !g_items[i].told) {
        g_items[i].told = true;
        say("%s: %s %08X: unexpected limit %lld, left alone", NAME, AMMO[i].name, unsigned(AMMO[i].key), (long long)g_items[i].odd);
    }
    const auto ped = vise::game::Player::local(inv).ped();
    if (!ped.valid()) return;
    auto id = inv.try_call<int32_t>(N_INV_ID, ped.handle());
    if (!id || *id == 0 || *id == -1) return;
    auto q = inv.try_call<int64_t>(N_QTY, *id, AMMO[i].key, false);
    if (!q || *q < 0 || *q > 1000000) return;
    Item& it = g_items[i];
    const uint64_t who = uint32_t(*id);
    if (who != it.who) { if (*q) say("%s: %s %08X: has %lld, game %lld, now up to %lld", NAME, AMMO[i].name, unsigned(AMMO[i].key), (long long)*q, (long long)AMMO[i].game, (long long)want(i)); }
    else if (*q > it.count) say("%s: %s %08X: %lld -> %lld%s", NAME, AMMO[i].name, unsigned(AMMO[i].key), (long long)it.count, (long long)*q, *q > AMMO[i].game ? " (over the game's limit)" : "");
    it.who = who;
    it.count = *q;
}
} // namespace

VISE_PLUGIN_ENTRY(const vise_host_api_v1* host, vise_plugin_info_v1* info) {
    const vise::Host api(host);
    if (const auto st = api.check(); st != VISE_OK) return st;
    if (g_host) return VISE_ERR_ALREADY_REGISTERED;
    if (!api.has_capability("script_tick")) return VISE_ERR_NOT_SUPPORTED;
    if (const auto st = vise::fill_info(info, NAME, VERSION, "OfficerDoofy"); st != VISE_OK) return st;
    g_host = api;
    settings();
    if (const auto st = api.register_tick(&on_tick, nullptr, &g_tick); st != VISE_OK) { g_host = vise::Host{nullptr}; return st; }
    g_stop = false;
    g_thread = CreateThread(nullptr, 0, &watch, nullptr, 0, nullptr);
    say("%s: v%s loaded, ammo x%d, explosives x%d", NAME, VERSION, g_ammo, g_explosives);
    return VISE_OK;
}
VISE_PLUGIN_SHUTDOWN(const vise_host_api_v1* host) {
    if (!g_host || g_host.get() != host) return;
    if (vise_handle_valid(g_tick)) g_host.unregister_tick(g_tick);
    g_stop = true;
    if (g_thread) { WaitForSingleObject(g_thread, 5000); CloseHandle(g_thread); g_thread = nullptr; }
    for (int i = 0; i < N; ++i)
        if (g_items[i].where && get<int64_t>(g_items[i].where) == want(i)) wr(g_items[i].where, &AMMO[i].game, 8);
    g_host = vise::Host{nullptr};
}
