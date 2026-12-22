// Sonido ambiente compartido. En Undead Nightmare cada partida marca si el pueblo esta atacado; con esa marca el juego elige
// entre el ambiente de siempre y el de zombis (RDR.exe 0xDF68FC), y otra apaga el murmullo de la gente. Son de la partida de
// cada uno: de invitado, en un pueblo que tu tienes a salvo y el anfitrion no, sonaba el Blackwater normal.
#pragma once
#include "juego.h"
#include "log.h"

class Sonido {
    int antes_ = -1, puesto_ = -1, visto_ = -2;  // 1 = pueblo atacado, 2 = murmullo de la gente
    uint32_t mirado_ = 0;

    static int DelJuego() {
        static const uint8_t es[] = {0x48, 0x8B, 0x41, 0x10, 0x83, 0x38, 0, 0x48, 0x8B, 0x05, 0x72, 0xC6, 0xCA, 0x01, 0x0F, 0x95, 0xC1, 0x88, 0x88, 0x30, 0x09};
        auto* b = (uint8_t*)GetModuleHandleW(L"RDR.exe");
        if (!b) return -1;
        __try {
            if (memcmp(b + 0xE369E0, es, sizeof es)) return -1;
            uint8_t* p = *(uint8_t* volatile*)(b + 0x2AE3060);
            return p ? (p[0x930] ? 1 : 0) | (p[0x92F] ? 2 : 0) : -1;
        } __except (EXCEPTION_EXECUTE_HANDLER) {
            return -1;
        }
    }
    static void Poner(int v, int hay) {
        if ((v ^ hay) & 1) Nat(N::AUDIO_SET_CURRENT_AREA_IS_UNDER_ZOMBIE_ATTACK, v & 1);
        if ((v ^ hay) & 2) Nat(v & 2 ? N::AUDIO_TURN_ON_WALLA : N::AUDIO_SHUT_OFF_WALLA);
    }

public:
    static int Leer() {
        static auto prueba = (int (*)())GetProcAddress(GetModuleHandleW(L"ScriptHookRDR.dll"), "PruebaSonido");  // solo en el simulador
        return prueba ? prueba() : DelJuego();
    }
    void Anotar(uint32_t ahora) {  // para el registro, en cualquier modo
        if (ahora - mirado_ < 1000) return;
        mirado_ = ahora;
        int v = Leer();
        if (v == visto_) return;
        visto_ = v;
        if (v < 0) Log("sonido: no se puede leer");
        else Log("sonido: pueblo atacado=%d murmullo=%d", v & 1, v >> 1);
    }
    // junto: estoy en el mundo del anfitrion. suyo: lo que suena en su partida, o 255 si no se sabe
    void Tick(bool junto, int suyo) {
        int hay = junto || puesto_ >= 0 ? Leer() : -1;
        if (hay < 0) return;
        if (puesto_ >= 0 && hay != puesto_) antes_ = hay;  // un guion de mi partida lo ha cambiado: eso es lo que se devuelve
        if (junto && suyo <= 3) {
            if (puesto_ < 0) antes_ = hay;
            Poner(suyo, hay);
            puesto_ = suyo;
        } else if (puesto_ >= 0) {
            Poner(antes_, hay);
            puesto_ = -1;
        }
    }
};
