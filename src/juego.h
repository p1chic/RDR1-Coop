// Llamadas al juego. Firmas comprobadas en RDR.exe 1.0.42: argumentos de 8 bytes; Vector2 = dos float en una casilla.
#pragma once
#include <windows.h>
#include <cstdint>
#include <map>
#include "estado.h"
#include "natives.h"

inline void (*pRegister)(HMODULE, void (*)());
inline void (*pWait)(DWORD);
inline void (*pInit)(uint64_t);
inline void (*pPush)(uint64_t);
inline uint64_t* (*pCall)();
inline int (*pTodos)(int*, int);  // todos los personajes del mundo

inline uint64_t Arg(int v) { return (uint32_t)v; }
inline uint64_t Arg(float v) {
    uint32_t u;
    memcpy(&u, &v, 4);
    return u;
}
inline uint64_t Arg(const void* p) { return (uint64_t)p; }
struct XY {
    float x, y;
};
inline uint64_t Arg(XY v) {
    uint64_t u;
    memcpy(&u, &v, 8);
    return u;
}
template <class R = int, class... A>
R Nat(uint64_t h, A... a) {
    pInit(h);
    (pPush(Arg(a)), ...);
    uint64_t* r = pCall();
    R out{};
    if (r) memcpy(&out, r, sizeof out);
    return out;
}

namespace juego {
using Actor = int;
// ScriptHookRDR, al volver de la nativa, reescribe TODO vector (tambien los de entrada) con 24 bytes: una casilla de
// 8 por coordenada. La nativa los lee juntos. Con un bufer de 16 se corrompia la pila (cierre 0xC0000409, 22-12-2026).
struct Vector {
    alignas(16) float v[16]{};
    Vector() = default;
    explicit Vector(Vec3 p) { v[0] = p.x, v[1] = p.y, v[2] = p.z; }
    const void* Ptr() const { return v; }
    Vec3 Salida() const { return {v[0], v[2], v[4]}; }
};
inline bool Valido(Actor a) { return a != 0 && a != -1 && Nat(N::IS_ACTOR_VALID, a); }
inline Vec3 Pos(Actor a) {
    Vector p;
    Nat(N::GET_POSITION, a, p.Ptr());
    return p.Salida();
}
inline void Teleportar(Actor a, Vec3 p, float rumbo) {
    Nat(N::TELEPORT_ACTOR_WITH_HEADING, a, XY{p.x, p.y}, p.z, rumbo, 1, 1, 1);
}
inline void IrA(Actor a, Vec3 p, int marcha) {
    Vector v(p);
    Nat(N::TASK_GO_TO_COORD, a, v.Ptr(), marcha);
}
inline void DispararA(Actor a, Vec3 p, float seg) {
    Vector v(p);
    Nat(N::TASK_SHOOT_AT_COORD, a, v.Ptr(), seg);
}
struct Pedido { uint32_t uso = 0, pedido = 0; int veces = 0; };
inline std::map<int, Pedido> g_pedidos;  // por modelo
inline bool Cargado(int modelo) {
    if (Nat(N::STREAMING_IS_ACTOR_LOADED, modelo, -1)) {
        auto it = g_pedidos.find(modelo);
        if (it != g_pedidos.end()) it->second.uso = GetTickCount();
        return true;
    }
    uint32_t ahora = GetTickCount();  // cada peticion suma en un contador del juego: no se pide en cada fotograma
    Pedido& p = g_pedidos[modelo];
    if (!p.veces || ahora - p.pedido > 3000) Nat(N::STREAMING_REQUEST_ACTOR, modelo, 1, 0), p.pedido = ahora, ++p.veces;
    p.uso = ahora;
    return false;
}
inline void Usar(int modelo) {
    auto it = g_pedidos.find(modelo);
    if (it != g_pedidos.end()) it->second.uso = GetTickCount();
}
inline void SoltarModelos() {  // lo pedido y sin usar en 3 minutos se devuelve
    uint32_t ahora = GetTickCount();
    for (auto it = g_pedidos.begin(); it != g_pedidos.end();)
        if (ahora - it->second.uso > 180000) {
            while (it->second.veces-- > 0) Nat(N::STREAMING_EVICT_ACTOR, it->first, -1);
            it = g_pedidos.erase(it);
        } else ++it;
}
inline Actor Crear(int modelo, const char* nombre, Vec3 p, float rumbo) {
    int capa = Nat(N::FIND_NAMED_LAYOUT, "rdr1coop");
    if (!capa || !Nat(N::IS_LAYOUTREF_VALID, capa)) capa = Nat(N::CREATE_LAYOUT, "rdr1coop");
    if (!capa) return 0;
    Actor a = Nat(N::CREATE_ACTOR_IN_LAYOUT, capa, nombre, modelo, XY{p.x, p.y}, p.z, XY{0, rumbo}, 0.f);
    return Valido(a) ? a : 0;
}

inline bool LeerLocal(Actor yo, int modelo, uint32_t ahora, Estado& e) {
    e = {};
    e.ms = ahora;
    e.pos = Pos(yo);
    e.rumbo = Nat<float>(N::GET_HEADING, yo);
    e.vida = Nat<float>(N::GET_ACTOR_HEALTH, yo);
    e.modelo = (int16_t)modelo;
    e.montura = -1;
    if (Nat(N::IS_ACTOR_MOUNTED, yo)) {
        Actor m = Nat(N::GET_MOUNT, yo);
        if (Valido(m)) {
            e.montura = (int16_t)Nat(N::GET_ACTOR_ENUM, m);
            e.flags |= F_MONTADO;
        }
    }
    int arma = Nat(N::GET_WEAPON_IN_HAND, yo);
    e.arma = (int16_t)(arma >= 0 && arma < 200 ? arma : -1);
    if (Nat(N::IS_ACTOR_SHOOTING, yo)) e.flags |= F_DISPARA;
    if (Nat(N::IS_ACTOR_CROUCHING, yo)) e.flags |= F_AGACHADO;
    if (!Nat(N::IS_ACTOR_ALIVE, yo)) e.flags |= F_MUERTO;
    if (Nat(N::IS_DLC_ZOMBIEPACK_ACTIVE)) e.flags |= F_UNDEAD;
    int cam = Nat(N::GET_GAME_CAMERA);
    if (cam && cam != -1) {
        Vector d;
        Nat(N::GET_CAMERA_DIRECTION, cam, d.Ptr());
        e.mira = d.Salida();
    }
    return EstadoValido(e);
}
}  // namespace juego
