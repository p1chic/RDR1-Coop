// Dead Eye en compania: se apunta y se marca igual, pero sin camara lenta, que solo frenaria el juego de quien lo usa.
// SET_DEADEYE_TIMESCALE (RDR.exe+0xAD9070) escribe dos float en [jugador+3D4h]; aqui ademas se guarda lo que habia.
#pragma once
#include <windows.h>
#include <cstdint>
#include <cstring>
#include "log.h"

class DeadEye {
    static constexpr float CASI_NORMAL = 0.98f;  // 1 exacto podria acabar en una division por cero
    float antes_[2]{};
    bool puesto_ = false, dicho_ = false;
    uint32_t mira_ = 0;

    static float* Campo() {  // nullptr si no es esta version del juego o aun no hay jugador
        static const uint8_t es[] = {0x40, 0x53, 0x48, 0x83, 0xEC, 0x30, 0x48, 0x8B, 0x41, 0x10};
        auto* b = (uint8_t*)GetModuleHandleW(L"RDR.exe");
        if (!b) return nullptr;
        __try {
            if (memcmp(b + 0xAD9070, es, sizeof es)) return nullptr;
            auto* j = *(uint8_t**)(b + 0x22DAF30);
            return j && j[0x5E9] ? (float*)(j + 0x3D4) : nullptr;
        } __except (EXCEPTION_EXECUTE_HANDLER) {
            return nullptr;
        }
    }

public:
    void Poner(bool sinLenta, float* f) {
        if (!f) return;
        if (sinLenta) {
            if (f[0] == CASI_NORMAL && f[1] == CASI_NORMAL) return;
            for (int i = 0; i < 2; ++i)
                if (!(f[i] > 0.001f && f[i] <= 1.f)) {  // no es lo que se espera: no se toca
                    if (!dicho_) dicho_ = true, Log("dead eye: valores raros (%g, %g); no se cambia", f[0], f[1]);
                    return;
                }
            for (int i = 0; i < 2; ++i)  // una mision puede haber puesto otro valor: ese es el que se devuelve
                if (f[i] != CASI_NORMAL) antes_[i] = f[i], f[i] = CASI_NORMAL;
            if (!puesto_) Log("dead eye: sin camara lenta (era %g y %g)", antes_[0], antes_[1]);
            puesto_ = true;
        } else if (puesto_) {
            for (int i = 0; i < 2; ++i) if (f[i] == CASI_NORMAL) f[i] = antes_[i];
            puesto_ = false;
            Log("dead eye: camara lenta de vuelta");
        }
    }
    void Tick(bool sinLenta, uint32_t ahora) {
        if ((!sinLenta && !puesto_) || (sinLenta == puesto_ && ahora - mira_ < 250)) return;
        mira_ = ahora;
        __try {
            Poner(sinLenta, Campo());
        } __except (EXCEPTION_EXECUTE_HANDLER) {
        }
    }
};
