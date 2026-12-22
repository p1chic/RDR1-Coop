// Gestos: que animacion esta haciendo un personaje y como ponersela a otro.
// Cada persona de RDR.exe recorre un arbol de acciones; [actor+B0]+B0 es el nodo que esta sonando. Un nodo se identifica por
// la ruta de numeros que lleva a el desde la raiz, igual en todos los PC: se manda la ruta y al otro lado se busca y se pone.
// Es el metodo del multijugador original (RDR.exe 0x4F3550) y de la nativa SET_ACTION_NODE_FOR_ACTOR (0xCDFE00), que solo
// acepta nombres; los nombres no estan en el ejecutable, asi que aqui se hacen los mismos pasos con los numeros.
#pragma once
#include <windows.h>
#include <cstdint>
#include <cstring>
#include <set>
#include "estado.h"
#include "log.h"

namespace gestos {
inline bool g_activo = true;       // ini: gestos=0 lo apaga
inline uint8_t* g_base = nullptr;
inline int g_listo = 0;            // 1 = juego, 2 = simulador de las pruebas, -1 = no se puede
inline unsigned g_puestos = 0, g_negados = 0;
using Prueba = int (*)(int que, int actor, uint32_t* ids, int n);
inline Prueba g_prueba = nullptr;

constexpr uint32_t ACTOR = 0x264690, BUSCAR = 0x587110, PONER = 0xADE310, SOLTAR = 0x588260, COGER = 0x588630, RECARGAR = 0xD1DDE0;

inline bool Listo() {
    if (g_listo) return g_activo && g_listo > 0;
    g_listo = -1;
    if (!(g_base = (uint8_t*)GetModuleHandleW(L"RDR.exe"))) {
        if (HMODULE h = GetModuleHandleW(L"ScriptHookRDR.dll")) g_prueba = (Prueba)GetProcAddress(h, "PruebaGesto");
        if (g_prueba) g_listo = 2;
        return g_activo && g_listo > 0;
    }
    static const struct { uint32_t donde; uint8_t b[12]; } FIRMAS[] = {
        {ACTOR, {0x48, 0x8B, 0x05, 0x71, 0x11, 0x9E, 0x02, 0x0F, 0xB7, 0xD1, 0x48, 0x03}},
        {BUSCAR, {0x48, 0x89, 0x4C, 0x24, 0x08, 0x57, 0x48, 0x83, 0xEC, 0x40, 0x49, 0x8B}},
        {PONER, {0x48, 0x89, 0x5C, 0x24, 0x10, 0x57, 0x48, 0x83, 0xEC, 0x20, 0x48, 0x8B}},
        {SOLTAR, {0x48, 0x89, 0x5C, 0x24, 0x10, 0x57, 0x48, 0x83, 0xEC, 0x20, 0x80, 0xB9}},
        {COGER, {0x40, 0x53, 0x48, 0x83, 0xEC, 0x20, 0x48, 0x8B, 0xD9, 0xB8, 0x01, 0x00}},
        {RECARGAR, {0x48, 0x89, 0x5C, 0x24, 0x10, 0x48, 0x89, 0x74, 0x24, 0x18, 0x55, 0x57}}};
    auto* nt = (IMAGE_NT_HEADERS*)(g_base + ((IMAGE_DOS_HEADER*)g_base)->e_lfanew);
    bool ok = nt->OptionalHeader.SizeOfImage > 0x2C45810;
    for (auto& f : FIRMAS) ok = ok && !memcmp(g_base + f.donde, f.b, sizeof f.b);
    if (ok) g_listo = 1;
    Log(ok ? "gestos: listos" : "gestos: esta version del juego no es la esperada; no se copian");
    return g_activo && ok;
}

// ---- Todo lo que toca la memoria del juego va aqui, con red: si algo falla se apaga y el resto del mod sigue ----
namespace dentro {
template <class T>
inline T& En(void* p, size_t d) { return *(T*)((uint8_t*)p + d); }
inline uint8_t* Actor(int a) { return ((uint8_t * (*)(int))(g_base + ACTOR))(a); }
inline uint8_t* Buscar(const uint32_t* ids, int n) { return ((uint8_t * (*)(const uint32_t*, int, void*))(g_base + BUSCAR))(ids, n, nullptr); }

inline int Leer(int actor, uint32_t* ids, bool& vuelve) {
    __try {
        uint8_t* a = Actor(actor);
        uint8_t* h = a ? En<uint8_t*>(a, 0xB0) : nullptr;
        if (!h) return 0;
        uint8_t *pila[MAX_NODO], *nodo = En<uint8_t*>(h, 0xB0);
        int n = 0;
        for (uint8_t* p = nodo; p; p = En<uint8_t*>(p, 8)) {
            if (n == MAX_NODO) return 0;
            pila[n++] = p;
        }
        for (int i = 0; i < n; ++i) {
            uint8_t* p = pila[n - 1 - i];
            uint8_t* nombre = ((uint8_t * (*)(void*)) En<void**>(p, 0)[1])(p);
            ids[i] = En<uint32_t>(nombre, 8);
        }
        vuelve = n > 1 && Buscar(ids, n) == nodo;
        return n;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return -1;
    }
}
// 1 = puesto, 0 = el juego no lo admite en este personaje, -1 = fallo
inline int Poner(int actor, const uint32_t* ids, int n) {
    __try {
        uint8_t* a = Actor(actor);
        uint8_t* h = a ? En<uint8_t*>(a, 0xB0) : nullptr;
        uint8_t* nodo = h ? Buscar(ids, n) : nullptr;
        if (!nodo) return 0;
        nodo = ((uint8_t * (*)(void*, void*)) En<void**>(nodo, 0)[0x88 / 8])(nodo, h + 0x5E0);  // la variante que le toca, si cumple las condiciones
        if (!nodo) return 0;
        ((void (*)(void*, void*, int))(g_base + PONER))(h, nodo, 0);
        void *nuevo = En<void*>(nodo, 0x20), *viejo = En<void*>(h, 0x5A8);  // el archivo de animaciones del que sale, con su cuenta de usos
        if (nuevo != viejo) {
            if (viejo && InterlockedDecrement(&En<long>(viejo, 0x20)) == 0) ((void (*)(void*))(g_base + SOLTAR))(viejo);
            En<void*>(h, 0x5A8) = nuevo;
            if (nuevo) ((void (*)(void*))(g_base + COGER))(nuevo);
        }
        return 1;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return -1;
    }
}
inline uint8_t* Componente(int actor, size_t cual) {
    uint8_t* a = Actor(actor);
    uint8_t* m = a ? En<uint8_t*>(a, 0x38) : nullptr;
    uint8_t* c = m ? En<uint8_t*>(m, 0xAA8) : nullptr;
    return c ? En<uint8_t*>(c, cual) : nullptr;
}
inline int Recargar(int actor) {  // lo mismo que hacia el juego al llegarle NetProjectile::RemoteReloadEvent (0x4A9762)
    __try {
        uint8_t* arma = Componente(actor, 8);
        if (!arma) return 0;
        ((void (*)(void*))(g_base + RECARGAR))(arma);
        return 1;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return -1;
    }
}
inline int Pelea(int actor) {
    __try {
        uint8_t* p = Componente(actor, 0x80);
        return p && (En<int>(p, 0xC0) != 0 || En<int8_t>(p, 0x554) < 0);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return -1;
    }
}
}  // namespace dentro

inline int Revisar(int r, const char* que) {
    if (r >= 0) return r;
    Log("gestos: fallo al %s; apagados hasta reiniciar el juego", que);
    g_listo = -1;
    return 0;
}

inline uint32_t Huella(const uint32_t* ids, int n) {
    uint32_t h = 2166136261u;
    for (int i = 0; i < n; ++i) h = (h ^ ids[i]) * 16777619u;
    return h;
}

inline bool Peleando(int actor) {
    if (!Listo()) return false;
    return Revisar(g_prueba ? g_prueba(3, actor, nullptr, 0) : dentro::Pelea(actor), "mirar la pelea") != 0;
}
// Anota en e la ruta del nodo que esta sonando. La primera vez que sale cada uno se apunta en el registro.
inline void LeerNodo(int actor, Estado& e, float velocidad) {
    e.nodos = 0;
    if (!Listo()) return;
    uint32_t ids[MAX_NODO]{};
    bool vuelve = true;
    int n = Revisar(g_prueba ? g_prueba(0, actor, ids, MAX_NODO) : dentro::Leer(actor, ids, vuelve), "leer la animacion");
    if (n < 2) return;
    static std::set<uint64_t> vistos;
    uint32_t h = Huella(ids, n);
    if (vistos.size() < 250 && vistos.insert((uint64_t)e.gesto << 32 | h).second) {
        char t[MAX_NODO * 9 + 1]{};
        for (int i = 0; i < n; ++i) snprintf(t + i * 9, 10, "%08X ", ids[i]);
        Log("gestos: nodo %08X gesto=%d paso=%d v=%.1f flags=%02X arma=%d %s: %s", h, e.gesto, e.paso, velocidad, e.flags, e.arma, vuelve ? "se encuentra" : "NO SE ENCUENTRA", t);
    }
    if (!vuelve || e.gesto < GE_SALTO) return;  // andar y estar quieto ya lo hace el propio cuerpo; por la red solo van los gestos
    e.nodos = (uint8_t)n;
    memcpy(e.nodo, ids, n * sizeof *ids);
}
inline bool Poner(int actor, const Estado& e) {
    if (!Listo() || e.nodos < 2) return false;
    static std::set<uint32_t> vistos;
    uint32_t h = Huella(e.nodo, e.nodos);
    bool nuevo = vistos.size() < 250 && vistos.insert(h).second;
    if (nuevo) Log("gestos: poniendo %08X (gesto %d)", h, e.gesto);  // antes de hacerlo: si el juego se cerrase, seria la ultima linea
    int r = Revisar(g_prueba ? g_prueba(1, actor, (uint32_t*)e.nodo, e.nodos) : dentro::Poner(actor, e.nodo, e.nodos), "poner la animacion");
    if (nuevo && !r) Log("gestos: %08X no vale para este personaje", h);
    ++(r ? g_puestos : g_negados);
    return r != 0;
}
inline void Recargar(int actor) {
    if (Listo()) Revisar(g_prueba ? g_prueba(2, actor, nullptr, 0) : dentro::Recargar(actor), "recargar");
}
}  // namespace gestos
