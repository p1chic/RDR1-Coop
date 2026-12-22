// Un companero remoto: lo crea, lo mueve y lo borra en este juego.
#pragma once
#include "juego.h"
#include "log.h"
#include "mapa.h"
#include "cadaver.h"
#include "personajes.h"
#include <algorithm>
#include <vector>

class Companero {
    Interpolador buf_;
    juego::Actor actor_ = 0, caballo_ = 0;  // un personaje del anfitrion va en el caballo de otro Companero; un jugador, en el suyo
    juego::Actor cadaver_ = 0, era_ = 0;    // en que ha convertido el juego su cuerpo tirado, y que numero tenia
    int id_ = 0, modelo_ = -1, montura_ = -1, arma_ = -1;  // montura_: modelo en el que va montado; caballoM_: el de su caballo, vaya o no en el
    int caballoM_ = -1;
    bool cabMuerto_ = false, cabQuieto_ = false, esCaballo_ = false;
    uint32_t cabOrden_ = 0, cabLejos_ = 0, cabGira_ = 0, cedido_ = 0, busca_ = 0, cayo_ = 0, hueco_ = 0;
    uint32_t ajuste_ = 0, apunta_ = 0;
    bool agachado_ = false;
    int porque_ = -1;
    Vec3 rumboOrden_{};
    bool tumbado_ = false;  // el cuerpo esta tirado en el suelo porque su jugador lo esta
    int variante_ = -1;     // atuendo puesto a la copia
    uint32_t vestido_ = 0, suelo_ = 0, lejos_ = 0, encara_ = 0, sube_ = 0;
    float vidaReal_ = 100, golpeT_ = 0;
    int golpes_ = 0, zombi_ = -1;
    juego::Actor reservado_ = 0;
    bool noMontar_ = false, atado_ = false, pideAta_ = false;
    uint32_t esperaAta_ = 0, ataLejos_ = 0, lazo_ = 0;
    Ata ata_{};
    uint32_t zombiEn_ = 0;
    uint32_t ataque_ = 0;
    uint8_t gesto_ = 0;        // el que se le ha puesto a la copia
    bool gestoVale_ = false, recarga_ = false, guardada_ = false;
    uint32_t nodo_ = 0, sinArma_ = 0, saca_ = 0;
    uint32_t golpeEn_ = 0;
    uint32_t orden_ = 0, disparo_ = 0, espera_ = 0, tp_ = 0, amigo_ = 0;
    bool quieto_ = false, tira_ = false, caido_ = false;
    int hostil_ = 0, malo_ = -1;  // malo_: modelo que este juego no consigue cargar
    uint32_t cargando_ = 0;
    bool npc_ = false, vulnerable_ = false, muerto_ = false;
    int marca_ = 0, blip_ = 0, sentado_ = 0, asiento_ = -1;
    std::vector<juego::Actor> tiros_;
    uint32_t letal_ = 0, muertoEn_ = 0;
    Estado ult_{};
    char nombre_[24]{}, nombreC_[24]{};

public:
    float error = 0, errorMax = 0;
    unsigned saltos = 0;

    static constexpr float VIDA = 5000;  // de sobra: solo sirve para medir los golpes
    int id = 0, bando = 0;               // personaje del anfitrion (0 = hueco libre)
    bool hostil = false, marcado = false, carro = false;
    bool combate = false;                // peleando ahora mismo
    int zombi = -1;                      // con que lo ha convertido el juego en zombi
    juego::Actor victima = 0;            // a quien ataca, en este juego
    int tiro = 0;                        // carro: cuantos caballos lleva

    void Id(int i) { id_ = i; }
    void Personaje(int i) {
        id = id_ = i;
        npc_ = true;
        buf_.retraso = 220;
    }
    void Soltar() {
        Olvidar();
        id = 0;
        hostil = marcado = carro = combate = false;
        zombi = -1;
        victima = 0;
        tiro = 0;
    }
    // El cuerpo de un personaje ya muerto, para que se quede en el suelo aunque el anfitrion deje de hablar de el
    juego::Actor DejarCuerpo() {
        if (!npc_ || carro || sentado_ || !juego::Valido(actor_) || Nat(N::IS_ACTOR_ALIVE, actor_)) return 0;
        juego::Actor a = actor_;
        actor_ = 0;
        return a;
    }
    int Vehiculo() const { return ult_.vehiculo; }
    int Asiento() const { return ult_.asiento; }
    bool Montado() const { return montura_ >= 0; }
    bool Presente() const { return actor_ || tumbado_; }  // tiene cuerpo aqui, aunque el juego ya lo haya cambiado por un cadaver
    bool EsCaballo() const { return esCaballo_; }
    bool guiado = false;  // es un caballo y lo lleva su jinete
    // ---- Lazo y ataduras ----
    // atado_ es lo ultimo en lo que estabamos de acuerdo con su dueno: si aqui es distinto, lo ha cambiado alguien de este
    // juego y se le avisa; si lo distinto es lo que el dice, se repite aqui.
    bool llevado = false;  // lo lleva alguien al hombro o en el caballo: no hay que moverlo
    bool PideAta(Ata& a) {
        if (!pideAta_) return false;
        pideAta_ = false;
        a = ata_;
        return true;
    }
    bool Ataduras(const Muestra& m, uint32_t ahora, juego::Actor yo) {  // true = no hay que moverlo
        if (esCaballo_ || sentado_ || !Nat(N::IS_ACTOR_ALIVE, actor_)) return false;
        bool aqui = Nat(N::IS_ACTOR_HOGTIED, actor_) != 0, alla = m.e.atado != 0;
        auto pide = [&](uint8_t estado) {
            pideAta_ = true;
            ata_ = {npc_ ? DEL_MUNDO : (uint8_t)id_, estado, (uint16_t)(npc_ ? id : 0), juego::Pos(actor_)};
            esperaAta_ = ahora + 3000;
        };
        if (aqui != atado_) {
            atado_ = aqui;
            if (!npc_ && aqui && !fuego) {  // sin fuego amigo no se ata a los companeros
                Nat(N::FREE_FROM_HOGTIE, actor_);
                atado_ = false;
                orden_ = 0;
                return false;
            }
            Log("%s %d: %s aqui", npc_ ? "copia" : "companero", id_, aqui ? "atado" : "desatado");
            pide(aqui);
        } else if (alla != atado_ && (int32_t)(ahora - esperaAta_) > 0) {
            Nat(alla ? N::HOGTIE_ACTOR : N::FREE_FROM_HOGTIE, actor_);
            atado_ = Nat(N::IS_ACTOR_HOGTIED, actor_) != 0;
            esperaAta_ = ahora + 500;
            orden_ = 0;
            quieto_ = false;
        }
        if (llevado) return true;
        if (atado_) {  // en el suelo: solo se corrige si no esta donde dice su dueno
            float d = Len(m.e.pos - juego::Pos(actor_));
            if (d < 3 || (int32_t)(ahora - esperaAta_) < 0) ataLejos_ = ahora;
            else if ((int32_t)(ahora - ataLejos_) > 1500) juego::Teleportar(actor_, m.e.pos, m.e.rumbo), ataLejos_ = ahora;
            return true;
        }
        if (Nat(N::GET_LASSO_TARGET, yo) == actor_ || Nat(N::IS_ACTOR_IN_HOGTIE, actor_)) {  // el lazo manda; a su dueno, que lo pare
            if ((int32_t)(ahora - lazo_) > 400) lazo_ = ahora, pide(2);
            orden_ = 0;
            quieto_ = false;
            return true;
        }
        return false;
    }
    // Con su jinete encima no se puede montar: el juego tiraba al jinete, este volvia a subirse y los dos se peleaban por el caballo
    void Reservar() {
        juego::Actor c = npc_ ? (esCaballo_ ? actor_ : 0) : caballo_;
        bool no = npc_ ? guiado : montura_ >= 0;
        if (c == reservado_ && no == noMontar_) return;
        reservado_ = c;
        noMontar_ = no;
        if (juego::Valido(c)) Nat(N::SET_ALLOW_RIDE_BY_PLAYER, c, (int)!no);
    }
    juego::Actor Caballo() const { return npc_ ? 0 : caballo_; }
    // Alguien de este juego se ha subido a el: deja de llevarlo este y pasa a ser suyo
    juego::Actor CederCaballo(uint32_t ahora) {
        juego::Actor a = caballo_;
        if (montura_ >= 0 && juego::Valido(actor_)) Nat(N::ACTOR_DISMOUNT_NOW, actor_);
        caballo_ = 0;
        caballoM_ = montura_ = -1;
        cedido_ = ahora | 1;
        Liberar(a);
        return a;
    }
    juego::Actor Ceder() {
        juego::Actor a = actor_;
        Nat(N::SET_ACTOR_MAX_HEALTH, a, vidaReal_);
        Nat(N::SET_ACTOR_HEALTH, a, vidaReal_);
        actor_ = 0;
        Liberar(a);
        return a;
    }
    static void Liberar(juego::Actor a) {
        Nat(N::SET_ALLOW_RIDE_BY_PLAYER, a, 1);
        Nat(N::SET_ACTOR_INVULNERABILITY, a, 0);
        Nat(N::AI_ENABLE_PERCEPTION, a);
        Nat(N::AI_SET_NAV_PATHFINDING_ENABLED, a, 1);
        Nat(N::TASK_CLEAR, a);
    }
    // Crear o quitar un personaje cuesta: hacerlo con todos en el mismo fotograma es un tiron. Como mucho uno creado y dos quitados.
    static inline int creadas = 0, quitadas = 0;
    static inline std::vector<juego::Actor> sobran;
    static void NuevoFotograma() {
        creadas = quitadas = 0;
        while (!sobran.empty() && quitadas < 2) {
            juego::Actor a = sobran.back();
            sobran.pop_back();
            if (juego::Valido(a)) Nat(N::DESTROY_ACTOR, a), ++quitadas;
        }
    }
    static void QuitarLuego(juego::Actor a) {
        if (a > 0 && std::find(sobran.begin(), sobran.end(), a) == sobran.end()) sobran.push_back(a);
    }
    void SoltarLuego() {  // como Soltar, pero su cuerpo espera turno
        if (npc_) {
            if (juego::Valido(actor_)) QuitarLuego(actor_), actor_ = 0;
            for (auto t : tiros_) QuitarLuego(t);
            tiros_.clear();
        }
        Soltar();
    }
    static inline bool fuego = false;  // fuego amigo en esta partida
    void Vulnerable(bool si) {
        if (si == vulnerable_) return;
        vulnerable_ = si;
        if (!actor_ || tumbado_ || !juego::Valido(actor_)) return;
        Nat(N::SET_ACTOR_INVULNERABILITY, actor_, (int)!si);
        caido_ = false;
        if (si) Resistir();
    }
    juego::Actor Cuerpo() const { return actor_; }
    void Unir(int suBando) { if (actor_ && juego::Valido(actor_)) Nat(N::SET_ACTOR_FACTION, actor_, suBando); }
    Vec3 Donde() const { return ult_.pos; }
    bool Caido() const { return ult_.flags & F_CAIDO; }
    const Estado* Ultimo(uint32_t ahora) const { return !buf_.Vacio() && (int32_t)(ahora - buf_.Ultimo()) < (npc_ ? 1500 : 3000) ? &ult_ : nullptr; }
    // Para el mapa vale una posicion algo mas vieja: quien esta cargando sigue estando donde estaba
    const Estado* Reciente(uint32_t ahora) const { return !buf_.Vacio() && (int32_t)(ahora - buf_.Ultimo()) < 30000 ? &ult_ : nullptr; }
    // Dano que ha recibido aqui el cuerpo de un companero desde la ultima vez, y de quien
    float Golpes(juego::Actor& autor) {
        autor = 0;
        if (!actor_ || !vulnerable_ || tumbado_ || !juego::Valido(actor_)) return 0;
        autor = Nat(N::GET_LAST_ATTACKER, actor_);
        if (!Nat(N::IS_ACTOR_ALIVE, actor_)) {  // el cuerpo se queda donde ha caido: si su jugador cae de verdad, ya esta; si no, se cambia
            tumbado_ = true;
            cayo_ = GetTickCount() | 1;
            era_ = actor_;
            return 1000;
        }
        float d = VIDA - Nat<float>(N::GET_ACTOR_HEALTH, actor_);
        float t = Nat<float>(N::GET_LAST_HIT_TIME, actor_);
        bool tocado = t != golpeT_;  // hay impactos a los que el juego les pone dano cero
        golpeT_ = t;
        if (d < 0.5f && !(tocado && autor > 0)) return 0;
        Nat(N::SET_ACTOR_HEALTH, actor_, VIDA);
        return Caido() ? 0 : (std::max)(d, 0.01f);
    }
    // Un tiro mio a otro jugador. El dano del juego va a la medida de la vida de un personaje corriente (unos 35): quitado tal
    // cual a los 100 de un jugador, que ademas se cura solo, no se notaba. Se pasa a tanto por ciento de la vida de ese personaje.
    float AJugador(float d) {
        if (d >= 1000) return d;
        uint32_t ahora = GetTickCount();
        bool nuevo = (int32_t)(ahora - golpeEn_) > 100;  // el fuego hiere en cada fotograma: el minimo por impacto no vale ahi
        if (nuevo) golpeEn_ = ahora;
        float q = std::clamp(d / vidaReal_ * 100.f, nuevo ? 15.f : 0.f, 100.f);
        if (++golpes_ <= 30) Log("fuego amigo: impacto al jugador %d, dano del juego %.2f de %.0f -> %.0f (arma %d)", id_, d, vidaReal_, q, (int)Nat(N::GET_LAST_HIT_WEAPON, actor_));
        return q;
    }
    // Invitado: he herido o matado a la copia de un personaje?
    bool MeGolpea(juego::Actor yo, uint32_t ahora, Golpe& g) {
        if (!actor_ || muerto_ || carro || !juego::Valido(actor_)) return false;
        bool vivo = Nat(N::IS_ACTOR_ALIVE, actor_) != 0;
        if (letal_) {  // el anfitrion no lo da por muerto: se vuelve a crear
            if ((int32_t)(ahora - letal_) > 2500) letal_ = 0, Borrar();
            return false;
        }
        float d = vivo ? VIDA - Nat<float>(N::GET_ACTOR_HEALTH, actor_) : VIDA;
        if (d < 0.5f) return false;
        int a = Nat(N::GET_LAST_ATTACKER, actor_);
        bool mio = a == yo || (a > 0 && a == juego::Montura(yo));
        if (vivo) Nat(N::SET_ACTOR_HEALTH, actor_, VIDA);
        else letal_ = ahora | 1;
        g.dano = d;
        g.letal = !vivo;
        return mio;
    }
    bool Es(juego::Actor a) const { return a && (a == actor_ || a == caballo_ || std::find(tiros_.begin(), tiros_.end(), a) != tiros_.end()); }
    bool Vivo() const { return actor_ != 0; }
    void Recibir(const Estado& e, uint32_t ahora) {
        if (npc_ && !buf_.Vacio()) {  // los de lejos llegan mas espaciados: el retraso va con ellos para que no anden a tirones
            uint32_t h = std::clamp<uint32_t>(e.ms - ult_.ms, 0, 400);
            hueco_ = h > hueco_ ? h : hueco_ - (hueco_ - h) / 8;
            uint32_t quiere = (std::max)(220u, hueco_ * 2 + 20);
            buf_.retraso += std::clamp((int)(quiere - buf_.retraso), -15, 15);
        }
        buf_.Push(e, ahora);
        ult_ = buf_.Final();
    }
    void Olvidar() {
        Borrar();
        buf_.Reset();
        ult_ = {};
        malo_ = -1;
        cargando_ = 0;
    }
    void Borrar(bool conCaballo = true) {
        if (juego::Valido(actor_)) Nat(N::DESTROY_ACTOR, actor_);
        else if (tumbado_) {
            BuscarCadaver(true);
            if (cadaver_ && Nat(N::IS_OBJECT_VALID, cadaver_)) Nat(N::DESTROY_ACTOR, cadaver_);
        }
        cadaver_ = era_ = 0;
        cayo_ = busca_ = zombiEn_ = esperaAta_ = 0;
        atado_ = pideAta_ = llevado = false;
        if (npc_) caballo_ = 0;  // no es suyo
        if (conCaballo) QuitarCaballo();
        for (auto t : tiros_) if (juego::Valido(t)) Nat(N::DESTROY_ACTOR, t);
        tiros_.clear();
        if (blip_ > 0 && Nat(N::IS_BLIP_VALID, blip_)) Nat(N::REMOVE_BLIP, blip_);
        blip_ = marca_ = sentado_ = 0;
        asiento_ = -1;
        actor_ = 0;
        arma_ = montura_ = -1;
        esCaballo_ = guiado = false;
        muerto_ = tumbado_ = false;
        letal_ = suelo_ = lejos_ = 0;
        variante_ = zombi_ = -1;
        agachado_ = recarga_ = guardada_ = gestoVale_ = false;
        gesto_ = 0;
        sinArma_ = saca_ = nodo_ = 0;
        ajuste_ = apunta_ = orden_ = 0;
    }

    // enCarro: el carro de este juego en el que debe ir sentado, o 0
    void Tick(uint32_t ahora, juego::Actor yo, Vec3 miPos, bool undead, bool puedeCrear, juego::Actor enCarro = 0) {
        Muestra m;
        if (!buf_.Leer(ahora, m)) return;
        if (npc_ && !Ultimo(ahora)) return;  // lo recoge quien lo lleva (y si esta muerto, deja el cuerpo)
        bool lejos = Len(m.e.pos - miPos) > (actor_ ? 170.f : 140.f);
        bool otroModo = !!(m.e.flags & F_UNDEAD) != undead;
        if (npc_ && (ult_.flags & F_MUERTO) && actor_ && juego::Valido(actor_)) return Morir(ahora);
        if (!npc_) {  // para saber por el registro por que no se le ve
            int r = !Ultimo(ahora) ? 1 : otroModo ? 2 : m.e.flags & F_MUERTO ? 3 : lejos ? 4 : 0;
            static const char* const POR[] = {"a la vista", "sin noticias suyas", "en otro modo de juego", "muerto", "lejos"};
            if (r != porque_) Log("companero %d: %s, a %.0f m", id_, POR[porque_ = r], Len(m.e.pos - miPos));
        }
        bool suelo = !npc_ && (m.e.flags & (F_MUERTO | F_CAIDO | F_TIRADO));
        if (!Ultimo(ahora) || lejos || otroModo || ((m.e.flags & F_MUERTO) && (npc_ || !Presente()))) {
            if (Presente() || caballo_) Borrar();
            return;
        }
        if (letal_) return;
        if (actor_ && !juego::Valido(actor_)) era_ = actor_, actor_ = 0;  // el juego lo quito (carga, limpieza) o ya es un cadaver
        if (!npc_ && m.e.modelo == malo_) m.e.modelo = MODELO_SEGURO;
        if (suelo && tumbado_) {
            cayo_ = 0;
            if (!actor_ && !cadaver_) BuscarCadaver(false);
            return Montura(m, ahora, 0);  // su caballo sigue a lo suyo
        }
        if (cayo_ && (int32_t)(ahora - cayo_) < 2500) return;  // lo han matado aqui: lo normal es que ahora avise de que ha caido
        if (tumbado_) Borrar(false);  // se ha levantado: el cuerpo tirado se cambia por uno de pie
        if (actor_ && m.e.modelo != modelo_) Borrar(false);
        if (!actor_ && (!puedeCrear || !CrearActor(m.e, ahora, yo))) return;
        juego::Usar(modelo_);
        if (montura_ >= 0) juego::Usar(montura_);
        if (carro) return Rodar(m, ahora);
        if (zombi >= 0 && zombi != zombi_) {  // si su recurso tarda se convierte igual: el juego no exige que este cargado
            bool listo = juego::Cargado(zombi);
            if (!zombiEn_) zombiEn_ = ahora | 1;
            if (listo || (int32_t)(ahora - zombiEn_) > 3000) {
                static int veces = 0;
                if (++veces <= 20) Log("copia %d: convertida en zombi con %d (recurso %s, %u ms)", id_, zombi, listo ? "listo" : "sin cargar", ahora - zombiEn_);
                Convertir();
            }
        }
        if (zombi_ >= 0) juego::Usar(zombi_);
        if (sentado_ && (enCarro != sentado_ || m.e.asiento != asiento_ || !juego::Valido(sentado_))) return Borrar(false);  // se baja: vuelve a crearse de pie
        if (suelo) return Tumbar();
        Vestir(m.e, ahora);
        Montura(m, ahora, enCarro);
        if ((int32_t)(ahora - vestido_) > 600) Arma(m.e, ahora);  // al vestirlo el juego le vacia los bolsillos
        Amistad(yo, ahora);
        if (npc_) Senyalar();
        if (enCarro && !sentado_ && m.e.asiento != A_CABALLO) {
            Nat(N::TASK_CLEAR, actor_);
            Nat(N::SET_ACTOR_IN_VEHICLE, actor_, enCarro, (int)m.e.asiento);
            sentado_ = enCarro;
            asiento_ = m.e.asiento;
        }
        if (sentado_) return;
        if (guiado) return void(orden_ = 0);
        if (Ataduras(m, ahora, yo)) return;
        Mover(m, ahora, miPos);
    }

private:
    void QuitarCaballo() {
        if (juego::Valido(caballo_)) Nat(N::DESTROY_ACTOR, caballo_);
        caballo_ = 0;
        caballoM_ = montura_ = -1;
        cabMuerto_ = cabQuieto_ = false;
        cabOrden_ = cabLejos_ = 0;
    }
    void BuscarCadaver(bool ultima) {
        if (npc_ || cadaver_ || !era_) return;
        uint32_t ahora = GetTickCount();
        if (!ultima && (int32_t)(ahora - busca_) < 500) return;
        busca_ = ahora | 1;
        bool exacto;
        cadaver_ = cadaver::Buscar(era_, modelo_, ult_.pos, exacto);
        if (cadaver_ || ultima) Log("companero %d: su cuerpo %d es ahora el cadaver %d (%s)", id_, era_, cadaver_, !cadaver_ ? "no se encuentra" : exacto ? "exacto" : "por cercania");
    }
    // Relacion entre personajes en RDR.exe: 1 amistosa, 2 neutral, 3 hostil, 4 enemiga.
    static constexpr int AMISTOSO = 1;
    void HacerAmigo(juego::Actor yo) {
        Nat(N::MEMORY_CLEAR_ALL, actor_);  // olvida amenazas y golpes
        Nat(N::MEMORY_ATTACK_ON_SIGHT, actor_, 0);
        Nat(N::MEMORY_CONSIDER_AS, actor_, yo, AMISTOSO);
    }
    void Morir(uint32_t ahora) {  // el cadaver se queda: se puede registrar
        if (muerto_) return;
        muerto_ = true;
        muertoEn_ = ahora;
        Senyalar();
        if (Nat(N::IS_ACTOR_ALIVE, actor_)) Nat(N::KILL_ACTOR, actor_);
    }
    // Su jugador esta por los suelos (golpe, caida del caballo, derribado o muerto): su cuerpo cae de verdad.
    void Tumbar() {
        if (tumbado_) return;
        tumbado_ = true;
        era_ = actor_;
        if (montura_ >= 0) Nat(N::ACTOR_DISMOUNT_NOW, actor_), montura_ = -1;
        Nat(N::SET_ACTOR_INVULNERABILITY, actor_, 0);  // si no, KILL_ACTOR no hace nada
        Nat(N::KILL_ACTOR, actor_);
        Log("companero %d: al suelo", id_);
    }
    // Su jugador se ha cambiado de atuendo
    void Vestir(const Estado& e, uint32_t ahora) {
        if (npc_ || variante_ == e.variante) return;
        int n = Nat(N::GET_ACTOR_ENUM_VARIATION_COUNT, modelo_);
        variante_ = e.variante;
        Log("companero %d: se cambia al atuendo %d de %d", id_, variante_, n);
        if (variante_ >= n) return;
        Nat(N::SWITCH_ACTOR_ENUM_VARIATION, actor_, variante_);
        vestido_ = ahora;
        arma_ = -1;
    }
    void PermitirTiro(bool si) {
        if (si != tira_) Nat(N::MEMORY_ALLOW_SHOOTING, actor_, (int)(tira_ = si));
    }
    void Amistad(juego::Actor yo, uint32_t ahora) {
        if ((int32_t)(ahora - disparo_) > 450) PermitirTiro(false);  // solo dispara cuando dispara su jugador
        if (npc_) return;
        if (vulnerable_ && Caido() != caido_) Nat(N::SET_ACTOR_INVULNERABILITY, actor_, (int)(caido_ = Caido()));
        if ((int32_t)(ahora - amigo_) < 250) return;
        amigo_ = ahora;
        if (!Nat(N::AI_IS_HOSTILE_OR_ENEMY, actor_, yo)) return;
        if (++hostil_ <= 5 || hostil_ % 100 == 0) Log("companero %d: te veia como enemigo; corregido (%d veces)", id_, hostil_);
        HacerAmigo(yo);
        Nat(N::TASK_CLEAR, actor_);
        orden_ = 0;
        quieto_ = false;
    }
    bool CrearActor(const Estado& e, uint32_t ahora, juego::Actor yo) {
        if ((int32_t)(ahora - espera_) < 0) return false;
        if (!juego::Cargado(e.modelo)) {
            if (!cargando_) cargando_ = ahora | 1;
            if (!npc_ && (int32_t)(ahora - cargando_) > 6000 && e.modelo != MODELO_SEGURO) {
                Log("companero %d: el modelo %d no carga; se usa el %d", id_, e.modelo, MODELO_SEGURO);
                malo_ = e.modelo;
                cargando_ = 0;
            }
            return false;
        }
        cargando_ = 0;
        if (npc_ && creadas) return false;  // en el siguiente
        if (npc_) ++creadas;
        snprintf(nombre_, sizeof nombre_, npc_ ? "coop_g%d" : "coop_j%d", id_);
        if (!npc_) Log("companero %d: creando modelo %d en (%.1f, %.1f, %.1f)", id_, e.modelo, e.pos.x, e.pos.y, e.pos.z);
        actor_ = juego::Crear(e.modelo, nombre_, e.pos, e.rumbo, e.variante);
        if (!actor_) {
            espera_ = ahora + 5000;
            Log("companero %d: el juego no creo el modelo %d", id_, e.modelo);
            return false;
        }
        modelo_ = e.modelo;
        variante_ = e.variante;
        if (!npc_) Log("companero %d: atuendo %d de %d (tiene el %d, accesorios %d)", id_, variante_, (int)Nat(N::GET_ACTOR_ENUM_VARIATION_COUNT, modelo_), juego::Variante(actor_), (int)Nat(N::GET_NUM_ACCESSORIES_IN_INVENTORY, actor_));
        quieto_ = caido_ = false;
        if (!carro) Nat(N::AI_SET_NAV_PATHFINDING_ENABLED, actor_, 0);  // la ruta ya la ha elegido su jugador: siempre en linea recta
        esCaballo_ = npc_ && !carro && Nat(N::IS_ACTOR_HORSE, actor_);
        if (npc_) return CrearPersonaje();
        int mio = Nat(N::GET_ACTOR_FACTION, yo);
        Nat(N::SET_ACTOR_FACTION, actor_, mio);
        Nat(N::SET_FACTION_TO_FACTION_DAMAGE_SCALE_FACTOR, mio, mio, fuego ? 1.f : 0.f);
        int antes = Nat(N::GET_FACTIONS_STATUS, mio, mio);
        Nat(N::SET_FACTIONS_STATUS_TWO_WAY, mio, mio, AMISTOSO);
        HacerAmigo(yo);
        Nat(N::AI_DISABLE_PERCEPTION, actor_);  // no decide nada solo: lo mueve su jugador
        tira_ = true;
        PermitirTiro(false);
        hostil_ = 0;
        amigo_ = 0;
        if (vulnerable_) Resistir();
        else Nat(N::SET_ACTOR_INVULNERABILITY, actor_, 1);  // el dano lo decide el anfitrion
        Nat(N::TASK_CLEAR, actor_);
        Log("companero %d: creado, actor=%d modelo=%d bando=%d relacion=%d", id_, actor_, modelo_, mio, antes);
        return true;
    }

    void Resistir() {
        float max = Nat<float>(N::GET_ACTOR_MAX_HEALTH, actor_);
        if (max > 1 && max < VIDA - 1) vidaReal_ = max;
        golpeT_ = Nat<float>(N::GET_LAST_HIT_TIME, actor_);
        Nat(N::SET_ACTOR_MAX_HEALTH, actor_, VIDA);
        Nat(N::SET_ACTOR_HEALTH, actor_, VIDA);
    }
    void Senyalar() {  // punto en el mapa: rojo enemigo, dorado si lo marca la mision
        int q = muerto_ ? 0 : combate ? 1 : marcado ? 2 : 0;
        if (q == marca_) return;
        if (blip_ > 0 && Nat(N::IS_BLIP_VALID, blip_)) Nat(N::REMOVE_BLIP, blip_);
        marca_ = q;
        blip_ = q ? Nat(N::ADD_BLIP_FOR_ACTOR, actor_, q == 1 ? mapa::ENEMIGO : mapa::OBJETIVO, 0.f, 1, 0) : 0;
        if (blip_ > 0) Nat(N::SET_BLIP_COLOR, blip_, q == 1 ? 0.85f : 0.95f, q == 1 ? 0.1f : 0.75f, q == 1 ? 0.08f : 0.2f, 1.f);
    }
    // Un carro no tiene quien lo conduzca aqui: se lleva a su sitio en cada fotograma
    void Rodar(const Muestra& m, uint32_t ahora) {
        if (tiro > 0 && tiros_.empty() && m.e.montura >= 0 && juego::Cargado(m.e.montura) && Nat(N::GET_NUM_DRAFTED_ACTORS, actor_) == 0) {
            int n = (std::min)({tiro, Nat(N::GET_NUM_DRAFT_POSITIONS, actor_), 6});
            for (int i = 0; i < n; ++i) {
                static char nombres[128][16];
                static int k = 0;
                char* t = nombres[k++ % 128];
                snprintf(t, 16, "coop_t%d", k);
                juego::Actor c = juego::Crear(m.e.montura, t, m.e.pos, m.e.rumbo);
                if (!c) break;
                Nat(N::SET_ACTOR_INVULNERABILITY, c, 1);
                Nat(N::ATTACH_DRAFT_TO_VEHICLE, c, actor_, i, 1);
                tiros_.push_back(c);
            }
            if (tiros_.empty()) tiro = 0;
        }
        error = Len(m.e.pos - juego::Pos(actor_));
        if (error > 0.05f || fabsf(DifAngulo(m.e.rumbo, Nat<float>(N::GET_HEADING, actor_))) > 0.5f) error > 8 ? juego::Teleportar(actor_, m.e.pos, m.e.rumbo) : juego::Recolocar(actor_, m.e.pos, m.e.rumbo);
        orden_ = ahora;
    }
    void Convertir() {  // el juego hace los zombis asi: un vecino normal y encima, esto
        zombi_ = zombi;
        Nat(N::TURN_ACTOR_INTO_ZOMBIE, actor_, zombi_);
        arma_ = -1;
        CrearPersonaje();  // convertirlo le cambia el bando, la vida y la conducta
    }
    bool CrearPersonaje() {
        if (carro) {
            Nat(N::SET_ACTOR_INVULNERABILITY, actor_, 1);
            return true;
        }
        Nat(N::SET_ACTOR_FACTION, actor_, bando);
        Nat(N::MEMORY_CLEAR_ALL, actor_);
        Nat(N::AI_DISABLE_PERCEPTION, actor_);
        tira_ = true;
        PermitirTiro(false);
        Resistir();
        Nat(N::TASK_CLEAR, actor_);
        return true;
    }

    void Subir(uint32_t ahora) {
        Nat(N::ACTOR_MOUNT_ACTOR, actor_, caballo_);
        sube_ = ahora;
        orden_ = 0;
        quieto_ = false;
    }
    void Bajar() {
        if (montura_ >= 0 && juego::Valido(actor_)) Nat(N::ACTOR_DISMOUNT_NOW, actor_);
        montura_ = -1;
        orden_ = cabOrden_ = 0;
        quieto_ = cabQuieto_ = false;
    }
    // El caballo de un jugador existe siempre, vaya montado o suelto. El de un personaje viaja como un personaje mas (prestado).
    void Montura(const Muestra& m, uint32_t ahora, juego::Actor prestado) {
        const Estado& e = m.e;
        bool arriba = (e.flags & F_MONTADO) && actor_ && !tumbado_;
        if (caballo_ && !juego::Valido(caballo_)) caballo_ = 0, montura_ = -1, caballoM_ = -1;
        if (npc_) {
            juego::Actor c = arriba && e.asiento == A_CABALLO ? prestado : 0;
            if (caballo_ && c != caballo_) Bajar(), caballo_ = 0;
            if (c && !caballo_) {
                caballo_ = c;
                montura_ = Nat(N::GET_ACTOR_ENUM, c);
                Subir(ahora);
            }
        } else {
            if (caballo_ && e.montura != caballoM_) Bajar(), QuitarCaballo();
            if (e.cabMuerto || cabMuerto_) {
                if (caballo_ && e.cabMuerto && !cabMuerto_) {
                    Bajar();
                    Nat(N::SET_ACTOR_INVULNERABILITY, caballo_, 0);
                    Nat(N::KILL_ACTOR, caballo_);
                    cabMuerto_ = true;
                }
                if (e.cabMuerto) return;
                cabMuerto_ = false;  // ya tiene otro: el muerto se queda donde esta
                caballo_ = 0;
                caballoM_ = -1;
            }
            if (e.montura < 0) return;
            juego::Usar(e.montura);
            if (!caballo_) {
                if ((cedido_ && (int32_t)(ahora - cedido_) < 3000) || !juego::Cargado(e.montura)) return;
                snprintf(nombreC_, sizeof nombreC_, "coop_c%d", id_);
                caballo_ = juego::Crear(e.montura, nombreC_, e.cab, e.cabRumbo);
                if (!caballo_) return;
                caballoM_ = e.montura;
                cabQuieto_ = false;
                cabOrden_ = cabLejos_ = 0;
                Nat(N::SET_ACTOR_INVULNERABILITY, caballo_, 1);
                Nat(N::AI_DISABLE_PERCEPTION, caballo_);  // que no huya de los tiros: lo lleva el juego de su dueno
                Nat(N::AI_SET_NAV_PATHFINDING_ENABLED, caballo_, 0);
                Log("companero %d: su caballo es un %d (%s)", id_, caballoM_, arriba ? "montado" : "suelto");
            }
            if (arriba && montura_ < 0) montura_ = caballoM_, Subir(ahora);
            else if (!arriba && montura_ >= 0) Bajar(), Log("companero %d: se baja del caballo", id_);
            if (!arriba) return Suelto(m, ahora);
        }
        if (montura_ >= 0 && (int32_t)(ahora - sube_) > 1500 && juego::Montura(actor_) != caballo_) {  // se ha caido o no llego a subir
            Log("companero %d: no va en su caballo; otra vez arriba", id_);
            Subir(ahora);
        }
    }
    // El caballo sin jinete va a donde esta el de verdad
    void Suelto(const Muestra& m, uint32_t ahora) {
        Vec3 p = juego::Pos(caballo_), d = m.e.cab - p;
        float plano = sqrtf(d.x * d.x + d.z * d.z), v = Len(m.cabVel);
        bool lejos = plano > 5 + v || fabsf(d.y) > 3;
        if (!lejos) cabLejos_ = 0;
        else if (!cabLejos_) cabLejos_ = ahora | 1;
        if (lejos && (plano > 25 || (int32_t)(ahora - cabLejos_) > 2000)) {
            juego::Teleportar(caballo_, m.e.cab, m.e.cabRumbo);
            cabLejos_ = cabOrden_ = 0;
            cabQuieto_ = false;
            return;
        }
        if (v < 0.4f && plano < (cabQuieto_ ? 2.f : 1.f)) {
            if (!cabQuieto_) Nat(N::TASK_STAND_STILL, caballo_, -1.f, 0, 0), cabQuieto_ = true, cabOrden_ = 0, cabGira_ = ahora;
            if ((int32_t)(ahora - cabGira_) > 700 && fabsf(DifAngulo(m.e.cabRumbo, Nat<float>(N::GET_HEADING, caballo_))) > 25) {
                cabGira_ = ahora;
                Nat(N::SET_ACTOR_HEADING, caballo_, m.e.cabRumbo, 0);
            }
            return;
        }
        if (cabOrden_ && (int32_t)(ahora - cabOrden_) < 500) return;
        cabOrden_ = ahora;
        cabQuieto_ = false;
        juego::IrA(caballo_, m.e.cab + m.cabVel * 1.2f, Marcha(v < 0.4f ? (std::min)(plano, 5.f) : v + (std::min)(plano, 4.f) * 0.5f, true));
    }

    void Arma(const Estado& e, uint32_t ahora) {
        if (e.arma >= 0) sinArma_ = 0;
        else if (!sinArma_) sinArma_ = ahora | 1;
        if (npc_ || guardada_ == false) {
            // al cambiar de arma se queda un momento sin ninguna: solo cuenta como guardada si dura
            if (!npc_ && arma_ >= 0 && sinArma_ && (int32_t)(ahora - sinArma_) > 350) Nat(N::ACTOR_HOLSTER_WEAPON, actor_, 0), guardada_ = true;
        } else if (e.arma >= 0) {
            guardada_ = false;
            if (e.arma == arma_) Nat(N::ACTOR_DRAW_WEAPON, actor_, arma_, 0), saca_ = ahora | 1;
        }
        if (saca_ && (int32_t)(ahora - saca_) > 1500) {  // si no llego a sacarla, se le pone en la mano
            saca_ = 0;
            if (!guardada_ && (int)Nat(N::GET_WEAPON_IN_HAND, actor_) != arma_) arma_ = -1;
        }
        if (e.arma == arma_ || e.arma < 0) return;
        arma_ = e.arma;
        Nat(N::GIVE_WEAPON_TO_ACTOR, actor_, arma_, 999.f, 1, 1);
    }

    // Repite el gesto de su jugador. Devuelve true si el cuerpo esta ocupado con el y no hay que mandarle nada mas.
    // El lazo cuenta como lanzar todo el rato que se le da vueltas: si va andando, que ande.
    bool Gesto(const Estado& e, float giro, float plano, bool andando) {
        bool recarga = e.gesto == GE_RECARGA;
        if (recarga && !recarga_) gestos::Recargar(actor_);
        recarga_ = recarga;
        // desde la cobertura se apunta y se dispara: eso ya lo hacen las ordenes de siempre
        bool toca = e.gesto >= GE_SALTO && e.nodos && !(e.gesto == GE_LANZA && andando) && !(e.gesto == GE_COBERTURA && (e.flags & (F_DISPARA | F_APUNTA)));
        if (!toca) {
            if (gesto_) gesto_ = 0, nodo_ = orden_ = 0, quieto_ = false;
            return false;
        }
        uint32_t h = gestos::Huella(e.nodo, e.nodos);
        if (e.gesto != gesto_ || h != nodo_) {
            if (!gesto_ && e.gesto != GE_SALTO) {  // un salto se hace en marcha; lo demas, plantado y mirando a donde toca
                Nat(N::TASK_STAND_STILL, actor_, -1.f, 0, 0);
                if (fabsf(giro) > 15) Nat(N::SET_ACTOR_HEADING, actor_, e.rumbo, 0);
            }
            gesto_ = e.gesto;
            nodo_ = h;
            gestoVale_ = gestos::Poner(actor_, e);
        }
        return gestoVale_ && e.gesto != GE_SALTO && plano < 1.2f;
    }

    // Lleva el cuerpo a donde esta su jugador andando de verdad: la velocidad y el rumbo se ajustan para alcanzarlo.
    // Moverlo a mano en cada fotograma le quita la animacion (ver Recolocar): solo se salta si se ha quedado muy lejos.
    void Mover(const Muestra& m, uint32_t ahora, Vec3 miPos) {
        bool montado = montura_ >= 0 && caballo_, grande = montado || esCaballo_;
        juego::Actor cuerpo = montado ? caballo_ : actor_;
        Vec3 p = juego::Pos(actor_);
        Vec3 d = m.e.pos - p;
        float plano = sqrtf(d.x * d.x + d.z * d.z), v = Len(m.vel);
        float giro = DifAngulo(m.e.rumbo, Nat<float>(N::GET_HEADING, cuerpo));
        error = Len(d);
        if (error > errorMax) errorMax = error;
        if (Nat(N::IS_ACTOR_RAGDOLL, actor_)) {  // un golpe lo ha tirado solo aqui: que caiga y se levante sin tironearlo
            if (!suelo_) suelo_ = ahora | 1;
            if ((int32_t)(ahora - suelo_) < 1500) return void(orden_ = 0);
        } else suelo_ = 0;
        bool lejos = plano > (grande ? 6.f : 2.5f) + v * 0.6f || fabsf(d.y) > (grande ? 3.f : 1.6f);
        if (!lejos) lejos_ = 0;
        else if (!lejos_) lejos_ = ahora | 1;
        bool mucho = error > (grande ? 15.f : 10.f) + v * 0.5f;  // aparicion, carga o viaje
        if (lejos && (mucho || (int32_t)(ahora - lejos_) > 1200) && (int32_t)(ahora - tp_) > 1000) {
            juego::Teleportar(cuerpo, montado ? juego::Pos(caballo_) + d : m.e.pos, m.e.rumbo);
            tp_ = ahora;
            ++saltos;
            orden_ = lejos_ = 0;
            quieto_ = false;
            return;
        }
        if (!grande && !!(m.e.flags & F_AGACHADO) != agachado_) {
            agachado_ = !agachado_;
            if (agachado_) Nat(N::TASK_OVERRIDE_SET_POSTURE, actor_, 1);
            else Nat(N::TASK_OVERRIDE_CLEAR_POSTURE, actor_);
        }
        if (!npc_ && !montado && Gesto(m.e, giro, plano, v > 0.4f || plano > 0.8f)) return;
        float l = Len(m.e.mira);
        Vec3 mira = l < 0.5f ? Vec3{} : m.e.mira * (1 / l), blanco = m.e.pos + mira * 40.f;
        Vec3 dir = blanco - p;  // la bala sale de donde esta el actor, no de donde deberia estar
        if ((m.e.flags & F_DISPARA) && !juego::EsLazo(m.e.arma) && l >= 0.5f && (npc_ || !EnLineaDeTiro(p, dir * (1 / (Len(dir) + 0.001f)), miPos))) {
            if ((int32_t)(ahora - disparo_) < 300) return;
            disparo_ = ahora;
            PermitirTiro(true);
            juego::DispararA(actor_, blanco + Vec3{0, 1.5f, 0}, 0.4f);
            quieto_ = false;
            return;
        }
        if ((int32_t)(ahora - disparo_) < 450) return;  // que termine el gesto
        if (npc_ && combate && m.e.arma < 0 && v < 1.5f && victima > 0 && juego::Valido(victima) && Len(juego::Pos(victima) - p) < 2.5f) {
            if ((int32_t)(ahora - ataque_) < 2500) return;  // zombi (o quien pelee sin arma) junto a su victima: que se le vea atacar
            ataque_ = ahora;
            Nat(N::TASK_MELEE_ATTACK, actor_, victima, 2.f);
            quieto_ = false;
            orden_ = 0;
            return;
        }
        if ((m.e.flags & F_APUNTA) && m.e.gesto != GE_RECARGA && l >= 0.5f && v < (juego::EsLazo(m.e.arma) ? 0.4f : 1.2f) && plano < 0.8f) {
            if ((int32_t)(ahora - apunta_) < 400) return;
            apunta_ = ahora;
            juego::ApuntarA(actor_, blanco + Vec3{0, 1.5f, 0}, 0.8f);
            quieto_ = false;
            orden_ = 0;
            return;
        }
        if (v < 0.3f && plano < (quieto_ ? 0.9f : 0.45f)) {
            if (!quieto_) {
                Nat(N::TASK_OVERRIDE_CLEAR_MOVETYPE, actor_);
                Nat(N::TASK_STAND_STILL, actor_, -1.f, 0, 0);
                quieto_ = true;
                orden_ = 0;
            }
            if (fabsf(giro) > 20 && (int32_t)(ahora - encara_) > 400) {
                encara_ = ahora;  // girarlo tambien reinicia la animacion: solo parado y si se nota
                Nat(N::SET_ACTOR_HEADING, cuerpo, m.e.rumbo, 0);
            }
            return;
        }
        // Lo que le falta por delante lo recupera corriendo mas, y si se ha pasado afloja
        float delante = v > 0.3f ? (d.x * m.vel.x + d.z * m.vel.z) / v : plano;
        float ritmo = v < 0.3f ? std::clamp(plano * 1.5f, 1.f, 5.f) : std::clamp(v + delante * 1.2f, v * 0.5f, v * 1.6f + 1.5f);
        if (!grande) Nat(N::TASK_OVERRIDE_SET_MOVESPEED_ABSOLUTE, actor_, ritmo);
        Vec3 meta = m.e.pos + m.vel * 1.2f, h = meta - p;
        float lh = sqrtf(h.x * h.x + h.z * h.z) + 0.001f;
        h = {h.x / lh, 0, h.z / lh};
        // repetir la orden cada poco reinicia el paso: solo si cambia de direccion o la meta queda cerca
        bool gira = h.x * rumboOrden_.x + h.z * rumboOrden_.z < 0.985f;
        if (orden_ && ahora - orden_ < (gira ? 150u : 600u)) return;
        orden_ = ahora;
        rumboOrden_ = h;
        quieto_ = false;
        int marcha = Marcha(ritmo, grande);
        // un caballo no obedece al ritmo: lleva el paso exacto del suyo mientras no se quede atras
        if (montado && !npc_ && fabsf(delante) < 4 && MarchaDePaso(m.e.paso)) marcha = MarchaDePaso(m.e.paso);
        juego::IrA(actor_, meta, marcha);
    }
};
