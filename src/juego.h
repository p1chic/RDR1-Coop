// Llamadas al juego. Firmas comprobadas en RDR.exe 1.0.42: argumentos de 8 bytes; Vector2 = dos float en una casilla.
#pragma once
#include <windows.h>
#include <cstdint>
#include <map>
#include "estado.h"
#include "gestos.h"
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
// Solo para carros. En una persona o un caballo NO vale para corregir poco a poco: con indicadores o sin ellos, la nativa
// reinicia el arbol de animacion (RDR.exe 0xAD4A3D -> 0xCF01F0) y se deslizan tiesos. Paso en la 0.10.0.
inline void Recolocar(Actor a, Vec3 p, float rumbo) {
    Nat(N::TELEPORT_ACTOR_WITH_HEADING, a, XY{p.x, p.y}, p.z, rumbo, 0, 0, 0);
}
// Donde esta la camara y hacia donde mira. El juego guarda la direccion como tercera fila de su matriz, que apunta hacia
// atras: el sentido se saca de tu propio personaje, que siempre esta delante. El identificador puede ser negativo.
inline int g_sentidoCam = 0;
inline bool Camara(Actor yo, Vec3& ojo, Vec3& dir) {
    int cam = Nat(N::GET_GAME_CAMERA);
    if (!cam || cam == -1) return false;
    Vector p, d;
    Nat(N::GET_CAMERA_POSITION, cam, p.Ptr());
    Nat(N::GET_CAMERA_DIRECTION, cam, d.Ptr());
    ojo = p.Salida();
    dir = d.Salida();
    if (!g_sentidoCam) {
        Vec3 a = Pos(yo) + Vec3{0, 1.2f, 0} - ojo;
        float l = Len(a), c = a.x * dir.x + a.y * dir.y + a.z * dir.z;
        if (l < 1 || l > 12 || fabsf(c) < 0.7f * l) return false;  // en una escena o recien cargado: ya se vera
        g_sentidoCam = c < 0 ? -1 : 1;
    }
    dir = dir * (float)g_sentidoCam;
    return true;
}
// En que va montado, o 0. (IS_ACTOR_MOUNTED no sirve: dice si alguien va montado ENCIMA de ese actor; mira +0x894, el jinete.)
inline Actor Montura(Actor a) {
    Actor m = Nat(N::GET_MOUNT, a);
    return Valido(m) ? m : 0;
}
// Tirado por el suelo sin control. Solo cuenta si dura algo, si no dura demasiado y si antes se le ha visto de pie.
inline bool Tirado(Actor a, uint32_t ahora) {
    static uint32_t desde = 0;
    static bool visto = false;
    if (!Nat(N::IS_ACTOR_RAGDOLL, a)) return visto = true, desde = 0, false;
    if (!desde) desde = ahora | 1;
    return visto && (int32_t)(ahora - desde) > 250 && (int32_t)(ahora - desde) < 10000;
}
inline void ApuntarA(Actor a, Vec3 p, float seg) {
    Vector v(p);
    Nat(N::TASK_POINT_GUN_AT_COORD, a, v.Ptr(), seg);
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
    if (!p.veces || (int32_t)(ahora - p.pedido) > 3000) Nat(N::STREAMING_REQUEST_ACTOR, modelo, 1, 0), p.pedido = ahora, ++p.veces;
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
// variante: el atuendo. CREATE_ACTOR_IN_LAYOUT pone siempre el 0 (RDR.exe 0x22116E): todos iguales, y no como su original.
inline Actor Crear(int modelo, const char* nombre, Vec3 p, float rumbo, int variante = 0) {
    int capa = Nat(N::FIND_NAMED_LAYOUT, "rdr1coop");
    if (!capa || !Nat(N::IS_LAYOUTREF_VALID, capa)) capa = Nat(N::CREATE_LAYOUT, "rdr1coop");
    if (!capa) return 0;
    Actor a = Nat(N::CREATE_ACTOR_VARIATION_IN_LAYOUT, capa, nombre, modelo, variante, XY{p.x, p.y}, p.z, XY{0, rumbo}, 0.f);
    return Valido(a) ? a : 0;
}

// El caballo de este jugador: en el que va; a pie, el ultimo en que monto mientras este a mano y, si no, el que acude al silbido.
inline Actor g_ultimo = 0, g_caballo = 0;
inline Actor MiCaballo(Actor yo, Actor montado) {
    if (montado) return g_caballo = g_ultimo = montado;
    Vec3 p = Pos(yo);
    auto cerca = [&](Actor a, float d) { return Valido(a) && Nat(N::IS_ACTOR_HORSE, a) && Len(Pos(a) - p) < d; };
    if (cerca(g_ultimo, 40)) return g_caballo = g_ultimo;
    for (Actor a : {(Actor)Nat(N::GET_ACTORS_HORSE, yo), (Actor)Nat(N::GET_MOST_RECENT_MOUNT, yo), g_ultimo})
        if (cerca(a, 200)) return g_caballo = a;
    return g_caballo = 0;
}
inline bool NombreDeLazo(const char* n) {
    __try {
        return n && (strstr(n, "asso") || strstr(n, "ASSO"));
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}
inline bool EsLazo(int arma) {  // por su nombre; el 21 es el que salia en el registro al usarlo
    static int8_t sabe[200]{};
    if (arma < 0 || arma >= 200) return false;
    if (!sabe[arma]) {
        auto* n = (const char*)Nat<uint64_t>(N::GET_WEAPON_INTERNAL_NAME, arma);
        sabe[arma] = NombreDeLazo(n) || (!n && arma == 21) ? 1 : -1;
        if (sabe[arma] > 0) Log("el lazo es el arma %d", arma);
    }
    return sabe[arma] > 0;
}
inline int Variante(Actor a) { return std::clamp((int)Nat(N::GET_CURRENT_ACTOR_ENUM_VARIATION, a), 0, 255); }
inline bool LeerLocal(Actor yo, int modelo, uint32_t ahora, Estado& e) {
    e = {};
    e.ms = ahora;
    e.pos = Pos(yo);
    e.rumbo = Nat<float>(N::GET_HEADING, yo);
    e.vida = Nat<float>(N::GET_ACTOR_HEALTH, yo);
    e.modelo = (int16_t)modelo;
    e.montura = -1;
    Actor monta = Montura(yo);
    if (Actor m = MiCaballo(yo, monta)) {
        e.montura = (int16_t)Nat(N::GET_ACTOR_ENUM, m);
        e.cab = Pos(m);
        e.cabRumbo = Nat<float>(N::GET_HEADING, m);
        e.cabMuerto = !Nat(N::IS_ACTOR_ALIVE, m);
    }
    if (monta) e.flags |= F_MONTADO;
    if (Nat(N::GET_ACTOR_ENUM, yo) == modelo) e.variante = (uint8_t)Variante(yo);
    if (Tirado(yo, ahora)) e.flags |= F_TIRADO;
    int arma = Nat(N::GET_WEAPON_IN_HAND, yo);
    e.arma = (int16_t)(arma >= 0 && arma < 200 ? arma : -1);
    if (Nat(N::IS_ACTOR_SHOOTING, yo)) e.flags |= F_DISPARA;
    if (Nat(N::IS_ACTOR_CROUCHING, yo)) e.flags |= F_AGACHADO;
    if (Nat(N::IS_PLAYER_WEAPON_ZOOMED, yo)) e.flags |= F_APUNTA;
    if (!Nat(N::IS_ACTOR_ALIVE, yo)) e.flags |= F_MUERTO;
    if (Nat(N::IS_DLC_ZOMBIEPACK_ACTIVE)) e.flags |= F_UNDEAD;
    Actor anda = monta ? monta : yo;
    e.paso = (uint8_t)std::clamp((int)Nat(N::GET_ACTOR_GAIT_TYPE, anda), 0, 4);
    if (Nat(N::IS_ACTOR_RELOADING, yo)) e.gesto = GE_RECARGA;
    else if (monta || Nat(N::IS_ACTOR_INSIDE_VEHICLE, yo)) e.gesto = GE_NADA;
    else if (Nat(N::IS_ACTOR_JUMPING, yo)) e.gesto = GE_SALTO;
    else if (Nat(N::IS_ACTOR_USING_LEDGE, yo)) e.gesto = GE_TREPA;
    else if (Nat(N::IS_ACTOR_ON_LADDER, yo)) e.gesto = GE_ESCALERA;
    else if (Nat(N::IS_ACTOR_THROWING, yo)) e.gesto = GE_LANZA;
    else if (gestos::Peleando(yo)) e.gesto = GE_GOLPE;
    else if (Nat(N::IS_ACTOR_USING_COVER, yo)) e.gesto = GE_COBERTURA;
    static Vec3 antes;
    static uint32_t cuando;
    float dt = (ahora - cuando) / 1000.f;
    gestos::LeerNodo(yo, e, dt > 0.001f && dt < 1 ? Len(e.pos - antes) / dt : 0);
    antes = e.pos, cuando = ahora;
    Vec3 ojo;
    Camara(yo, ojo, e.mira);
    return EstadoValido(e);
}
}  // namespace juego
