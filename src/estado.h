// Estado que viaja por la red e interpolacion. Sin dependencias del juego: se prueba aparte.
#pragma once
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <cstring>

struct Vec3 {
    float x = 0, y = 0, z = 0;
};
inline Vec3 operator+(Vec3 a, Vec3 b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline Vec3 operator-(Vec3 a, Vec3 b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline Vec3 operator*(Vec3 a, float k) { return {a.x * k, a.y * k, a.z * k}; }
inline float Len(Vec3 a) { return sqrtf(a.x * a.x + a.y * a.y + a.z * a.z); }

enum : uint8_t { F_DISPARA = 1, F_AGACHADO = 2, F_MONTADO = 4, F_UNDEAD = 8, F_MUERTO = 16, F_CAIDO = 32, F_APUNTA = 64, F_TIRADO = 128 };  // F_TIRADO: por los suelos, sin control del cuerpo

// Gestos que se copian. Hasta la recarga los hace el cuerpo por su cuenta; de GE_SALTO en adelante se le pone la animacion exacta.
enum : uint8_t { GE_NADA, GE_RECARGA, GE_SALTO, GE_GOLPE, GE_LANZA, GE_COBERTURA, GE_TREPA, GE_ESCALERA, GE_NUM };
constexpr int MAX_NODO = 16;

#pragma pack(push, 1)
struct Estado {
    uint32_t ms;  // reloj de quien lo envia
    Vec3 pos;
    float rumbo, vida;
    Vec3 mira;  // direccion de la camara
    int16_t modelo, montura, arma;
    uint8_t flags;
    uint16_t vehiculo;  // carro del anfitrion en el que va sentado (0 = ninguno)
    uint8_t asiento, variante;  // variante: el atuendo del modelo
    uint8_t gesto, paso, nodos;  // paso: 0 quieto, 1 andar, 2 trotar, 3 correr, 4 esprintar (el suyo o el de su caballo)
    uint32_t nodo[MAX_NODO];     // la animacion del gesto (ver gestos.h)
    Vec3 cab;                    // su caballo (modelo en montura, -1 = no tiene), vaya montado o no
    float cabRumbo;
    uint8_t cabMuerto;
    uint8_t atado;     // atado de pies y manos
    uint8_t llevaEn;   // lleva a un personaje atado: 1 al hombro, 2 en el caballo
    uint16_t lleva;    // a quien
};
#pragma pack(pop)

// Nada de lo que llega de la red se usa sin pasar por aqui.
inline bool EstadoValido(const Estado& e) {
    const float v[] = {e.pos.x, e.pos.y, e.pos.z, e.rumbo, e.vida, e.mira.x, e.mira.y, e.mira.z, e.cab.x, e.cab.y, e.cab.z, e.cabRumbo};
    for (float f : v)
        if (!std::isfinite(f) || fabsf(f) > 1e5f) return false;
    return e.modelo >= 0 && e.modelo < 2000 && e.montura >= -1 && e.montura < 2000 && e.arma >= -1 && e.arma < 200 && e.asiento < 8 && e.atado <= 1 && e.llevaEn <= 2 && e.gesto < GE_NUM && e.paso < 8 && e.nodos <= MAX_NODO;
}

inline float DifAngulo(float a, float b) {
    float d = fmodf(a - b, 360.f);
    if (d > 180) d -= 360;
    if (d < -180) d += 360;
    return d;
}

// Una bala desde "boca" hacia "dir" (unitario) pasaria cerca de "quien": 1,2 m mas 15 cm por metro de dispersion.
inline bool EnLineaDeTiro(Vec3 boca, Vec3 dir, Vec3 quien) {
    Vec3 d = quien - boca;
    if (Len(d) < 2.f) return true;
    float t = d.x * dir.x + d.y * dir.y + d.z * dir.z;
    return t > 0 && Len(d - dir * t) < 1.2f + 0.15f * t;
}

struct Muestra {
    Estado e{};
    Vec3 vel, cabVel;
};

class Interpolador {
    static constexpr int N = 32;
    static constexpr uint32_t EXTRAPOLA = 250;
    Estado buf_[N]{};
    int n_ = 0;
    int32_t desfase_ = 0;
    uint32_t ultimo_ = 0;

public:
    uint32_t retraso = 120;  // con paquetes cada 100 ms hace falta mas
    const Estado& Final() const { return buf_[n_ - 1]; }
    void Reset() { n_ = 0; }
    bool Vacio() const { return n_ == 0; }
    uint32_t Ultimo() const { return ultimo_; }

    void Push(const Estado& e, uint32_t ahora) {
        if (n_ && (int32_t)(e.ms - buf_[n_ - 1].ms) <= 0) return;
        int32_t d = (int32_t)(ahora - e.ms);
        // El menor retraso visto es la mejor estimacion del desfase; sube despacio por si deriva el reloj.
        desfase_ = !n_ || d < desfase_ ? d : desfase_ + (d - desfase_ > 50 ? 1 : 0);
        if (n_ == N) memmove(buf_, buf_ + 1, sizeof(Estado) * --n_);
        buf_[n_++] = e;
        ultimo_ = ahora;
    }

    bool Leer(uint32_t ahora, Muestra& m) const {
        if (!n_) return false;
        uint32_t t = ahora - desfase_ - retraso;
        int i = n_ - 1;
        while (i > 0 && (int32_t)(buf_[i].ms - t) > 0) --i;
        const Estado& a = buf_[i];
        if (i == n_ - 1) {  // no hay siguiente: extrapola un poco con la ultima velocidad
            m.e = a;
            m.vel = i ? (a.pos - buf_[i - 1].pos) * (1000.f / (float)(a.ms - buf_[i - 1].ms)) : Vec3{};
            if (Len(m.vel) > 40) m.vel = {};
            int32_t dt = (int32_t)(t - a.ms);
            if (dt > (int32_t)EXTRAPOLA) {
                dt = (int32_t)EXTRAPOLA;
                m.vel = {};
            } else if (dt < 0) dt = 0;
            m.e.pos = a.pos + m.vel * (dt / 1000.f);
            m.cabVel = {};
            return true;
        }
        const Estado& b = buf_[i + 1];
        float span = (float)(b.ms - a.ms), k = (float)(int32_t)(t - a.ms) / span;
        k = k < 0 ? 0 : k > 1 ? 1 : k;
        m.e = k < 0.5f ? a : b;
        m.vel = (b.pos - a.pos) * (1000.f / span);
        m.cabVel = {};
        if (a.montura >= 0 && a.montura == b.montura) {
            Vec3 c = (b.cab - a.cab) * (1000.f / span);
            if (Len(c) < 40) {
                m.cabVel = c;
                m.e.cab = a.cab + (b.cab - a.cab) * k;
                m.e.cabRumbo = a.cabRumbo + DifAngulo(b.cabRumbo, a.cabRumbo) * k;
            }
        }
        if (Len(m.vel) > 40) {  // teletransporte: no se interpola
            m.vel = {};
            return true;
        }
        m.e.pos = a.pos + (b.pos - a.pos) * k;
        m.e.rumbo = a.rumbo + DifAngulo(b.rumbo, a.rumbo) * k;
        return true;
    }
};

// Hora del juego empaquetada (deducido del handler de SET_WEATHER): horas en 15-19, minutos en 20-25, segundos en 26-31.
inline int MinutosDe(int t) { return ((t >> 15) & 31) * 60 + ((t >> 20) & 63); }
inline bool HoraDistinta(int a, int b) {
    int d = abs(MinutosDe(a) - MinutosDe(b));
    return (d > 720 ? 1440 - d : d) > 3;
}
constexpr int TRANSICION_CLIMA = 10 << 26;  // 10 segundos

// Marcha de TASK_GO_TO_COORD: 1 andar, 2 trotar, 3 ESPRINTAR, 4 CORRER, en ese orden (RDR.exe 0xBC9B85 y 0xBC9C15).
// Hasta la 0.11.0 las dos ultimas estaban cambiadas. Los cortes a pie estan por ajustar en el juego.
inline int Marcha(float v, bool montado) {
    if (montado) return v < 2.5f ? 1 : v < 5.8f ? 2 : v < 10.5f ? 4 : 3;
    return v < 2.2f ? 1 : v < 4.f ? 2 : v < 6.f ? 4 : 3;
}
inline int MarchaDePaso(int paso) { return paso == 1 ? 1 : paso == 2 ? 2 : paso == 3 ? 4 : paso == 4 ? 3 : 0; }

// ---- Personajes del mundo compartido ----
constexpr int MAX_GENTE = 42;    // los que caben en un paquete de menos de 1200 bytes
constexpr int MAX_SERES = 126;   // los que se comparten: los 42 primeros en cada envio y el resto por turnos
constexpr int A_CABALLO = 7;     // en 'asiento': no va en un carro, va montado en el personaje 'vehiculo'
enum : uint8_t { G_DISPARA = 1, G_MUERTO = 2, G_HOSTIL = 4, G_MARCA = 8, G_CARRO = 16, G_COMBATE = 32, G_ZOMBI = 64, G_FUERA = 128 };  // G_FUERA: ya no esta (se fue, o es el caballo de un jugador)
#pragma pack(push, 1)
struct GenteItem {
    uint16_t id;
    int16_t modelo, montura, arma;  // montura y arma en un carro: caballo de tiro y cuantos lleva
    uint8_t bando, flags, blanco, rumbo;  // en un carro, blanco afina el rumbo
    uint16_t vehiculo;  // con G_ZOMBI, con que se convirtio (un zombi no va sentado)
    uint8_t asiento;    // 3 bits de asiento y 5 de variante (atuendo)
    Vec3 pos;
};
struct Gente {
    uint32_t ms;
    uint8_t n;
    GenteItem g[MAX_GENTE];
};
constexpr int16_t ARMA_ATADO = -2;  // en GenteItem::arma: esta atado (y sin arma)
struct Ata {  // un jugador ha atado, soltado o enlazado aqui a alguien que lleva otro
    uint8_t de;      // jugador, o DEL_MUNDO y entonces vale id
    uint8_t estado;  // 0 suelto, 1 atado, 2 sujeto con el lazo
    uint16_t id;
    Vec3 pos;
};
inline bool AtaValida(const Ata& a) {
    const float v[] = {a.pos.x, a.pos.y, a.pos.z};
    for (float f : v) if (!std::isfinite(f) || fabsf(f) > 1e5f) return false;
    return a.estado <= 2;
}
struct Toma {  // alguien se ha subido a un caballo que lleva otro: desde ahora es suyo
    uint8_t de;   // jugador que lo tenia, o DEL_MUNDO
    uint16_t id;  // si era del mundo, su numero
};
constexpr uint8_t DEL_MUNDO = 255;
enum : uint8_t { O_PROP, O_USO, O_CONJUNTO, O_NUM };
struct ObjetoItem {  // algo que ha puesto un guion del anfitrion (ver objetos.h)
    uint16_t id;
    uint8_t clase, choca;
    uint32_t recurso;  // 0 = se conoce por el nombre
    char nombre[40];
    Vec3 pos, ori;
};
constexpr int OBJ_PAQUETE = 15, MAX_OBJETOS = 90;
struct Objetos {
    uint8_t n;
    ObjetoItem o[OBJ_PAQUETE];
};
struct Golpe {  // un invitado hiere a un personaje del anfitrion
    uint16_t id;
    float dano;
    uint8_t letal;
};
struct Mision {
    uint8_t activa, cine, muerto, literal, extra;
    uint16_t numero;  // cambia con cada objetivo
    int32_t tipo;
    float tiempo;
    char nombre[40], clave[160];
};
constexpr int MAX_MARCAS = 24;
struct Marca {
    int32_t icono;
    Vec3 pos;
};
struct Marcas {
    uint8_t n;
    Marca m[MAX_MARCAS];
};
#pragma pack(pop)
inline bool MarcasValidas(const Marcas& m) {
    if (m.n > MAX_MARCAS) return false;
    for (int i = 0; i < m.n; ++i) {
        float v[] = {m.m[i].pos.x, m.m[i].pos.y, m.m[i].pos.z};
        for (float f : v)
            if (!std::isfinite(f) || fabsf(f) > 1e5f) return false;
        if (m.m[i].icono < 0 || m.m[i].icono > 1000) return false;
    }
    return true;
}
inline bool ObjetoValido(const ObjetoItem& o) {
    float v[] = {o.pos.x, o.pos.y, o.pos.z, o.ori.x, o.ori.y, o.ori.z};
    for (float f : v) if (!std::isfinite(f) || fabsf(f) > 1e5f) return false;
    int n = 0;
    while (n < (int)sizeof o.nombre && o.nombre[n]) ++n;
    if (n == (int)sizeof o.nombre || o.clase >= O_NUM || (!n && !o.recurso)) return false;
    for (int i = 0; i < n; ++i) {
        char c = o.nombre[i];
        if (!((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_' || c == '-' || c == '.')) return false;
    }
    return o.id != 0;
}
inline bool ObjetosValidos(const Objetos& l, int bytes) {
    if (bytes < 1 || l.n > OBJ_PAQUETE || bytes != 1 + l.n * (int)sizeof(ObjetoItem)) return false;
    for (int i = 0; i < l.n; ++i) if (!ObjetoValido(l.o[i])) return false;
    return true;
}
constexpr int CAB_GENTE = 5;
inline uint8_t RumboA8(float r) { return (uint8_t)(int)floorf(fmodf(fmodf(r, 360.f) + 360.f, 360.f) / 360.f * 256.f); }
inline bool ItemValido(const GenteItem& x) {
    float v[] = {x.pos.x, x.pos.y, x.pos.z};
    for (float f : v)
        if (!std::isfinite(f) || fabsf(f) > 1e5f) return false;
    return !(!x.id || x.modelo < 0 || x.modelo >= 2000 || x.montura < -1 || x.montura >= 2000 || x.arma < ARMA_ATADO || x.arma >= 200 || ((x.flags & G_ZOMBI) && x.vehiculo >= 2000) || (x.blanco > 3 && !(x.flags & G_CARRO)));
}
// Un personaje con un dato raro se quita de la lista; antes se tiraba la lista entera y el invitado se quedaba sin nadie.
inline bool GenteValida(Gente& g, int bytes, int* malos = nullptr) {
    if (bytes < CAB_GENTE || g.n > MAX_GENTE || bytes != CAB_GENTE + g.n * (int)sizeof(GenteItem)) return false;
    int n = 0;
    for (int i = 0; i < g.n; ++i)
        if (ItemValido(g.g[i])) g.g[n++] = g.g[i];
    if (malos) *malos += g.n - n;
    g.n = (uint8_t)n;
    return true;
}
inline bool GolpeValido(const Golpe& g) { return std::isfinite(g.dano) && g.dano >= 0 && g.dano <= 5000; }
inline Estado DeGente(const GenteItem& x, uint32_t ms, Vec3 blanco, bool undead) {
    Estado e{};
    e.ms = ms;
    e.pos = x.pos;
    e.rumbo = (x.rumbo + (x.flags & G_CARRO ? x.blanco / 256.f : 0.f)) * 360.f / 256.f;
    e.vehiculo = x.flags & G_ZOMBI ? 0 : x.vehiculo;
    e.asiento = x.asiento & 7;
    e.variante = x.asiento >> 3;
    e.modelo = x.modelo;
    e.montura = x.montura;
    e.arma = x.arma < 0 ? (int16_t)-1 : x.arma;
    e.atado = x.arma == ARMA_ATADO;
    Vec3 d = blanco - x.pos;
    float l = Len(d);
    if (l > 0.5f) e.mira = d * (1 / l);
    e.flags = (uint8_t)((x.flags & G_DISPARA ? F_DISPARA : 0) | (x.flags & G_MUERTO ? F_MUERTO : 0) | (x.vehiculo && (x.asiento & 7) == A_CABALLO && !(x.flags & (G_CARRO | G_ZOMBI)) ? F_MONTADO : 0) | (undead ? F_UNDEAD : 0));
    return e;
}
