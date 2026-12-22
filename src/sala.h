// Sala de Steam: crear, buscar, entrar, invitar. No mueve datos de juego (eso es red.h).
#pragma once
#include <algorithm>
#include <mutex>
#include <vector>
#include "red.h"
#include "textos.h"
#include "steam.h"

struct SalaInfo {
    SteamID id = 0, anfitrion = 0;
    std::string nombre, quien, mision;
    int jugadores = 0, max = 0;
    bool clave = false, undead = false, compatible = false;
};

// Lo que llega de otros se ensena en pantalla: sin controles ni '<', que ScriptHookRDR toma como formato.
inline std::string Limpio(std::string s, size_t max) {
    std::string o;
    for (unsigned char c : s)
        if (c >= 32 && c != 127 && c != '<' && c != '>') o += (char)c;
    if (o.size() > max) {
        o.resize(max);
        while (!o.empty() && ((unsigned char)o.back() & 0xC0) == 0x80) o.pop_back();
        if (!o.empty() && (unsigned char)o.back() >= 0xC0) o.pop_back();
    }
    return o;
}

class Sala {
public:
    enum Fase { FUERA, CREANDO, ENTRANDO, DENTRO };
    Fase fase = FUERA;
    SteamID id = 0, anfitrion = 0;
    bool soyAnfitrion = false, buscando = false;
    std::vector<SalaInfo> lista;
    std::string error;

    void Iniciar() {
        if (registrado_ || !g_steam.Iniciar()) return;
        registrado_ = true;
        pedir_.sala = pedirTexto_.sala = this;
        g_steam.Registrar(&pedir_, cb::PedirUnirse::ID);
        g_steam.Registrar(&pedirTexto_, cb::PedirUnirseTexto::ID);
        const char* c = strstr(GetCommandLineA(), "+connect_lobby ");  // abierto desde una invitacion
        if (c) Pedir(strtoull(c + 15, nullptr, 10), "linea de ordenes");
    }

    // Invitaciones aceptadas en Steam o en Discord. Se recogen en el hilo del juego.
    void Pedir(SteamID s, const char* via) {
        if (!s) return;
        Log("sala: peticion de unirse por %s", via);
        std::lock_guard<std::mutex> g(m_);
        pedida_ = s;
    }
    SteamID Pedida() {
        std::lock_guard<std::mutex> g(m_);
        SteamID s = pedida_;
        pedida_ = 0;
        return s;
    }

    bool Crear(int tipo, int max, const std::string& nombre, bool clave) {
        if (!g_steam.listo || fase != FUERA) return false;
        nombre_ = Limpio(nombre, 40);
        clave_ = clave;
        max_ = max;
        fase = CREANDO;
        error.clear();
        llamada_ = g_steam.Crear(tipo, max);
        return true;
    }
    bool Entrar(SteamID s) {
        if (!g_steam.listo || fase != FUERA || !s) return false;
        fase = ENTRANDO;
        error.clear();
        llamada_ = g_steam.Entrar(s);
        return true;
    }
    void Buscar() {
        if (!g_steam.listo || buscando) return;
        buscando = true;
        busqueda_ = g_steam.Buscar("mod", "rdr1coop");
    }
    void Salir() {
        if (fase == DENTRO) g_steam.Salir(id);
        if (fase != FUERA) {
            g_steam.Presencia("connect", "");
            g_steam.Presencia("status", "");
        }
        descartar_ = fase == CREANDO || fase == ENTRANDO ? llamada_ : 0;
        descartarCrear_ = fase == CREANDO;
        fase = FUERA;
        id = anfitrion = 0;
        soyAnfitrion = false;
    }
    std::string Enlace() const {
        char b[128];
        snprintf(b, sizeof b, "steam://joinlobby/%u/%llu/%llu", g_steam.app, (unsigned long long)id, (unsigned long long)anfitrion);
        return b;
    }

    // Devuelve true en el momento en que se entra en una sala.
    bool Tick() {
        if (!g_steam.listo) return false;
        if (buscando) Listar();
        if (descartar_) Descartar();
        if (fase == CREANDO) {
            cb::SalaCreada r{};
            int e = g_steam.Resultado(llamada_, r);
            if (!e) return false;
            if (e < 0 || r.resultado != 1) return Fallo(T("Steam no ha podido crear la sala"));
            id = r.sala;
            anfitrion = g_steam.yo;
            soyAnfitrion = true;
            char p[16];
            snprintf(p, sizeof p, "%d", PROTOCOLO);
            g_steam.Poner(id, "mod", "rdr1coop");
            g_steam.Poner(id, "proto", p);
            g_steam.Poner(id, "nombre", nombre_.c_str());
            g_steam.Poner(id, "quien", Limpio(g_steam.MiNombre(), 32).c_str());
            g_steam.Poner(id, "clave", clave_ ? "1" : "0");
            snprintf(p, sizeof p, "%llu", (unsigned long long)g_steam.yo);
            char h[24];
            snprintf(h, sizeof h, "%llu", (unsigned long long)g_steam.yo);
            g_steam.Poner(id, "anfitrion", h);
            return Entrado();
        }
        if (fase == ENTRANDO) {
            cb::SalaEntrada r{};
            int e = g_steam.Resultado(llamada_, r);
            if (!e) return false;
            if (e < 0 || r.respuesta != 1)
                return Fallo(e > 0 && r.respuesta == 4 ? T("La sala está llena") : e > 0 && r.respuesta == 2 ? T("La sala ya no existe") : T("Steam no deja entrar en la sala"));
            id = r.sala;
            SalaInfo i = Leer(id);
            if (!i.compatible) {
                g_steam.Salir(id);
                id = 0;
                return Fallo(T("La sala usa otra versión del mod"));
            }
            // Quien manda es el duenyo de la sala; el dato publicado solo sirve si coincide.
            anfitrion = g_steam.Duenyo(id);
            soyAnfitrion = false;
            if (anfitrion != i.anfitrion || anfitrion == g_steam.yo) {
                g_steam.Salir(id);
                id = 0;
                return Fallo(T("El anfitrión ya no está en la sala"));
            }
            return Entrado();
        }
        return false;
    }
    // Datos que ve el buscador; solo se envian si cambian.
    void Publicar(bool undead, const std::string& mision) {
        if (fase != DENTRO || !soyAnfitrion) return;
        std::string v = std::string(undead ? "u" : "h") + mision;
        if (v == publicado_) return;
        publicado_ = v;
        g_steam.Poner(id, "modo", undead ? "undead" : "historia");
        g_steam.Poner(id, "mision", Limpio(mision, 40).c_str());
    }
    static SalaInfo Leer(SteamID s) {
        SalaInfo i;
        i.id = s;
        i.nombre = Limpio(g_steam.Dato(s, "nombre"), 40);
        i.quien = Limpio(g_steam.Dato(s, "quien"), 32);
        i.mision = Limpio(g_steam.Dato(s, "mision"), 40);
        i.clave = g_steam.Dato(s, "clave") == "1";
        i.undead = g_steam.Dato(s, "modo") == "undead";
        i.anfitrion = strtoull(g_steam.Dato(s, "anfitrion").c_str(), nullptr, 10);
        i.jugadores = g_steam.Miembros(s);
        i.max = g_steam.Limite(s);
        i.compatible = g_steam.Dato(s, "mod") == "rdr1coop" && atoi(g_steam.Dato(s, "proto").c_str()) == PROTOCOLO;
        return i;
    }

private:
    template <class T, void (Sala::*M)(const T&)>
    struct Aviso final : SteamCallbackBase {
        Sala* sala = nullptr;
        void Run(void* p) override { (sala->*M)(*(const T*)p); }
        void Run(void* p, bool, Llamada) override { (sala->*M)(*(const T*)p); }
        int Tam() override { return sizeof(T); }
    };
    void AlPedir(const cb::PedirUnirse& p) { Pedir(p.sala, "Steam"); }
    void AlPedirTexto(const cb::PedirUnirseTexto& p) {
        char t[257]{};
        memcpy(t, p.texto, 256);
        if (const char* c = strstr(t, "+connect_lobby ")) Pedir(strtoull(c + 15, nullptr, 10), "la lista de amigos");
    }
    Aviso<cb::PedirUnirse, &Sala::AlPedir> pedir_;
    Aviso<cb::PedirUnirseTexto, &Sala::AlPedirTexto> pedirTexto_;
    std::mutex m_;
    SteamID pedida_ = 0;
    Llamada llamada_ = 0, busqueda_ = 0, descartar_ = 0;
    bool registrado_ = false, clave_ = false, descartarCrear_ = false;
    int max_ = MAX_JUGADORES;
    std::string nombre_, publicado_;

    bool Fallo(const char* q) {
        Log("sala: %s", q);
        error = q;
        fase = FUERA;
        id = anfitrion = 0;
        return false;
    }
    bool Entrado() {
        fase = DENTRO;
        publicado_.clear();
        char c[64];
        snprintf(c, sizeof c, "+connect_lobby %llu", (unsigned long long)id);
        g_steam.Presencia("connect", c);  // boton "Unirse a la partida" en la lista de amigos
        g_steam.Presencia("status", T("En cooperativo"));
        Log("sala: dentro como %s", soyAnfitrion ? "anfitrion" : "invitado");
        return true;
    }
    void Descartar() {  // se cancelo antes de que Steam contestara: no quedarse dentro sin saberlo
        cb::SalaCreada c{};
        cb::SalaEntrada n{};
        int e = descartarCrear_ ? g_steam.Resultado(descartar_, c) : g_steam.Resultado(descartar_, n);
        if (!e) return;
        SteamID s = descartarCrear_ ? c.sala : n.sala;
        if (e > 0 && s) g_steam.Salir(s);
        descartar_ = 0;
    }
    void Listar() {
        cb::ListaSalas r{};
        int e = g_steam.Resultado(busqueda_, r);
        if (!e) return;
        buscando = false;
        lista.clear();
        for (uint32_t i = 0; e > 0 && i < r.n && i < 50; ++i) {
            SalaInfo s = Leer(g_steam.SalaN((int)i));
            if (s.id && !s.nombre.empty()) lista.push_back(s);
        }
        std::stable_sort(lista.begin(), lista.end(), [](auto& a, auto& b) { return a.compatible > b.compatible; });
        Log("sala: %u partidas encontradas", (unsigned)lista.size());
    }
};
