// Abrir Tudo: addon do Buzzacaro Menu (Kerosene) para GTA VI 1.0.2.1 (Vodka + ViceHook).
// Porta para C++ do "Open All Interiors" de AvixWinner (github.com/AvixWinner/open-all-interiors),
// GPL-3.0-or-later: este arquivo tambem e GPL-3.0-or-later. Hashes dos natives: VISE profiles/natives.1.0.2.1.json.
//   - Lugares da historia: tira a marca de "indisponivel" de 733 lugares a cada 20 s
//     (deixa de fora Prisao, Dept. Of Corrections, casa do Jason e Watson Bay, como o original)
//   - Portas: destranca as portas perto de voce (e as que voce mira)
//   - Armas em todo lugar: tira o bloqueio de armas de clubes e lugares seguros
//   - Teleporte para 961 interiores, por letra, e Voltar
#define NOMINMAX
#include "kerosene_addon.h"

#include <ctype.h>
#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#include <map>
#include <vector>

#include "natives.h"
#include "main.h"
#include "dados.h"

namespace {
const KeroseneApiV1* g_api = nullptr;

// ---- natives (VISE natives.1.0.2.1.json) ----
constexpr uint64_t N_UNAVAILABLE   = 0x4FE6BB85FEA33ED6ull;  // MISC::_SET_UNAVAILABLE_CONTENT_LOCATION(u32 hash, bool)
constexpr uint64_t N_WPN_DISABLED  = 0x1DCC2C16FEAFF6BFull;  // WEAPON::_IS_WEAPON_SELECTION_DISABLED_FOR_PED(h, u32) -> b
constexpr uint64_t N_WPN_ENABLE    = 0xF3EC1BE581569450ull;  // WEAPON::_ENABLE_WEAPON_SELECTION_FOR_PED(h, b)
constexpr uint64_t N_IS_DOOR       = 0xB462B7D1CCF5FD3Eull;  // OBJECT::_IS_PROP_A_DOOR(h) -> b
constexpr uint64_t N_DOOR_FROM_ENT = 0x00D31BCE46639701ull;  // OBJECT::_GET_DOOR_FROM_ENTITY(h) -> u64
constexpr uint64_t N_DOOR_LOCKED   = 0x3ADEA79DDF95AD81ull;  // OBJECT::_IS_LOCKED_DOOR(u64) -> b
constexpr uint64_t N_DOOR_FLAGS    = 0x395269F19E3F424Eull;  // OBJECT::_REQUEST_SET_DOOR_FLAGS(u64, b, i32, i32, i32)
constexpr uint64_t N_DOOR_LOCK     = 0x1DE879FD25AF2169ull;  // OBJECT::_SET_DOOR_LOCK_STATE(u64, i32)
constexpr uint64_t N_DOOR_ACCESS   = 0x0D3F1ADC72DBF7CBull;  // OBJECT::_SET_DOOR_ACCESS_TYPE(u64, u32)
constexpr uint64_t N_DOOR_RATIO    = 0xD86113579EC79365ull;  // OBJECT::_SET_DOOR_OPEN_RATIO(u64, f32, b, i32)
constexpr uint64_t N_INT_ACTIVE    = 0x7A3440DE25F038B4ull;  // INTERIOR::SET_INTERIOR_ACTIVE(i32, b)
constexpr uint64_t N_ITEMSET_NEW   = 0xCCDFF9A55E50E9F7ull;  // ITEMSETS::CREATE_ITEMSET(b) -> u64
constexpr uint64_t N_ITEMSET_OK    = 0xAC10A3892CF89A2Eull;  // ITEMSETS::IS_ITEMSET_VALID(u64) -> b
constexpr uint64_t N_ITEMSET_CLEAR = 0xF6411EB9DF5B40F1ull;  // ITEMSETS::_CLEAR_ITEMSET(u64)
constexpr uint64_t N_ITEMSET_SIZE  = 0x539FE756AA0D1C8Aull;  // ITEMSETS::GET_ITEMSET_SIZE(u64) -> i32
constexpr uint64_t N_ITEMSET_AT    = 0xF05489EDD8A5D1D3ull;  // ITEMSETS::GET_INDEXED_ITEM_IN_ITEMSET(i32, u64) -> u64
constexpr uint64_t N_NEAR_POINT    = 0xF9ACE1E1A64A83B4ull;  // ENTITY::_GET_ENTITIES_NEAR_POINT(v3, f32, u64, i32) -> i32
constexpr uint64_t N_ENT_FROM_ITEM = 0x2B1050F111FB3F50ull;  // MISC::_GET_ENTITY_FROM_ITEM(u64) -> h
constexpr uint32_t ACCESS_UNLOCKED = 0xB2B8414Bu;

bool g_ok = false;  // todos os natives existem
bool g_lugares = true, g_portas = true, g_armas = true;
double g_now = 0, g_lugaresAt = -100, g_scanAt = 0;
int g_scanTurn = 0;
uint64_t g_set = 0;
int g_lugaresFeitos = 0, g_portasAbertas = 0;

void note(const char* t) { g_api->notify(g_api->context, t); }
void logf(const char* fmt, ...) {
    char b[300];
    va_list a; va_start(a, fmt); vsnprintf(b, sizeof b, fmt, a); va_end(a);
    char l[320]; snprintf(l, sizeof l, "[AbrirTudo] %s", b);
    logLine(l);
}
Ped me() { return PLAYER::PLAYER_PED_ID(); }
Vector3 v3(float x, float y, float z) { Vector3 v; v.x = x; v.y = y; v.z = z; return v; }

// ---- lugares da historia ----
void lugaresTick() {
    if (!g_lugares || g_now - g_lugaresAt < 20.0) return;
    g_lugaresAt = g_now;
    for (const Lugar& l : kLugares) vh::invoke<void>(N_UNAVAILABLE, l.hash, FALSE);
    if (!g_lugaresFeitos) logf("lugares: %d liberados", int(sizeof kLugares / sizeof kLugares[0]));
    g_lugaresFeitos++;
}

// ---- armas em todo lugar ----
void armasTick(const Ped& p) {
    if (!g_armas) return;
    if (vh::invoke<BOOL>(N_WPN_DISABLED, p, 0u)) vh::invoke<void>(N_WPN_ENABLE, p, FALSE);
}

// ---- portas ----
struct Porta { double proxima = 0; int tentativas = 0; bool desistiu = false; };
std::map<uint64_t, Porta> g_portasVistas;
double g_cacheBorn = 0;

uint64_t itemset() {
    if (g_set && vh::invoke<BOOL>(N_ITEMSET_OK, g_set)) return g_set;
    g_set = vh::invoke<uint64_t>(N_ITEMSET_NEW, TRUE);
    return g_set;
}

void destrancar(uint64_t door) {
    Porta& d = g_portasVistas[door];
    if (d.desistiu || g_now < d.proxima) return;
    if (!vh::invoke<BOOL>(N_DOOR_LOCKED, door)) { d.proxima = g_now + 10.0; return; }  // ja aberta
    // os 4 jeitos do original, conferindo depois de cada um
    vh::invoke<void>(N_DOOR_FLAGS, door, TRUE, 1, 0, 0);
    if (vh::invoke<BOOL>(N_DOOR_LOCKED, door)) vh::invoke<void>(N_DOOR_FLAGS, door, TRUE, 0, 1, 0);
    if (vh::invoke<BOOL>(N_DOOR_LOCKED, door)) vh::invoke<void>(N_DOOR_LOCK, door, 0);
    if (vh::invoke<BOOL>(N_DOOR_LOCKED, door)) vh::invoke<void>(N_DOOR_ACCESS, door, ACCESS_UNLOCKED);
    if (vh::invoke<BOOL>(N_DOOR_LOCKED, door)) {
        vh::invoke<void>(N_DOOR_RATIO, door, 1.0f, FALSE, 1);  // nao destrancou: segura ela aberta
        if (++d.tentativas > 5) d.desistiu = true;
        d.proxima = g_now + 1.0;
    } else {
        g_portasAbertas++;
        d.proxima = g_now + 1.0;  // se alguem trancar de novo, abre de novo
    }
}

void portasTick(const Ped& p) {
    if (!g_portas || g_now < g_scanAt) return;
    if (g_now - g_cacheBorn > 60) { g_portasVistas.clear(); g_cacheBorn = g_now; }
    const uint64_t set = itemset();
    if (!set) return;
    const Vector3 pos = ENTITY::GET_ENTITY_COORDS(p, TRUE);
    // alterna: logo a frente (3,5 m) e em volta (15 m)
    Vector3 at = pos;
    float r = 15.f;
    if ((g_scanTurn++ & 1) == 0) { at = ENTITY::GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS(p, v3(0.f, 2.f, 0.f)); r = 3.5f; }
    vh::invoke<void>(N_ITEMSET_CLEAR, set);
    vh::invoke<int>(N_NEAR_POINT, at, r, set, 3);  // 3 = objetos
    int n = vh::invoke<int>(N_ITEMSET_SIZE, set);
    if (n > 256) n = 256;
    int portas = 0;
    for (int i = 0; i < n && portas < 12; ++i) {
        const uint64_t item = vh::invoke<uint64_t>(N_ITEMSET_AT, i, set);
        if (!item) continue;
        const Entity e = vh::invoke<Entity>(N_ENT_FROM_ITEM, item);
        if (!e.valid() || !ENTITY::IS_ENTITY_AN_OBJECT(e)) continue;
        if (!vh::invoke<BOOL>(N_IS_DOOR, e)) continue;  // so pergunta a porta de quem E porta (senao o jogo trava)
        const uint64_t door = vh::invoke<uint64_t>(N_DOOR_FROM_ENT, e);
        if (!door) continue;
        ++portas;
        destrancar(door);
    }
    g_scanAt = g_now + (r < 5.f ? 0.1 : 0.25);
}

void KEROSENE_CALL onTick(void*, double dt) {
    g_now += dt;
    if (!g_ok) return;
    const Ped p = me();
    if (!p.valid()) return;
    lugaresTick();
    armasTick(p);
    portasTick(p);
}

// ---- teleporte ----
bool g_temVolta = false;
Vector3 g_volta;
int g_pinned = 0;

int interiorEm(Vector3 at) { return INTERIOR::GET_INTERIOR_AT_COORDS(at); }

bool irPara(Vector3 at) {
    Ped p = me();
    STREAMING::REQUEST_COLLISION_AT_COORD(at);
    ENTITY::SET_ENTITY_COORDS_NO_OFFSET(p, at, FALSE, FALSE, FALSE, 0.f);
    int id = 0; bool pronto = false;
    for (int i = 0; i < 48; ++i) {  // ate ~12 s
        WAIT(250);
        p = me();
        STREAMING::REQUEST_COLLISION_AT_COORD(at);
        if (!id) {
            id = interiorEm(at);
            if (id) {
                if (g_pinned && g_pinned != id) INTERIOR::UNPIN_INTERIOR(g_pinned);
                INTERIOR::PIN_INTERIOR_IN_MEMORY(id);
                vh::invoke<void>(N_INT_ACTIVE, id, TRUE);
                g_pinned = id;
            }
        }
        if (id && !pronto) pronto = INTERIOR::IS_INTERIOR_READY(id) != 0;
        ENTITY::SET_ENTITY_COORDS_NO_OFFSET(p, at, FALSE, FALSE, FALSE, 0.f);
        if ((pronto && i >= 6) || (!id && i >= 12)) break;
    }
    WAIT(800);
    const Vector3 agora = ENTITY::GET_ENTITY_COORDS(me(), TRUE);
    return interiorEm(v3(agora.x, agora.y, agora.z + 0.5f)) != 0;
}

void KEROSENE_CALL jobTeleporte(void* user) {
    const Interior& it = *static_cast<const Interior*>(user);
    if (!g_temVolta) { g_volta = ENTITY::GET_ENTITY_COORDS(me(), TRUE); g_temVolta = true; }
    for (const Lugar& l : kLugares) vh::invoke<void>(N_UNAVAILABLE, l.hash, FALSE);
    bool dentro = irPara(v3(it.x, it.y, it.z + 1.f));
    if (!dentro && fabsf(it.bx) + fabsf(it.by) > 1.5f) dentro = irPara(v3(it.x + it.bx, it.y + it.by, it.z + 1.f));
    char t[160];
    snprintf(t, sizeof t, dentro ? "Abrir Tudo: voce esta em %s" : "Abrir Tudo: %s (na entrada)", it.nome);
    note(t);
    logf("teleporte %s: %s", it.nome, dentro ? "dentro" : "fora");
}
void KEROSENE_CALL onTeleporte(void* user) { g_api->post_job(g_api->context, "Teleporte", jobTeleporte, user); }

void KEROSENE_CALL jobVoltar(void*) {
    if (!g_temVolta) { note("Abrir Tudo: nenhum teleporte para desfazer"); return; }
    STREAMING::REQUEST_COLLISION_AT_COORD(g_volta);
    ENTITY::SET_ENTITY_COORDS_NO_OFFSET(me(), g_volta, FALSE, FALSE, FALSE, 0.f);
    WAIT(1500);
    if (g_pinned) { INTERIOR::UNPIN_INTERIOR(g_pinned); g_pinned = 0; }
    g_temVolta = false;
    note("Abrir Tudo: de volta");
}
void KEROSENE_CALL onVoltar(void*) { g_api->post_job(g_api->context, "Voltar", jobVoltar, nullptr); }

void KEROSENE_CALL onLugares(void*, int32_t v) { g_lugares = v != 0; g_lugaresAt = -100; }
void KEROSENE_CALL onPortas(void*, int32_t v) { g_portas = v != 0; }
void KEROSENE_CALL onArmas(void*, int32_t v) { g_armas = v != 0; }
void KEROSENE_CALL showStatus(void*, char* out, uint32_t cap) {
    if (!g_ok) { snprintf(out, cap, "natives faltando (veja o log)"); return; }
    snprintf(out, cap, "%d portas abertas", g_portasAbertas);
}
void KEROSENE_CALL showCreditos(void*, char* out, uint32_t cap) { snprintf(out, cap, "AvixWinner (GPL-3.0)"); }
}  // namespace

extern "C" {
KEROSENE_EXPORT int32_t KEROSENE_CALL kerosene_addon_info(KeroseneAddonInfoV1* out) {
    out->abi_major = KEROSENE_ADDON_ABI_MAJOR;
    out->abi_minor = KEROSENE_ADDON_ABI_MINOR;
    snprintf(out->id, sizeof out->id, "meumod.abrirtudo");
    snprintf(out->name, sizeof out->name, "Abrir Tudo");
    snprintf(out->version, sizeof out->version, "1.0");
    return KEROSENE_OK;
}

KEROSENE_EXPORT int32_t KEROSENE_CALL kerosene_addon_init(const KeroseneApiV1* api) {
    if (api->abi_major != KEROSENE_ADDON_ABI_MAJOR) return KEROSENE_UNSUPPORTED_ABI;
    g_api = api;
    void* c = api->context;

    const uint64_t need[] = {N_UNAVAILABLE, N_WPN_DISABLED, N_WPN_ENABLE, N_IS_DOOR, N_DOOR_FROM_ENT, N_DOOR_LOCKED,
                             N_DOOR_FLAGS, N_DOOR_LOCK, N_DOOR_ACCESS, N_DOOR_RATIO, N_INT_ACTIVE, N_ITEMSET_NEW,
                             N_ITEMSET_OK, N_ITEMSET_CLEAR, N_ITEMSET_SIZE, N_ITEMSET_AT, N_NEAR_POINT, N_ENT_FROM_ITEM};
    g_ok = true;
    for (uint64_t h : need)
        if (!nativeExists(h)) { g_ok = false; logf("native ausente 0x%016llX", (unsigned long long)h); }
    logf("pronto: natives %s, %d lugares, %d interiores", g_ok ? "ok" : "FALTANDO",
         int(sizeof kLugares / sizeof kLugares[0]), int(sizeof kInteriores / sizeof kInteriores[0]));

    const KeroMenu page = api->menu_create(c, "Abrir Tudo");
    KeroItem it = api->add_toggle(c, page, "Liberar Lugares Da Historia",
        "Tira o 'indisponivel' de 733 lugares (deixa de fora a prisao e as casas da historia). Use outro save.", 1, onLugares, nullptr);
    api->item_set_saved(c, it, 1);
    it = api->add_toggle(c, page, "Destrancar Portas", "Abre as portas trancadas perto de voce.", 1, onPortas, nullptr);
    api->item_set_saved(c, it, 1);
    it = api->add_toggle(c, page, "Armas Em Todo Lugar", "Deixa usar armas dentro de clubes e lugares seguros.", 1, onArmas, nullptr);
    api->item_set_saved(c, it, 1);
    api->add_info(c, page, "Status", "Portas abertas nesta sessao.", showStatus, nullptr);
    api->add_action(c, page, "Voltar De Onde Eu Estava", "Desfaz o teleporte.", onVoltar, nullptr);

    api->add_header(c, page, "Teleporte Para Interiores");
    std::map<char, KeroMenu> letras;
    for (const Interior& in : kInteriores) {
        char L = (char)toupper((unsigned char)in.nome[0]);
        if (L < 'A' || L > 'Z') L = '#';
        auto f = letras.find(L);
        KeroMenu m;
        if (f == letras.end()) {
            char t[32]; snprintf(t, sizeof t, "Interiores: %c", L);
            m = api->menu_create(c, t);
            letras[L] = m;
            char lb[16]; snprintf(lb, sizeof lb, "%c", L);
            api->add_link(c, page, lb, "Interiores com esta letra.", m);
        } else m = f->second;
        api->add_action(c, m, in.nome, "Teleporta para dentro.", onTeleporte, const_cast<Interior*>(&in));
    }
    api->add_info(c, page, "Creditos", "Porta do Open All Interiors de AvixWinner (GPL-3.0).", showCreditos, nullptr);

    api->register_tick(c, onTick, nullptr);
    return KEROSENE_OK;
}

KEROSENE_EXPORT void KEROSENE_CALL kerosene_addon_shutdown(void) {}
}
