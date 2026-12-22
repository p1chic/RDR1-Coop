// El dano que recibe un jugador. El juego (RDR.exe 0xAE5A40) multiplica el de un enemigo a un jugador por una tabla que va con la
// dificultad (1; 1; 0,8; 0,6; 0,45; 0,35) y por la escala que le pongan los guiones ([salud+164]). La copia de un invitado no es
// un jugador para el juego y no pasa por ahi: sin esto el invitado recibia hasta el triple que el anfitrion.
#pragma once
#include <algorithm>
#include "gestos.h"

namespace dano {
constexpr float GOLPE_MAX = 50;  // lo mas que quita un enemigo de una vez a un companero: nadie cae de un solo golpe
namespace dentro {
inline uint8_t* Salud(int yo) {
    static const uint8_t es[] = {0x48, 0x63, 0x05, 0x13, 0xA8, 0xFF, 0x01};  // la lectura de la dificultad
    if (gestos::g_listo == 0) gestos::Listo();
    if (gestos::g_listo != 1 || memcmp(gestos::g_base + 0xAE5CD6, es, sizeof es)) return nullptr;
    uint8_t* a = gestos::dentro::Actor(yo);
    return a ? *(uint8_t**)(a + 0x60) : nullptr;
}
inline float Escala(int yo, int& nivel) {
    __try {
        uint8_t* s = Salud(yo);
        if (!s) return 1;
        nivel = *(int*)(gestos::g_base + 0x2AE04F0);
        float t = nivel >= 0 && nivel < 6 ? ((float*)(gestos::g_base + 0x1C4FF68))[nivel] : 1.f, g = *(float*)(s + 0x164);
        return t * (g >= 0 && g <= 4 ? g : 1.f);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return 1;
    }
}
inline void Marcar(int yo, float d) {
    __try {
        if (uint8_t* s = Salud(yo)) *(float*)(s + 0x84) = *(float*)(s + 0x88) = *(float*)(gestos::g_base + 0x2314D3C), *(float*)(s + 0x8C) = d;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
    }
}
}  // namespace dentro
inline float Escala(int yo) {
    static float dicha = -1;
    int nivel = -1;
    float e = dentro::Escala(yo, nivel);
    if (e != dicha) Log("dano: escala de los enemigos a un jugador %.2f (dificultad %d)", dicha = e, nivel);
    return e;
}
// La vida se quita a mano: que al juego le conste que acaban de herirte
inline void Marcar(int yo, float d) { dentro::Marcar(yo, d); }
}  // namespace dano
