// Tu modelo de verdad: SWITCH_PLAYER_TO_ENUM apunta el cambio y el juego se lo pone al mismo actor, asi que las misiones no lo notan.
// Solo a pie, vivo y con el control: ni en cinematicas ni montado. Al recargar la partida el juego vuelve al suyo y se repite.
// 'cambio_en_curso' en el .ini delata si el juego se cerro justo despues de cambiar: entonces se apaga solo.
#pragma once
#include "juego.h"
#include "log.h"

class Disfraz {
    juego::Actor quien_ = 0;
    int suyo_ = -1, suyaVar_ = 0;  // lo que llevaba el jugador
    int puesto_ = -1;              // lo que lleva por nosotros; -1 = lo suyo
    int ultimo_ = -1;              // el ultimo que se le puso
    int fallido_ = -2;             // -2 = ninguno (-1 es "volver a lo suyo")
    uint32_t listo_ = 0, hecho_ = 0;
    float max_ = 0, vida_ = 0;

    static void Marca(const char* ruta, bool si) { WritePrivateProfileStringA("coop", "cambio_en_curso", si ? "1" : nullptr, ruta); }
    void Cambiar(int m, int var, juego::Actor yo, uint32_t ahora, const char* ruta) {
        max_ = Nat<float>(N::GET_ACTOR_MAX_HEALTH, yo);
        vida_ = Nat<float>(N::GET_ACTOR_HEALTH, yo);
        Marca(ruta, true);
        Log("disfraz: de %d a %d, variante %d", (int)Nat(N::GET_ACTOR_ENUM, yo), m, var);
        Nat(N::SWITCH_PLAYER_TO_ENUM, m, var);
        hecho_ = ahora | 1;
    }

public:
    void Olvidar() { quien_ = 0, puesto_ = -1, listo_ = 0; }
    // quiero = -1: el modelo del juego. Devuelve true si ese personaje no se puede llevar (una vez por personaje).
    bool Tick(uint32_t ahora, juego::Actor yo, int quiero, bool puede, const char* ruta) {
        if (hecho_ && (int32_t)(ahora - hecho_) > 1000 && max_ > 0) {  // el cambio puede traer la vida del otro
            float m = Nat<float>(N::GET_ACTOR_MAX_HEALTH, yo), v = Nat<float>(N::GET_ACTOR_HEALTH, yo);
            Log("disfraz: hecho, modelo %d, vida %.0f/%.0f (antes %.0f/%.0f)", (int)Nat(N::GET_ACTOR_ENUM, yo), v, m, vida_, max_);
            if (m > 0 && fabsf(m - max_) > 0.5f && Nat(N::IS_ACTOR_ALIVE, yo)) {
                Nat(N::SET_ACTOR_MAX_HEALTH, yo, max_);
                Nat(N::SET_ACTOR_HEALTH, yo, max_ * (std::min)(1.f, v / m));
            }
            max_ = 0;
        }
        if (hecho_ && (int32_t)(ahora - hecho_) > 10000) hecho_ = 0, Marca(ruta, false);
        if (yo != quien_) {
            int m = Nat(N::GET_ACTOR_ENUM, yo);
            if (m < 0) return false;
            quien_ = yo, listo_ = ahora;
            if (m == ultimo_ && suyo_ >= 0 && m != suyo_) puesto_ = m;  // el script empezo de nuevo con el nuestro puesto: el suyo es el de antes
            else {
                puesto_ = -1, suyo_ = m;
                suyaVar_ = (std::max)(0, (int)Nat(N::GET_CURRENT_ACTOR_ENUM_VARIATION, yo));
            }
        }
        if (quiero == suyo_) quiero = -1;  // el de siempre, con la ropa que llevaba
        if (quiero != fallido_) fallido_ = -2;
        if (quiero == puesto_ || quiero == fallido_) return false;
        if (!puede) {
            listo_ = ahora;
            return false;
        }
        if ((int32_t)(ahora - listo_) < 1500 || (hecho_ && (int32_t)(ahora - hecho_) < 2000)) return false;
        int m = quiero < 0 ? suyo_ : quiero;
        if (Nat(N::GET_ACTOR_ENUM_VARIATION_COUNT, m) < 1) {
            Log("disfraz: el modelo %d no tiene variantes", m);
            fallido_ = quiero;
            return true;
        }
        if (!juego::Cargado(m)) return false;
        Cambiar(m, quiero < 0 ? suyaVar_ : 0, yo, ahora, ruta);
        puesto_ = quiero;
        if (quiero >= 0) ultimo_ = quiero;
        return false;
    }
    void Mantener() const { if (puesto_ >= 0) juego::Usar(puesto_); }  // que no se suelte mientras se lleva puesto
};
