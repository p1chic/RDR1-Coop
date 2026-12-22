// Bajas y precision de la sesion, medidas desde fuera: el juego no da contadores.
// Disparo = baja la municion del arma mientras se dispara. Acierto = un personaje pierde vida por mi culpa y habia un disparo sin gastar.
#pragma once
#include "juego.h"
#include "log.h"
#include <algorithm>
#include <map>
#include <vector>

class Punteria {
    struct Visto {
        float vida;
        bool vivo;
        uint32_t mio;
    };
    std::map<int, Visto> v_;
    std::vector<int> todos_;
    int arma_ = -1, credito_ = 0;
    float balas_ = 0;
    uint32_t tira_ = 0, bala_ = 0, lista_ = 0;

public:
    int disparos = 0, aciertos = 0, bajas = 0;
    int Precision() const { return disparos ? (int)(100.f * aciertos / disparos + 0.5f) : 0; }
    void Olvidar() { v_.clear(), todos_.clear(), arma_ = -1, credito_ = 0; }

    template <class F>
    void Tick(uint32_t ahora, juego::Actor yo, F companero) {
        if (Nat(N::IS_ACTOR_SHOOTING, yo)) tira_ = ahora | 1;
        int arma = Nat(N::GET_WEAPON_IN_HAND, yo);
        float b = arma >= 0 && arma < 200 ? Nat<float>(N::ACTOR_GET_WEAPON_AMMO, yo, arma) : 0;
        if (arma == arma_ && b < balas_ - 0.5f && balas_ - b < 10 && tira_ && (int32_t)(ahora - tira_) < 500) {
            int n = (int)(balas_ - b + 0.5f);
            if (!disparos) Log("punteria: primer disparo, arma %d, municion %.0f -> %.0f", arma, balas_, b);
            disparos += n;
            credito_ += n;
            bala_ = ahora;
        }
        arma_ = arma;
        balas_ = b;
        if (credito_ && (int32_t)(ahora - bala_) > 1500) credito_ = 0;
        if (!pTodos) return;
        if ((int32_t)(ahora - lista_) >= 200) {
            lista_ = ahora;
            todos_.assign(512, 0);
            todos_.resize(std::clamp(pTodos(todos_.data(), 512), 0, 512));
            for (auto i = v_.begin(); i != v_.end();) i = std::find(todos_.begin(), todos_.end(), i->first) == todos_.end() ? v_.erase(i) : std::next(i);
        }
        for (int a : todos_) {
            if (a == yo || !juego::Valido(a) || companero(a)) continue;
            float vida = Nat<float>(N::GET_ACTOR_HEALTH, a);
            auto it = v_.find(a);
            if (it == v_.end()) {
                v_[a] = {vida, Nat(N::IS_ACTOR_ALIVE, a) != 0, 0};
                continue;
            }
            Visto& q = it->second;
            bool vivo = q.vivo && (vida == q.vida || Nat(N::IS_ACTOR_ALIVE, a));
            if (q.vivo && (vida < q.vida - 0.01f || !vivo)) {
                int autor = Nat(N::GET_LAST_ATTACKER, a);
                bool mio = autor == yo;
                if (mio) {
                    q.mio = ahora | 1;
                    if (credito_) --credito_, ++aciertos;
                }
                // en casa de otro, la muerte la da su juego un instante despues de mi bala
                if (!vivo && (mio || (q.mio && (int32_t)(ahora - q.mio) < 3000)) && !Nat(N::IS_ACTOR_ANIMAL, a) && !Nat(N::IS_ACTOR_HORSE, a) && !Nat(N::IS_ACTOR_DRAFT_VEHICLE, a)) ++bajas;
            }
            q.vida = vida;
            q.vivo = vivo;
        }
    }
};
