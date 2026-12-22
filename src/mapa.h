// Puntos del mapa que hay puestos en el juego, los haya puesto quien los haya puesto. Solo lee memoria.
#pragma once
#include <windows.h>
#include <cstdint>
#include <cstring>
#include "estado.h"
#include "log.h"

namespace mapa {
// Los iconos validos van del 299 al 566; con otro numero el juego no dibuja nada.
enum { PRIMERO = 299, CONTACTO_FIN = 321, ENEMIGO = 322, AMIGO = 325, OBJETIVO = 330, OBJETIVO_FIN = 332, EXTRANYO = 411, ULTIMO = 566 };
inline bool Vale(int i) { return i >= PRIMERO && i <= ULTIMO; }
inline bool Historia(int i) { return (i >= PRIMERO && i <= CONTACTO_FIN) || i == EXTRANYO; }  // quien da misiones
struct Punto {
    int blip, icono, actor;
    Vec3 pos;
};
constexpr int MAX = 199;
using Lector = int (*)(Punto*, int);

inline uint8_t* g_base;
inline int LeerJuego(Punto* o, int max) {
    int n = 0;
    __try {
        uint8_t* hud = *(uint8_t* volatile*)(g_base + 0x2C456C8);
        if (!hud) return 0;
        uint8_t* t = hud + 0x2270;
        int cara = *(int*)(t + 4);  // la tabla es doble: cada fotograma se usa una
        if (cara < 0 || cara > 1) return 0;
        for (int i = 0; i < MAX && n < max; ++i) {
            const uint8_t* e = t + 0x10 + (size_t)(cara + i * 2) * 0x60;
            if (!(e[0x5B] & 4)) continue;
            Punto p;
            memcpy(&p.pos, e, 12);
            p.pos.z = -p.pos.z;
            memcpy(&p.actor, e + 0x10, 4);
            memcpy(&p.blip, e + 0x14, 4);
            memcpy(&p.icono, e + 0x3C, 4);
            if (p.blip && Vale(p.icono)) o[n++] = p;
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return 0;
    }
    return n;
}
inline Lector g_leer;
inline bool g_ambiente = false;
// Si el juego tiene encendida la aparicion de gente: 1, 0 o -1 si no se sabe
inline int Ambiente() {
    __try {
        uint8_t* p = g_ambiente ? *(uint8_t* volatile*)(g_base + 0x2AE0878) : nullptr;
        return p ? p[0x17EF] != 0 : -1;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return -1;
    }
}
inline void Preparar() {
    static bool hecho = false;
    if (hecho) return;
    hecho = true;
    g_base = (uint8_t*)GetModuleHandleW(nullptr);
    auto* nt = (IMAGE_NT_HEADERS*)(g_base + ((IMAGE_DOS_HEADER*)g_base)->e_lfanew);
    if (nt->OptionalHeader.SizeOfImage < 0x2C456D0) {
        g_leer = (Lector)GetProcAddress(GetModuleHandleW(L"ScriptHookRDR.dll"), "PruebaMapa");  // solo lo tiene el simulador
        return;
    }
    static const uint8_t a[] = {0x48, 0x8D, 0xB1, 0x70, 0x22, 0, 0}, b[] = {0x48, 0x8B, 0x05, 0x80, 0x19, 0x5F, 0x02};
    if (!memcmp(g_base + 0x48CFBF, a, 7) && !memcmp(g_base + 0x4C536F, a, 7) && !memcmp(g_base + 0x653D41, b, 7)) g_leer = LeerJuego;
    static const uint8_t c[] = {0x48, 0x8B, 0x41, 0x10, 0x83, 0x38, 0, 0x48, 0x8B, 0x05, 0xDA, 0x82, 0xE9, 0x01, 0x0F, 0x95, 0xC1, 0x88, 0x88, 0xEF, 0x17};
    g_ambiente = !memcmp(g_base + 0xC48590, c, sizeof c);
    Log("mapa: %s", g_leer ? "se pueden leer los puntos del juego" : "esta version no es la esperada; solo los puntos de mision");
}
inline int Leer(Punto* o, int max) { return g_leer ? g_leer(o, max) : 0; }
}  // namespace mapa
