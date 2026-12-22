// Menu de pausa sin congelar el mundo, solo con companeros conectados.
// RDR.exe tiene 94 comprobaciones: "si el juego esta en pausa (estado 4) y NO es una partida en linea, para esto".
// "Es en linea" es un byte del gestor (+0x1634) que en PC siempre vale 0 y que tambien miran otras cosas (red, menus), asi que
// no se toca: 93 de ellas pasan a mirar el byte de relleno de al lado (+0x1635). A 0, el juego se comporta como el original.
// 0x1F6D91 es la que carga el mapa: el menu de pausa lo pide y solo se atiende con el juego parado o "en linea". Hasta la
// 0.12.0 no se cambiaba, y con companeros el mapa no se abria nunca.
// La que falta (0x3F5F3F) decide si el raton maneja el menu o la camara: con el menu abierto tiene que ser siempre el menu.
#pragma once
#include <windows.h>
#include <cstdint>
#include <cstring>
#include "log.h"

class Pausa {
    static constexpr uint32_t GESTOR = 0x2C456B8, ESTADO = 0x22D9BD0, EN_LINEA = 0x1634, NUESTRO = 0x1635;
    static constexpr uint32_t SITIOS[] = {  // donde empieza el 0x1634 dentro de cada comparacion
    0x1EE5AD, 0x1F47C7, 0x1F5B86, 0x1F5C8E, 0x1F6A94, 0x1F6B3D, 0x1F6D91, 0x1F7094, 0x1F7435, 0x1F74AE, 0x1F75BC, 0x1F7778, 0x1F7805,
    0x1F7951, 0x1F79C0, 0x1F8206, 0x1F84C6, 0x204ECE, 0x26152B, 0x2F03F6, 0x2F0647, 0x2F08D8, 0x34C9A4, 0x34F785, 0x37770B,
    0x377723, 0x377B21, 0x377D87, 0x377F2E, 0x378922, 0x378952, 0x378C76, 0x37A7A0, 0x37A7F1, 0x37C180, 0x37E39C, 0x37FD17,
    0x37FDB9, 0x380310, 0x38FC39, 0x3B0B06, 0x3B1662, 0x3B2338, 0x3B7947, 0x3C6688, 0x3C75F8, 0x3CEA01, 0x3CEAB7, 0x3D2B6E,
    0x3FE869, 0x3FEDAB, 0x3FEDEB, 0x401775, 0x401879, 0x405432, 0x41036B, 0x41056B, 0x4112D2, 0x4123C4, 0x417447,
    0x4264A4, 0x42671C, 0x42C978, 0x53689E, 0x57C97B, 0x57E19A, 0x5B489E, 0x5C5D40, 0x5C5DEB, 0x5C6628, 0x5C8A52, 0x5CBD9A,
    0x5CC45B, 0x5ED5BB, 0x61CB10, 0x61D5C3, 0x61D6D7, 0x62DA27, 0x62DAC2, 0x64AAB8, 0x64D0EE, 0x6722D3, 0x672653, 0x67F6C5,
    0x6B1BB2, 0x6B3CE4, 0x6B4A46, 0x6F455F, 0x6F877B, 0x70C43E, 0x720979, 0x72128F, 0xCF28B7,
    };
    uint8_t* base_ = nullptr;
    int listo_ = 0;  // 1 = parcheado, -1 = esta version no es la esperada
    bool activa_ = false, menu_ = false;
    uint32_t desde_ = 0;
    unsigned vueltas_ = 0;
    int diag_[4]{};
    int mapa_ = 0;  // 1 = el menu lo ha pedido, 2 = cargando, 4 = casillas listas, 8 = dibujado
    void Mapa() {
        __try {
            uint8_t* p = *(uint8_t* volatile*)(base_ + 0x2C456D0);
            if (p && (p[0x12E] & 0x20)) mapa_ |= 1;
            if (base_[0x2AC50BB]) mapa_ |= 2;
            if (base_[0x2AC5104]) mapa_ |= 4;
            if (base_[0x2AC52AA]) mapa_ |= 8;
        } __except (EXCEPTION_EXECUTE_HANDLER) {
        }
    }

    int Estado() const { return *(volatile int*)(base_ + ESTADO); }
    // Para el registro: quien tiene el raton (menu del juego o camara) y si el personaje tiene el control.
    void Diagnostico(int (&v)[4]) const {
        __try {
            if (auto* r = *(uint8_t* volatile*)(base_ + 0x2AAC8D0)) v[0] = r[9], v[1] = r[10];
            if (auto* j = *(uint8_t* volatile*)(base_ + 0x22DAF30)) v[2] = j[0x43F], v[3] = *(uint16_t*)(j + 0x104);
        } __except (EXCEPTION_EXECUTE_HANDLER) {
        }
    }
    void Escribir(bool si) {
        __try {
            if (uint8_t* g = *(uint8_t* volatile*)(base_ + GESTOR)) g[NUESTRO] = si;
        } __except (EXCEPTION_EXECUTE_HANDLER) {
        }
    }

public:
    static constexpr int NUM = sizeof SITIOS / sizeof *SITIOS;
    // Todo o nada: si una sola comparacion no es la esperada, no se cambia ninguna.
    static bool Parchear(uint8_t* base) {
        for (uint32_t s : SITIOS) {
            const uint8_t* p = base + s;
            uint32_t v;
            memcpy(&v, p, 4);
            if (v != EN_LINEA || (p[-2] != 0x80 && p[-2] != 0x38 && p[-3] != 0x80 && p[-3] != 0x38)) return false;
        }
        for (uint32_t s : SITIOS) {
            DWORD v;
            if (!VirtualProtect(base + s, 1, PAGE_EXECUTE_READWRITE, &v)) return false;  // las ya cambiadas leen un 0: igual que antes
            base[s] = NUESTRO & 0xFF;
            VirtualProtect(base + s, 1, v, &v);
        }
        FlushInstructionCache(GetCurrentProcess(), nullptr, 0);
        return true;
    }
    void Tick(bool quiere, uint32_t ahora) {
        if (!listo_ && quiere) {
            auto* b = (uint8_t*)GetModuleHandleW(nullptr);
            auto* nt = (IMAGE_NT_HEADERS*)(b + ((IMAGE_DOS_HEADER*)b)->e_lfanew);
            bool ok = nt->OptionalHeader.SizeOfImage > GESTOR + 8;
            if (ok) base_ = b, Escribir(false), ok = Parchear(b);
            listo_ = ok ? 1 : -1;
            Log(ok ? "pausa: %d comprobaciones listas; con companeros el juego no se para" : "pausa: esta version del juego no es la esperada; se queda como esta", NUM);
        }
        if (listo_ != 1) return;
        if (quiere || activa_) Escribir(quiere);
        activa_ = quiere;
        bool m = quiere && Estado() == 4;
        if (m && !menu_) desde_ = ahora, vueltas_ = 0, mapa_ = 0;
        if (m) Diagnostico(diag_), Mapa();
        vueltas_ += m;
        if (!m && menu_) Log("pausa: menu abierto %.1f s con el juego en marcha (%u vueltas del mod; raton %d %d, menu %d, control %d; mapa %d)", (ahora - desde_) / 1000.f, vueltas_, diag_[0], diag_[1], diag_[2], diag_[3], mapa_);
        menu_ = m;
    }
    bool Menu() const { return menu_; }
};
