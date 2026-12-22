// Sonda de misiones: apunta que scripts, objetivos y cinematicas usa el juego. Solo mira, no cambia nada.
#pragma once
#include <windows.h>
#include <cstdint>
#include <cstring>
#include "log.h"
#include "objetos.h"

struct CtxNativa {  // lo que recibe un handler: resultado y argumentos de 8 bytes
    uint64_t* ret;
    uint64_t nargs;
    uint64_t* args;
};
using Handler = void (*)(CtxNativa*);

namespace sonda {
enum Que { TEXTO, ENTERO, MARCA, ZOMBI, OBJETO };
struct Punto {
    const char* nombre;
    uint32_t rva;
    int robados;  // instrucciones enteras, sin direcciones relativas
    uint8_t bytes[12];
    int arg;
    Que que;
    Handler original;
};
inline Punto g_puntos[] = {
    {"script", 0x205220, 6, {0x40, 0x53, 0x48, 0x83, 0xEC, 0x30}, 0, TEXTO, nullptr},
    {"script+args", 0x205250, 6, {0x40, 0x53, 0x48, 0x83, 0xEC, 0x30}, 0, TEXTO, nullptr},
    {"fin de script", 0x2019B0, 6, {0x48, 0x8B, 0x41, 0x10, 0x8B, 0x08}, 0, ENTERO, nullptr},
    {"objetivo", 0x6532E0, 8, {0x48, 0x83, 0xEC, 0x48, 0x4C, 0x8B, 0x51, 0x10}, 0, TEXTO, nullptr},
    {"objetivo (formato)", 0x653430, 5, {0x48, 0x89, 0x5C, 0x24, 0x08}, 1, TEXTO, nullptr},
    {"cutfile", 0x294D00, 5, {0x48, 0x89, 0x5C, 0x24, 0x08}, 0, TEXTO, nullptr},
    {"cinematica", 0x294DE0, 5, {0x48, 0x89, 0x5C, 0x24, 0x08}, 0, TEXTO, nullptr},
    {"marca", 0x653B90, 5, {0x48, 0x89, 0x5C, 0x24, 0x10}, 0, MARCA, nullptr},
    {"mover marca", 0x653CD0, 7, {0x48, 0x8B, 0x41, 0x10, 0x4C, 0x8B, 0xC9}, 1, MARCA, nullptr},
    {"convertir en zombi", 0x232770, 6, {0x40, 0x57, 0x48, 0x83, 0xEC, 0x20}, 0, ZOMBI, nullptr},
    {"objeto", 0x22C210, 8, {0x4C, 0x8B, 0xDC, 0x53, 0x48, 0x83, 0xEC, 0x70}, O_PROP, OBJETO, nullptr},
    {"objeto por numero", 0x22C290, 5, {0x48, 0x89, 0x5C, 0x24, 0x10}, O_PROP + 8, OBJETO, nullptr},
    {"punto de uso", 0x22BE70, 9, {0x40, 0x53, 0x48, 0x81, 0xEC, 0x80, 0x00, 0x00, 0x00}, O_USO, OBJETO, nullptr},
    {"punto de uso por numero", 0x22C020, 11, {0x4C, 0x8B, 0xDC, 0x53, 0x48, 0x81, 0xEC, 0x80, 0x00, 0x00, 0x00}, O_USO + 8, OBJETO, nullptr},
    {"conjunto de objetos", 0x22C1A0, 6, {0x40, 0x53, 0x48, 0x83, 0xEC, 0x50}, O_CONJUNTO, OBJETO, nullptr},
};
constexpr int NUM = sizeof g_puntos / sizeof *g_puntos;

struct MarcaVista {  // punto del mapa puesto por una mision
    int blip;
    float x, y, z;
};
struct Visto {  // lo ultimo que ha hecho la historia; lo consume el cooperativo
    int mision = 0, nMarcas = 0;
    bool enMision = false;
    MarcaVista marcas[32]{};
    bool objetivo = false, literal = false;
    int tipo = 0, extra = 0;
    float tiempo = 0;
    char nombre[40]{}, clave[160]{};
};
inline Visto g_visto;
// Los zombis corrientes de Undead Nightmare son vecinos normales a los que un guion convierte: su modelo no dice que lo sean.
struct Zombi { int actor, tipo; };
inline Zombi g_zombis[1024];
inline unsigned g_nZombis = 0;
inline int TipoZombi(int actor) {  // con que se convirtio, o -1
    for (unsigned k = 0; k < g_nZombis && k < 1024; ++k) {
        const Zombi& z = g_zombis[(g_nZombis - 1 - k) % 1024];
        if (z.actor == actor) return z.tipo;
    }
    return -1;
}
inline bool g_propio = false;  // lo esta llamando el mod: no es la historia
inline bool g_callar = false;  // invitado con el anfitrion en mision: mandan sus objetivos, no los de esta partida
struct Propio {
    Propio() { g_propio = true; }
    ~Propio() { g_propio = false; }
};
inline bool EsMision(const char* s) { return strstr(s, "/missions/") || strstr(s, "/Missions/") || strstr(s, "/mission/"); }

inline bool CopiarTexto(const CtxNativa* c, int arg, char* out, int n) {
    __try {
        const char* s = (const char*)c->args[arg];
        int i = 0;
        for (; s && i < n - 1 && s[i]; ++i) out[i] = (uint8_t)s[i] < 32 ? '?' : s[i];
        out[i] = 0;
        return s != nullptr;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}

inline int Resultado(const CtxNativa* c) {  // las que no devuelven nada pueden traer un puntero nulo
    __try {
        return c->ret ? (int)*c->ret : 0;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return 0;
    }
}

inline bool Leer3(const void* p, float* v) {
    __try {
        memcpy(v, p, 12);
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}
inline void Marcar(int i, CtxNativa* c) {
    float v[3];
    bool ok = Leer3((const void*)c->args[g_puntos[i].arg], v);
    int blip = (int)c->args[0];
    g_puntos[i].original(c);
    if (!ok) return;
    if (i == 7) {
        blip = Resultado(c);
        if (!g_visto.enMision || blip <= 0 || g_visto.nMarcas >= 32) return;
        g_visto.marcas[g_visto.nMarcas++] = {blip, v[0], v[1], v[2]};
        Log("SONDA marca %d: icono %d en (%.1f, %.1f, %.1f)", blip, (int)c->args[1], v[0], v[1], v[2]);
    } else
        for (int k = 0; k < g_visto.nMarcas; ++k)
            if (g_visto.marcas[k].blip == blip) g_visto.marcas[k] = {blip, v[0], v[1], v[2]};
}
inline void Entra(int i, CtxNativa* c) {
    Punto& p = g_puntos[i];
    if (p.que == ZOMBI) {
        int a = (int)c->args[0], t = (int)c->args[1];
        if (TipoZombi(a) != t) {
            g_zombis[g_nZombis++ % 1024] = {a, t};
            if (g_nZombis <= 20) Log("SONDA zombi: actor %d convertido con %d", a, t);
        }
        return p.original(c);
    }
    if (p.que == OBJETO) {  // capa, nombre, recurso (texto o numero), x y, z, rumbo x y, rumbo z, choca
        float v[8];
        char t[200]{};
        bool porNumero = p.arg >= 8, choca = p.arg % 8 == O_PROP && (int)c->args[7] != 0;
        uint32_t id = porNumero ? (uint32_t)c->args[2] : 0;
        bool nuestro = false, ok = porNumero || CopiarTexto(c, 2, t, sizeof t);
        char q[8]{};
        if (CopiarTexto(c, 1, q, sizeof q)) nuestro = !strncmp(q, "coop_o", 6);
        memcpy(v, &c->args[3], 8), memcpy(v + 2, &c->args[4], 4), memcpy(v + 3, &c->args[5], 8), memcpy(v + 5, &c->args[6], 4);
        p.original(c);
        if (ok && !nuestro) objetos::Anotar(Resultado(c), (uint8_t)(p.arg % 8), porNumero ? nullptr : t, id, v, v + 3, choca);
        return;
    }
    if (g_propio) return p.original(c);
    if (g_callar && (i == 3 || i == 4)) return;
    if (p.que == MARCA) return Marcar(i, c);
    char t[200];
    bool ok = p.que == TEXTO && CopiarTexto(c, p.arg, t, sizeof t);
    int v = p.que == ENTERO ? (int)c->args[p.arg] : 0;
    p.original(c);
    if (ok && i < 2 && EsMision(t) && Resultado(c) > 0) {
        const char* b = strrchr(t, '/');
        g_visto.mision = Resultado(c);
        strncpy_s(g_visto.nombre, b + 1, _TRUNCATE);
    }
    if (ok && i == 3) {
        g_visto.objetivo = true;
        g_visto.literal = (int)c->args[2] != 0;  // la nativa siempre lee 8 argumentos
        memcpy(&g_visto.tiempo, &c->args[1], 4);
        g_visto.tipo = (int)c->args[3];
        g_visto.extra = (int)c->args[6];
        strncpy_s(g_visto.clave, strcmp(t, "Common_Null") ? t : "", _TRUNCATE);
    }
    if (i == 5 || i == 6)  // para poder repetir la escena en el invitado hay que saber como la carga la mision
        Log("SONDA argumentos: %llX %llX %llX %llX %llX", c->args[1], c->args[2], c->args[3], c->args[4], c->args[5]);
    if (p.que == TEXTO) Log("SONDA %s: %s -> %d", p.nombre, ok ? t : "(sin texto)", Resultado(c));
    else Log("SONDA %s: %d", p.nombre, v);
}
template <int I>
void Detour(CtxNativa* c) { Entra(I, c); }

inline uint8_t* ReservarCerca(uint8_t* de) {
    SYSTEM_INFO si;
    GetSystemInfo(&si);
    uintptr_t paso = si.dwAllocationGranularity, base = (uintptr_t)de & ~(paso - 1);
    for (uintptr_t d = paso; d < 0x70000000; d += paso)
        for (int s = 0; s < 2; ++s) {
            if (s && d > base) continue;
            uintptr_t a = s ? base - d : base + d;
            if (void* r = VirtualAlloc((void*)a, 4096, MEM_RESERVE | MEM_COMMIT, PAGE_EXECUTE_READWRITE)) return (uint8_t*)r;
        }
    return nullptr;
}
inline uint8_t* SaltoAbs(uint8_t* p, const void* a) {  // jmp [rip+0]; direccion
    const uint8_t j[] = {0xFF, 0x25, 0, 0, 0, 0};
    memcpy(p, j, 6);
    memcpy(p + 6, &a, 8);
    return p + 14;
}

// Devuelve la funcion original, o nullptr si los bytes no son los esperados (no toca nada).
inline Handler Enganchar(uint8_t* f, const uint8_t* esperado, int robados, Handler nuevo, uint8_t*& zona) {
    uint8_t leido[12];
    SIZE_T n = 0;
    if (!ReadProcessMemory(GetCurrentProcess(), f, leido, robados, &n) || n != (SIZE_T)robados ||
        memcmp(leido, esperado, robados))
        return nullptr;
    if (!zona && !(zona = ReservarCerca(f))) return nullptr;
    uint8_t *tramp = zona, *p = zona;
    memcpy(p, f, robados);
    p = SaltoAbs(p + robados, f + robados);
    uint8_t* rele = p;
    p = SaltoAbs(p, (const void*)nuevo);
    int64_t rel = rele - (f + 5);
    if (rel != (int32_t)rel) return nullptr;
    zona = (uint8_t*)(((uintptr_t)p + 15) & ~(uintptr_t)15);
    DWORD v;
    if (!VirtualProtect(f, robados, PAGE_EXECUTE_READWRITE, &v)) return nullptr;
    uint8_t parche[12];
    memset(parche, 0x90, sizeof parche);
    parche[0] = 0xE9;
    int32_t r32 = (int32_t)rel;
    memcpy(parche + 1, &r32, 4);
    memcpy(f, parche, robados);
    VirtualProtect(f, robados, v, &v);
    FlushInstructionCache(GetCurrentProcess(), f, robados);
    return (Handler)tramp;
}

template <int I = 0>
void Instalar(uint8_t* base, uint8_t*& zona, int& ok) {
    if constexpr (I < NUM) {
        Punto& p = g_puntos[I];
        // original se rellena dentro del hilo de scripts, antes de que nadie pueda llamar al detour
        p.original = Enganchar(base + p.rva, p.bytes, p.robados, Detour<I>, zona);
        if (p.original) ++ok;
        else Log("sonda: '%s' no coincide con esta version; se omite", p.nombre);
        Instalar<I + 1>(base, zona, ok);
    }
}
inline void Arrancar() {
    auto* base = (uint8_t*)GetModuleHandleW(nullptr);
    auto* nt = (IMAGE_NT_HEADERS*)(base + ((IMAGE_DOS_HEADER*)base)->e_lfanew);
    if (nt->OptionalHeader.SizeOfImage < 0x700000) return Log("sonda: esto no es RDR.exe; apagada");
    uint8_t* zona = nullptr;
    int ok = 0;
    Instalar<>(base, zona, ok);
    Log("sonda: %d de %d puntos activos", ok, NUM);
}
}  // namespace sonda
