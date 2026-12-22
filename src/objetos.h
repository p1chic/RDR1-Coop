// Objetos que un guion pone en el mundo (gatlings, cajas, hogueras...). El juego del invitado no los tiene: su guion no ha corrido.
// La gatling no es un vehiculo ni un arma: es un objeto y, encima, un "gringo", el punto de uso que deja manejarla.
// Aqui se apunta cada creacion (lo llama la sonda) para que el anfitrion la cuente y el invitado la repita.
#pragma once
#include <cstring>
#include "estado.h"
#include "juego.h"
#include "log.h"

namespace objetos {
struct Apunte {
    int num = 0;  // el de este juego
    uint16_t id = 0;
    ObjetoItem o{};
    Vec3 donde;       // la ultima vez que se miro
    uint8_t quieto = 0;
};
inline Apunte g_lista[512];
inline unsigned g_n = 0;
inline uint16_t g_id = 0;
inline unsigned g_vistos = 0;

inline void Anotar(int num, uint8_t clase, const char* nombre, uint32_t id, const float* pos, const float* ori, bool choca) {
    if (num <= 0) return;
    Apunte a;
    a.num = num;
    a.id = ++g_id ? g_id : ++g_id;
    a.o.id = a.id;
    a.o.clase = clase;
    a.o.recurso = id;
    a.o.choca = choca;
    if (nombre) {
        const char* b = nombre;
        for (const char* c = nombre; *c; ++c) if (*c == '/' || *c == '\\') b = c + 1;
        if (strlen(b) >= sizeof a.o.nombre) return;
        strcpy_s(a.o.nombre, b);
    }
    a.o.pos = a.donde = {pos[0], pos[1], pos[2]};
    a.o.ori = {ori[0], ori[1], ori[2]};
    if (!ObjetoValido(a.o)) return;
    g_lista[g_n++ % 512] = a;
    if (++g_vistos <= 150) Log("objeto: %s '%s' %08X en (%.1f, %.1f, %.1f)", clase == O_PROP ? "objeto" : clase == O_USO ? "punto de uso" : "conjunto", a.o.nombre, id, pos[0], pos[1], pos[2]);
}
// Los que siguen ahi, quietos y cerca. Los que se mueven van en la mano de alguien o atados a algo: esos no se repiten.
inline void Repasar(Vec3 yo, std::vector<ObjetoItem>& sale) {
    sale.clear();
    for (auto& a : g_lista) {
        if (!a.num) continue;
        if (!Nat(N::IS_OBJECT_VALID, a.num)) {
            a.num = 0;
            continue;
        }
        if (Len(a.o.pos - yo) > 260) continue;
        if (a.o.clase == O_PROP) {
            juego::Vector p, r;
            if (!Nat(N::GET_OBJECT_POSITION, a.num, p.Ptr())) continue;
            Vec3 q = p.Salida();
            a.quieto = Len(q - a.donde) < 0.02f ? (uint8_t)(std::min)(a.quieto + 1, 100) : 0;
            a.donde = q;
            if (a.quieto < 3) continue;
            if (Len(q - a.o.pos) > 0.05f) {
                Nat(N::GET_OBJECT_ORIENTATION, a.num, r.Ptr());
                a.o.pos = q;
                a.o.ori = r.Salida();
            }
        }
        if (ObjetoValido(a.o) && sale.size() < MAX_OBJETOS) sale.push_back(a.o);
    }
}
inline bool Mismo(const ObjetoItem& a, const ObjetoItem& b) { return a.clase == b.clase && a.recurso == b.recurso && !_stricmp(a.nombre, b.nombre) && Len(a.pos - b.pos) < 2; }
inline bool HayPropio(const ObjetoItem& o) {  // el guion de este juego tambien lo ha puesto
    for (auto& a : g_lista) if (a.num && Mismo(a.o, o) && Nat(N::IS_OBJECT_VALID, a.num)) return true;
    return false;
}

// Invitado: los del anfitrion, creados aqui
class Copias {
    struct Copia {
        ObjetoItem o{};
        int num = 0;
        uint32_t visto = 0, pedido = 0, desde = 0;
        bool fallo = false;
        char nombre[16]{};
    };
    std::map<uint16_t, Copia> copias_;
    unsigned cuenta_ = 0;
    uint32_t tick_ = 0;

    static void Quitar(Copia& c) {
        if (c.num && Nat(N::IS_OBJECT_VALID, c.num)) Nat(N::DESTROY_OBJECT, c.num);
        c.num = 0;
    }
    static uint32_t Recurso(const ObjetoItem& o) {  // 0 = este juego no lo tiene
        if (o.recurso) return o.recurso;
        if (o.clase != O_CONJUNTO) return (uint32_t)Nat(N::GET_ASSET_ID, (const void*)o.nombre, o.clase == O_PROP ? 0 : 1);
        for (int t = 2; t <= 13; ++t) if (int r = Nat(N::GET_ASSET_ID, (const void*)o.nombre, t)) return (uint32_t)r;
        return 0;
    }
    bool Crear(Copia& c, uint32_t ahora) {
        const ObjetoItem& o = c.o;
        uint32_t r = Recurso(o);
        if (!r) return false;
        int id = (int)r;
        uint64_t hay = o.clase == O_PROP ? N::STREAMING_IS_PROP_LOADED : o.clase == O_USO ? N::STREAMING_IS_GRINGO_LOADED : N::STREAMING_IS_PROPSET_LOADED;
        if (!(Nat(hay, id) & 0xFF)) {
            if (!c.pedido || (int32_t)(ahora - c.pedido) > 5000) {
                c.pedido = ahora | 1;
                if (o.clase == O_PROP) Nat(N::STREAMING_REQUEST_PROP, id, 0);
                else Nat(o.clase == O_USO ? N::STREAMING_REQUEST_GRINGO : N::STREAMING_REQUEST_PROPSET, id);
            }
            return (int32_t)(ahora - c.desde) < 30000;
        }
        int capa = Nat(N::FIND_NAMED_LAYOUT, "rdr1coop");
        if (!capa || !Nat(N::IS_LAYOUTREF_VALID, capa)) capa = Nat(N::CREATE_LAYOUT, "rdr1coop");
        if (!capa) return true;
        XY p{o.pos.x, o.pos.y}, q{o.ori.x, o.ori.y};
        snprintf(c.nombre, sizeof c.nombre, "coop_o%u", ++cuenta_ % 100000);
        const void* n = c.nombre;
        if (o.clase == O_USO) c.num = Nat(N::CREATE_GRINGO_IN_LAYOUT_BY_ID, capa, n, id, p, o.pos.z, q, o.ori.z);
        else if (o.clase == O_PROP) c.num = Nat(N::CREATE_PROP_IN_LAYOUT_BY_ID, capa, n, id, p, o.pos.z, q, o.ori.z, (int)o.choca, 0, 0);
        else c.num = Nat(N::CREATE_PROPSET_IN_LAYOUT, capa, n, (const void*)o.nombre, p, o.pos.z, q, o.ori.z);
        Log("objeto del anfitrion: '%s' %08X -> %d", o.nombre, r, c.num);
        return c.num > 0;
    }

public:
    void Llegan(const Objetos& l, uint32_t ahora) {
        for (int i = 0; i < l.n; ++i) {
            Copia& c = copias_[l.o[i].id];
            if (!c.visto) c.desde = ahora;
            else if (!Mismo(c.o, l.o[i])) Quitar(c), c.fallo = false, c.desde = ahora;
            c.o = l.o[i];
            c.visto = ahora | 1;
        }
    }
    void Tick(uint32_t ahora) {
        if ((int32_t)(ahora - tick_) < 100) return;
        tick_ = ahora;
        int hechos = 0;  // de uno en uno: que no se note
        for (auto it = copias_.begin(); it != copias_.end();) {
            Copia& c = it->second;
            if ((int32_t)(ahora - c.visto) > 12000) {
                Quitar(c);
                it = copias_.erase(it);
                continue;
            }
            if (c.num && !Nat(N::IS_OBJECT_VALID, c.num)) c.num = 0;
            if (!c.num && !c.fallo && hechos < 1 && !HayPropio(c.o)) {
                bool va = Crear(c, ahora);
                hechos += c.num != 0;
                if (va) {
                    ++it;
                    continue;
                }
                c.fallo = true;
                Log("objeto del anfitrion: '%s' %08X no se puede poner aqui", c.o.nombre, c.o.recurso);
            }
            ++it;
        }
    }
    int Hay() const {
        int n = 0;
        for (auto& c : copias_) n += c.second.num != 0;
        return n;
    }
    void Soltar() {
        for (auto& c : copias_) Quitar(c.second);
        copias_.clear();
    }
    void Olvidar() { copias_.clear(); }
};
}  // namespace objetos
