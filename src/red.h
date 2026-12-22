// Anfitrion/invitado por Steam o por IP (UDP), sin hilos: se llama desde el script en cada fotograma.
#pragma once
#include <winsock2.h>
#include <ws2tcpip.h>
#include <cstdint>
#include "estado.h"
#include "log.h"
#include "steam.h"
#include <algorithm>
#include <functional>
#include <map>
#include <vector>

constexpr int MAX_JUGADORES = 4;  // 0 = anfitrion
constexpr uint32_t MAGIA = 0x31434452;  // "RDC1"
constexpr uint8_t PROTOCOLO = 8;

enum Tipo : uint8_t { T_HOLA = 1, T_BIENVENIDA, T_LLENO, T_ESTADO, T_MUNDO, T_ADIOS, T_LISTA, T_CLAVE_MAL, T_EXPULSADO, T_GENTE, T_GOLPE, T_HERIDO, T_LEVANTA, T_MISION, T_MARCAS, T_BALA, T_ABRE, T_TOMA, T_OBJETOS, T_ATA };

#pragma pack(push, 1)
struct Cabecera {
    uint32_t magia;
    uint8_t version, tipo, jugador, reservado;
    uint32_t seq;
    uint64_t clave;
};
struct Mundo {
    int32_t hora, clima;
    uint8_t undead, fuego;  // fuego: se puede herir a los companeros
    uint8_t sonido;         // ver sonido.h; 255 = no se sabe
};
struct Herido {  // el anfitrion avisa a un invitado de que le han dado
    float dano;
    uint8_t deJugador;  // si no, es de un enemigo de su mundo
};
struct Bala {  // un invitado ha herido a otro jugador
    uint8_t quien;
    float dano;
};
constexpr int NOMBRE = 33;
struct Lista {  // quien es quien; la manda el anfitrion
    char nombre[MAX_JUGADORES][NOMBRE];
    uint8_t activo[MAX_JUGADORES];
};
struct Paquete {
    Cabecera c;
    union {
        Estado estado;
        Mundo mundo;
        Lista lista;
        char nombre[NOMBRE];
        Gente gente;
        Golpe golpe;
        Toma toma;
        Ata ata;
        Objetos objetos;
        Mision mision;
        Marcas marcas;
        Bala bala;
        Herido herido;
        uint8_t quien;
    };
    Paquete() { memset(this, 0, sizeof *this); }
};
#pragma pack(pop)

inline uint64_t HashClave(const char* s) {
    uint64_t h = 14695981039346656037ull;
    for (; *s; ++s) h = (h ^ (uint8_t)*s) * 1099511628211ull;
    return h;
}

struct Dir {  // steam != 0: por Steam. Si no, por IP
    SteamID steam = 0;
    sockaddr_in ip{};
    bool operator==(const Dir& o) const {
        if (steam || o.steam) return steam == o.steam;
        return ip.sin_port == o.ip.sin_port && ip.sin_addr.s_addr == o.ip.sin_addr.s_addr;
    }
};

class Red {
public:
    enum Fin { NADA, LLENA, CLAVE_MAL, EXPULSADO, SIN_RESPUESTA, CERRADA };
    Fin fin = NADA;  // por que se acabo, para ensenarlo
    std::string nombres[MAX_JUGADORES];
    struct Eventos {
        virtual void AlEstado(int jugador, const Estado&) = 0;
        virtual void AlMundo(const Mundo&) = 0;
        virtual void AlSalir(int jugador) = 0;
        virtual void AlEntrar(int jugador) = 0;
        virtual void AlGente(const Gente&) = 0;
        virtual void AlGolpe(int jugador, const Golpe&) = 0;
        virtual void AlHerido(float dano, bool deJugador) = 0;
        virtual void AlBala(int de, int a, float dano) = 0;
        virtual void AlLevantar() = 0;
        virtual void AlMision(const Mision&) = 0;
        virtual void AlMarcas(const Marcas&) = 0;
        virtual void AlObjetos(const Objetos&) = 0;
        virtual void AlAta(int jugador, const Ata&) = 0;
        virtual void AlToma(int jugador, const Toma&) = 0;
    };

    // miembro: solo se escucha a quien esta en la sala. sinClave: invitados directos del anfitrion.
    void AbrirSteam(SteamID anfitrion, uint64_t clave, const std::string& nombre, std::function<bool(SteamID)> miembro,
                    std::function<bool(SteamID)> sinClave, std::function<std::vector<SteamID>()> miembros) {
        Cerrar();
        Preparar(anfitrion == g_steam.yo, clave, nombre);
        miembro_ = miembro;
        sinClave_ = sinClave;
        miembros_ = miembros;
        sesion_.clear();
        steam_ = true;
        if (!anfitrion_) pares_[0].dir.steam = anfitrion;
        Log("red: %s por Steam", anfitrion_ ? "anfitrion" : "invitado");
    }

    bool Abrir(bool anfitrion, const char* ip, uint16_t puerto, uint64_t clave, const std::string& nombre) {
        Cerrar();
        Preparar(anfitrion, clave, nombre);
        WSADATA w;
        if (WSAStartup(MAKEWORD(2, 2), &w)) return Fallo("WSAStartup");
        s_ = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
        if (s_ == INVALID_SOCKET) return Fallo("socket");
        u_long si = 1;
        ioctlsocket(s_, FIONBIO, &si);
        BOOL no = FALSE;  // un puerto cerrado al otro lado no debe romper recvfrom
        DWORD r;
        WSAIoctl(s_, _WSAIOW(IOC_VENDOR, 12), &no, sizeof no, nullptr, 0, &r, nullptr, nullptr);
        sockaddr_in a{};
        a.sin_family = AF_INET;
        a.sin_port = anfitrion ? htons(puerto) : 0;
        if (bind(s_, (sockaddr*)&a, sizeof a)) return Fallo("bind (puerto ocupado?)");
        if (!anfitrion) {
            Par& p = pares_[0];
            p.dir.ip.sin_family = AF_INET;
            p.dir.ip.sin_port = htons(puerto);
            if (inet_pton(AF_INET, ip, &p.dir.ip.sin_addr) != 1) return Fallo("ip no valida");
        }
        Log("red: %s, puerto %u", anfitrion ? "anfitrion" : "invitado", puerto);
        return true;
    }

    bool Abierta() const { return steam_ || s_ != INVALID_SOCKET; }
    bool Conectado() const { return Abierta() && yo_ >= 0; }
    int Yo() const { return yo_; }
    unsigned genteLlega = 0, genteRota = 0;  // listas de personajes recibidas e ilegibles
    int genteMala = 0;                       // personajes sueltos descartados
    bool Activo(int j) const { return j == yo_ || activo_[j]; }
    bool Anfitrion() const { return anfitrion_; }

    void Tick(uint32_t ahora, Eventos& ev) {
        if (!Abierta()) return;
        if (steam_) AbrirSesiones(ahora);
        for (int i = 0; i < 256 && Abierta(); ++i) {
            Paquete p;
            Dir de;
            int n = Leer(p, de);
            if (n < 0) break;
            if (steam_ && (de.steam == g_steam.yo || !miembro_(de.steam))) continue;
            if (anfitrion_ && n >= (int)sizeof(Cabecera) && p.c.magia == MAGIA && p.c.tipo == T_HOLA) {
                if (std::find(vetados_.begin(), vetados_.end(), de.steam) != vetados_.end()) {
                    Responder(de, T_EXPULSADO);
                    continue;
                }
                if (p.c.clave != clave_ && !(steam_ && sinClave_(de.steam))) {
                    Responder(de, T_CLAVE_MAL);
                    continue;
                }
                p.c.clave = clave_;
            }
            // Los rechazos no llevan la clave: solo valen si vienen del anfitrion y aun no se ha entrado
            if (!anfitrion_ && yo_ < 0 && n >= (int)sizeof(Cabecera) && p.c.magia == MAGIA && de == pares_[0].dir &&
                (p.c.tipo == T_CLAVE_MAL || p.c.tipo == T_LLENO || p.c.tipo == T_EXPULSADO)) {
                Acabar(p.c.tipo == T_LLENO ? LLENA : p.c.tipo == T_CLAVE_MAL ? CLAVE_MAL : EXPULSADO, ev);
                return;
            }
            if (!anfitrion_ && yo_ < 0 && p.c.tipo == T_BIENVENIDA && de == pares_[0].dir) clave_ = p.c.clave;
            if (n >= (int)sizeof(Cabecera) && p.c.magia == MAGIA && p.c.version == PROTOCOLO && p.c.clave == clave_)
                Recibir(p, n - (int)sizeof(Cabecera), de, ahora, ev);
        }
        for (int i = 0; i < MAX_JUGADORES; ++i)
            if (pares_[i].activo && ahora - pares_[i].visto > (steam_ ? 4 * ESPERA : ESPERA)) {
                Log("red: jugador %d sin respuesta", i);
                Soltar(i, ev, SIN_RESPUESTA);
                if (!Abierta()) return;
            }
        if (!anfitrion_ && yo_ < 0) {
            if (!intentando_) intentando_ = true, intento_ = ahora;
            if (ahora - intento_ > (steam_ ? ESPERA_STEAM : ESPERA)) return Acabar(SIN_RESPUESTA, ev);
            if (ahora - hola_ > 1000) {
                hola_ = ahora;
                char n[NOMBRE]{};
                strncpy_s(n, nombre_.c_str(), _TRUNCATE);
                Enviar(pares_[0], T_HOLA, 0, n, sizeof n);
            }
        }
        if (anfitrion_ && ahora - lista_ > 2000) {
            lista_ = ahora;
            EnviarLista();
        }
        if (steam_ && ahora - latido_ > 1000)  // la sala avisa antes que el tiempo de espera
            for (int i = 0; i < MAX_JUGADORES; ++i)
                if (pares_[i].activo && !miembro_(pares_[i].dir.steam)) {
                    Log("red: el jugador %d ha dejado la sala", i);
                    Soltar(i, ev, CERRADA);
                    if (!Abierta()) return;
                }
        if (ahora - latido_ > 1000) {  // sigue vivo aunque el juego no de estado (cinematica, carga)
            latido_ = ahora;
            Difundir(T_BIENVENIDA, yo_, nullptr, 0, -1);
        }
    }

    void EnviarEstado(const Estado& e) { Difundir(T_ESTADO, yo_, &e, sizeof e, -1); }
    void EnviarMundo(const Mundo& m) { Difundir(T_MUNDO, yo_, &m, sizeof m, -1); }
    // Mundo compartido
    void EnviarGente(const Gente& g) { Difundir(T_GENTE, 0, &g, CAB_GENTE + g.n * (int)sizeof(GenteItem), -1); }
    void EnviarObjetos(const Objetos& l) { Difundir(T_OBJETOS, 0, &l, 1 + l.n * (int)sizeof(ObjetoItem), -1); }
    void EnviarMision(const Mision& m) { Difundir(T_MISION, 0, &m, sizeof m, -1); }
    void EnviarMarcas(const Marcas& m) { Difundir(T_MARCAS, 0, &m, sizeof m, -1); }
    void EnviarGolpe(const Golpe& g) { if (!anfitrion_) Difundir(T_GOLPE, yo_, &g, sizeof g, -1); }
    void EnviarAta(const Ata& t) {
        if (!anfitrion_) Difundir(T_ATA, yo_, &t, sizeof t, -1);
        else if (t.de > 0 && t.de < MAX_JUGADORES && pares_[t.de].activo) Enviar(pares_[t.de], T_ATA, 0, &t, sizeof t);
    }
    void EnviarToma(const Toma& t) {  // al anfitrion; el se lo pasa a su dueno
        if (!anfitrion_) Difundir(T_TOMA, yo_, &t, sizeof t, -1);
        else if (t.de > 0 && t.de < MAX_JUGADORES && pares_[t.de].activo) Enviar(pares_[t.de], T_TOMA, 0, &t, sizeof t);
    }
    void EnviarHerido(int j, float d, bool deJugador) {
        Herido h{d, deJugador};
        if (anfitrion_ && pares_[j].activo) Enviar(pares_[j], T_HERIDO, 0, &h, sizeof h);
    }
    void EnviarBala(int j, float d) {
        Bala b{(uint8_t)j, d};
        if (!anfitrion_) Difundir(T_BALA, yo_, &b, sizeof b, -1);
    }
    void EnviarLevanta(int j) {
        uint8_t q = (uint8_t)j;
        if (!anfitrion_) Difundir(T_LEVANTA, yo_, &q, 1, -1);
        else if (j > 0 && j < MAX_JUGADORES && pares_[j].activo) Enviar(pares_[j], T_LEVANTA, 0, &q, 1);
    }
    void Cerrar() {
        if (!Abierta()) return;
        if (yo_ >= 0) Difundir(T_ADIOS, yo_, nullptr, 0, -1);
        if (s_ != INVALID_SOCKET) closesocket(s_);
        s_ = INVALID_SOCKET;
        steam_ = false;
        yo_ = -1;
        for (auto& a : activo_) a = false;
    }
    void Expulsar(int j, Eventos& ev) {
        if (!anfitrion_ || j < 1 || j >= MAX_JUGADORES || !pares_[j].activo) return;
        if (pares_[j].dir.steam) vetados_.push_back(pares_[j].dir.steam);
        Enviar(pares_[j], T_EXPULSADO, 0, nullptr, 0);
        Log("red: expulsado el jugador %d", j);
        Soltar(j, ev, NADA);
    }

private:
    struct Par {
        Dir dir;
        bool activo = false;
        uint32_t visto = 0;
        uint32_t seqDe[MAX_JUGADORES]{};
    };
    static constexpr uint32_t ESPERA_STEAM = 60000;  // la primera ruta entre dos casas puede tardar
    static constexpr uint32_t ESPERA = 30000;  // en pausa el juego no ejecuta scripts
    SOCKET s_ = INVALID_SOCKET;
    bool anfitrion_ = false, steam_ = false, intentando_ = false;
    bool activo_[MAX_JUGADORES]{};
    std::string nombre_;
    std::function<bool(SteamID)> miembro_, sinClave_;
    std::function<std::vector<SteamID>()> miembros_;
    std::map<SteamID, int> sesion_;  // ultimo estado visto, para el registro
    uint32_t abre_ = 0;
    std::vector<SteamID> vetados_;
    uint32_t intento_ = 0, lista_ = 0, latido_ = 0;
    uint64_t clave_ = 0;
    int yo_ = -1;
    uint32_t seq_ = 0, hola_ = 0, seqGente_ = 0;
    Par pares_[MAX_JUGADORES];  // invitado: solo el 0. anfitrion: del 1 en adelante

    void Preparar(bool anfitrion, uint64_t clave, const std::string& nombre) {
        anfitrion_ = anfitrion;
        clave_ = clave;
        nombre_ = nombre;
        yo_ = anfitrion ? 0 : -1;
        fin = NADA;
        intentando_ = false;
        vetados_.clear();
        intento_ = hola_ = lista_ = latido_ = seqGente_ = 0;
        for (int i = 0; i < MAX_JUGADORES; ++i) pares_[i] = Par{}, nombres[i].clear(), activo_[i] = false;
        if (anfitrion) nombres[0] = nombre;
    }
    // El anfitrion acepta a los de la sala y les escribe primero; el invitado, solo al anfitrion.
    void AbrirSesiones(uint32_t ahora) {
        if (ahora - abre_ < 500) return;
        abre_ = ahora;
        for (SteamID q : miembros_()) {
            if (!q || q == g_steam.yo || (!anfitrion_ && q != pares_[0].dir.steam)) continue;
            if (std::find(vetados_.begin(), vetados_.end(), q) == vetados_.end() && g_steam.Aceptar(q) && !sesion_.count(q)) Log("red: sesion aceptada");
            bool dentro = false;
            for (auto& p : pares_) dentro |= p.activo && p.dir.steam == q;
            if (anfitrion_ && !dentro) {
                Dir d;
                d.steam = q;
                Responder(d, T_ABRE);  // las versiones que no lo conocen lo ignoran
            }
            int motivo = 0;
            std::string t;
            int e = g_steam.Sesion(q, motivo, t);
            auto it = sesion_.find(q);
            if (it != sesion_.end() && it->second == e) continue;
            sesion_[q] = e;
            Log("red: sesion de Steam en estado %d, motivo %d %s", e, motivo, t.c_str());
        }
    }
    int Leer(Paquete& p, Dir& de) {
        if (steam_) return g_steam.Recibir(&p, sizeof p, de.steam);
        int l = sizeof de.ip;
        return recvfrom(s_, (char*)&p, sizeof p, 0, (sockaddr*)&de.ip, &l);
    }
    void Responder(const Dir& a, uint8_t tipo) {
        uint64_t k = clave_;
        clave_ = 0;  // un rechazo no revela la clave
        Par x;
        x.dir = a;
        Enviar(x, tipo, 0, nullptr, 0);
        clave_ = k;
    }
    void Acabar(Fin f, Eventos& ev) {
        for (int j = 0; j < MAX_JUGADORES; ++j)
            if (activo_[j]) ev.AlSalir(j);
        yo_ = -1;
        Cerrar();
        fin = f;
        Log("red: fin de la conexion (%d)", f);
    }
    void EnviarLista() {
        Lista l{};
        for (int i = 0; i < MAX_JUGADORES; ++i) {
            l.activo[i] = i == 0 || pares_[i].activo;
            strncpy_s(l.nombre[i], nombres[i].c_str(), _TRUNCATE);
        }
        Difundir(T_LISTA, 0, &l, sizeof l, -1);
    }
    static std::string Texto(const char* p) {
        std::string o;
        for (int i = 0; i < NOMBRE - 1 && p[i]; ++i)
            if ((unsigned char)p[i] >= 32 && p[i] != '<' && p[i] != '>') o += p[i];
        return o.empty() ? "Forastero" : o;
    }
    bool Fallo(const char* q) {
        Log("ERROR red: %s (%d)", q, WSAGetLastError());
        if (s_ != INVALID_SOCKET) closesocket(s_);
        s_ = INVALID_SOCKET;
        return false;
    }
    void Enviar(Par& p, uint8_t tipo, int jugador, const void* d, int n) {
        Paquete q{};
        q.c = {MAGIA, PROTOCOLO, tipo, (uint8_t)jugador, 0, ++seq_, clave_};
        if (n) memcpy(&q.estado, d, n);
        n += (int)sizeof(Cabecera);
        if (p.dir.steam) g_steam.Enviar(p.dir.steam, &q, n, tipo == T_ESTADO || tipo == T_GENTE ? ENVIO_RAPIDO : ENVIO_SEGURO | ENVIO_REABRE);
        else if (s_ != INVALID_SOCKET) sendto(s_, (char*)&q, n, 0, (sockaddr*)&p.dir.ip, sizeof p.dir.ip);
    }
    void Difundir(uint8_t tipo, int jugador, const void* d, int n, int menos) {
        if (!Conectado()) return;
        for (int i = 0; i < MAX_JUGADORES; ++i)
            if (pares_[i].activo && i != menos) Enviar(pares_[i], tipo, jugador, d, n);
    }
    void Soltar(int i, Eventos& ev, Fin f) {
        if (!anfitrion_) return Acabar(f, ev);
        pares_[i].activo = activo_[i] = false;
        ev.AlSalir(i);
        nombres[i].clear();
        Difundir(T_ADIOS, i, nullptr, 0, i);
        EnviarLista();
    }
    void Recibir(Paquete& p, int n, const Dir& de, uint32_t ahora, Eventos& ev) {
        int par = -1;
        for (int i = 0; i < MAX_JUGADORES; ++i)
            if (pares_[i].activo && pares_[i].dir == de) par = i;
        if (anfitrion_ && p.c.tipo == T_HOLA) {
            for (int i = 1; par < 0 && i < MAX_JUGADORES; ++i)
                if (!pares_[i].activo) {
                    pares_[i] = Par{};
                    pares_[i].dir = de;
                    pares_[i].activo = true;
                    par = i;
                    activo_[i] = true;
                    nombres[i] = n >= NOMBRE ? Texto(p.nombre) : "Forastero";
                    if (steam_) nombres[i] = Texto(g_steam.Nombre(de.steam).c_str());  // el nombre de verdad
                    Log("red: entra el jugador %d", i);
                    ev.AlEntrar(i);
                }
            if (par < 0) {
                Responder(de, T_LLENO);
                return;
            }
            pares_[par].visto = ahora;
            Enviar(pares_[par], T_BIENVENIDA, par, nullptr, 0);
            EnviarLista();
            return;
        }
        if (!anfitrion_ && yo_ < 0) {
            if (!(de == pares_[0].dir) || p.c.tipo != T_BIENVENIDA || p.c.jugador < 1 || p.c.jugador >= MAX_JUGADORES) return;
            yo_ = p.c.jugador;
            pares_[0].activo = activo_[0] = true;
            pares_[0].visto = ahora;
            Log("red: conectado como jugador %d", yo_);
            return;
        }
        if (par < 0) return;
        Par& q = pares_[par];
        q.visto = ahora;
        int quien = anfitrion_ ? par : p.c.jugador;  // un invitado solo puede hablar por si mismo
        if (quien < 0 || quien >= MAX_JUGADORES || quien == yo_) return;
        switch (p.c.tipo) {
            case T_ESTADO:
                if (n != sizeof(Estado) || !EstadoValido(p.estado)) return;
                if (q.seqDe[quien] && (int32_t)(p.c.seq - q.seqDe[quien]) <= 0) return;  // llego tarde
                q.seqDe[quien] = p.c.seq;
                ev.AlEstado(quien, p.estado);
                if (anfitrion_) Difundir(T_ESTADO, quien, &p.estado, sizeof(Estado), quien);
                break;
            case T_MUNDO:
                if (!anfitrion_ && quien == 0 && n == sizeof(Mundo)) ev.AlMundo(p.mundo);
                break;
            case T_GENTE:
                if (anfitrion_ || quien != 0) return;
                ++genteLlega;
                if (!GenteValida(p.gente, n, &genteMala)) return void(++genteRota);
                if (seqGente_ && (int32_t)(p.c.seq - seqGente_) <= 0) return;
                seqGente_ = p.c.seq;
                ev.AlGente(p.gente);
                break;
            case T_GOLPE:
                if (anfitrion_ && n == sizeof(Golpe) && GolpeValido(p.golpe)) ev.AlGolpe(quien, p.golpe);
                break;
            case T_OBJETOS:
                if (!anfitrion_ && quien == 0 && ObjetosValidos(p.objetos, n)) ev.AlObjetos(p.objetos);
                break;
            case T_ATA:
                if (n != sizeof(Ata) || !AtaValida(p.ata) || p.ata.de == quien) return;
                if (anfitrion_ && p.ata.de > 0 && p.ata.de < MAX_JUGADORES) EnviarAta(p.ata);
                else if (p.ata.de == yo_ || (anfitrion_ && p.ata.de == DEL_MUNDO)) ev.AlAta(quien, p.ata);
                break;
            case T_TOMA:
                if (n != sizeof(Toma) || p.toma.de == quien) return;
                if (anfitrion_ && p.toma.de > 0 && p.toma.de < MAX_JUGADORES) EnviarToma(p.toma);
                else if (p.toma.de == yo_ || (anfitrion_ && p.toma.de == DEL_MUNDO)) ev.AlToma(quien, p.toma);
                break;
            case T_HERIDO:
                if (!anfitrion_ && quien == 0 && n == sizeof(Herido) && std::isfinite(p.herido.dano) && p.herido.dano > 0) ev.AlHerido(p.herido.dano, p.herido.deJugador != 0);
                break;
            case T_BALA:
                if (anfitrion_ && n == sizeof(Bala) && p.bala.quien < MAX_JUGADORES && p.bala.quien != quien && std::isfinite(p.bala.dano) && p.bala.dano > 0 && p.bala.dano <= 5000)
                    ev.AlBala(quien, p.bala.quien, p.bala.dano);
                break;
            case T_LEVANTA:
                if (n != 1 || p.quien >= MAX_JUGADORES) return;
                if (p.quien == yo_) ev.AlLevantar();
                else if (anfitrion_) EnviarLevanta(p.quien);
                break;
            case T_MISION:
                if (!anfitrion_ && quien == 0 && n == sizeof(Mision)) {
                    Mision m = p.mision;
                    m.nombre[sizeof m.nombre - 1] = m.clave[sizeof m.clave - 1] = 0;
                    if (!std::isfinite(m.tiempo)) return;
                    ev.AlMision(m);
                }
                break;
            case T_MARCAS:
                if (!anfitrion_ && quien == 0 && n == sizeof(Marcas) && MarcasValidas(p.marcas)) ev.AlMarcas(p.marcas);
                break;
            case T_ADIOS:
                Log("red: sale el jugador %d", quien);
                if (anfitrion_ || quien == 0) Soltar(par, ev, CERRADA);
                else ev.AlSalir(quien), activo_[quien] = false;
                break;
            case T_EXPULSADO:
                if (!anfitrion_) Acabar(EXPULSADO, ev);
                break;
            case T_LISTA:
                if (anfitrion_ || quien != 0 || n != sizeof(Lista)) return;
                for (int i = 0; i < MAX_JUGADORES; ++i) {
                    if (i == yo_) continue;
                    bool a = p.lista.activo[i] != 0, antes = activo_[i];
                    nombres[i] = a ? Texto(p.lista.nombre[i]) : "";
                    activo_[i] = a;
                    if (a && !antes) ev.AlEntrar(i);
                    if (!a && antes) ev.AlSalir(i);
                }
                break;
        }
    }
};
