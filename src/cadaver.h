// A los pocos segundos de morir, el juego cambia el personaje por un "cadaver": otro objeto, con otro numero. Sin seguirle la
// pista, el cuerpo de un companero caido se quedaba tirado y su sitio lo ocupaba uno nuevo de pie.
// Tabla de objetos de script (RDR.exe 1.0.42): [0x2C45808] = casillas de 16 bytes {objeto, generacion}; el numero que usan las
// nativas es casilla | generacion << 16. En un cadaver, +0x70 es el modelo y [+0x78]+0x1A4 el personaje que era.
#pragma once
#include "gestos.h"
#include "juego.h"

namespace cadaver {
inline bool Leer(const uint8_t* e, int modelo, int& era) {
    __try {
        auto* o = *(uint8_t* const volatile*)e;
        if (!o || *(int*)(o + 0x70) != modelo) return false;
        auto* c = *(uint8_t* const volatile*)(o + 0x78);
        if (!c) return false;
        era = *(int*)(c + 0x1A4);
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}
// El cadaver de quien era 'antes'. exacto = lo dice el juego; si no, es el del mismo modelo mas cercano al sitio (menos de 6 m).
inline int Buscar(int antes, int modelo, Vec3 sitio, bool& exacto) {
    exacto = true;
    gestos::Listo();
    if (gestos::g_listo == 2) {
        static auto prueba = (int (*)(int))GetProcAddress(GetModuleHandleW(L"ScriptHookRDR.dll"), "PruebaCadaver");
        return prueba ? prueba(antes) : 0;
    }
    if (gestos::g_listo != 1) return 0;
    auto* tabla = *(uint8_t**)(gestos::g_base + 0x2C45808);
    auto* pozo = *(uint16_t**)(gestos::g_base + 0x2C823A8);
    if (!tabla || !pozo || *(uint8_t**)((uint8_t*)pozo + 8) != tabla) return 0;
    int mejor = 0;
    float d = 6;
    for (int i = 0, n = *pozo; i < n; ++i) {
        const uint8_t* e = tabla + i * 16;
        int era = 0, num = i | *(const uint16_t*)(e + 8) << 16;
        if (num == antes || !Leer(e, modelo, era) || !Nat(N::IS_OBJECT_VALID, num)) continue;
        if (era == antes) return num;
        juego::Vector p;
        Nat(N::GET_OBJECT_POSITION, num, p.Ptr());
        if (float x = Len(p.Salida() - sitio); x < d) d = x, mejor = num;
    }
    exacto = false;
    return mejor;
}
}  // namespace cadaver
