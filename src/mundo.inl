    // Parte de Coop: mundo compartido. El anfitrion manda personajes, dano y mision; el invitado los copia.
    // ---- Anfitrion ----
    struct Ser {
        juego::Actor a = 0;
        uint16_t id = 0;
        bool hostil = false, avisado = false, clon = false, muerto = false, visto = false, carro = false, animal = false, vuela = false;
        float vida = 0;
        int modelo = 0, copias = 0;
        uint32_t desde = 0, revisado = 0, tarea = 0, fin = 0, combate = 0;
    };
    std::vector<Ser> seres_;
    std::vector<juego::Actor> todos_;
    uint16_t idSer_ = 0;
    uint32_t gente_t_ = 0, mision_t_ = 0;
    Mision mision_{};
    int guionMision_ = 0;

    void Enumerar() {
        todos_.assign(512, 0);
        int n = pTodos ? pTodos(todos_.data(), 512) : 0;
        todos_.resize(std::clamp(n, 0, 512));
    }
    bool Nuestro(juego::Actor a) const {
        for (auto& c : comp_) if (c.Es(a)) return true;
        for (auto& c : gente_) if (c.Es(a)) return true;
        return false;
    }
    // Distancia al jugador mas cercano, y quien es (0 = anfitrion)
    float MasCerca(Vec3 p, Vec3 miPos, int& quien) const {
        float d = Len(p - miPos);
        quien = 0;
        for (int i = 1; i < MAX_JUGADORES; ++i)
            if (comp_[i].Vivo() && !comp_[i].Caido() && Len(p - comp_[i].Donde()) < d) d = Len(p - comp_[i].Donde()), quien = i;
        return d;
    }
    std::vector<std::pair<uint16_t, int>> fuera_;  // los que ya no estan, y cuantas veces queda por decirlo
    size_t turno_ = 0;
    int enviados_ = 0;
    std::vector<ObjetoItem> objetos_;
    uint32_t objetos_t_ = 0;
    size_t objetoTurno_ = 0;
    objetos::Copias copiasObj_;
    void ObjetosAnfitrion(uint32_t ahora, Vec3 miPos) {
        if ((int32_t)(ahora - objetos_t_) < 500) return;
        objetos_t_ = ahora;
        if (objetoTurno_ >= objetos_.size()) objetoTurno_ = 0, objetos::Repasar(miPos, objetos_);
        if (objetos_.empty()) return;
        Objetos l{};
        while (objetoTurno_ < objetos_.size() && l.n < OBJ_PAQUETE) l.o[l.n++] = objetos_[objetoTurno_++];
        red_.EnviarObjetos(l);
    }
    // ---- Lazo y ataduras ----
    uint32_t atadoEn_ = 0;
    void AlAta(int j, const Ata& t) override {
        uint32_t ahora = GetTickCount() | 1;
        if (t.de == red_.Yo()) {
            juego::Actor yo = Nat(N::GET_PLAYER_ACTOR, -1);
            if (!juego::Valido(yo) || t.estado == 2) return;
            if (!t.estado) return (void)(atadoEn_ ? Nat(N::FREE_FROM_HOGTIE, yo), atadoEn_ = 0 : 0);
            if (!Fuego() || caido_ || cine_ == 1 || control_ != 1 || juego::Montura(yo) || Nat(N::IS_ACTOR_INSIDE_VEHICLE, yo)) return;
            Log("el jugador %d me ha atado", j);
            Nat(N::HOGTIE_ACTOR, yo);
            atadoEn_ = ahora;
            return;
        }
        for (auto& s : seres_)
            if (s.id == t.id && !s.carro && !s.muerto && juego::Valido(s.a)) {
                if (t.estado == 2) return (void)Nat(N::TASK_STAND_STILL, s.a, 1.5f, 0, 0);
                if (!t.estado) return (void)Nat(N::FREE_FROM_HOGTIE, s.a);
                if (Len(juego::Pos(s.a) - t.pos) > 1.5f) juego::Teleportar(s.a, t.pos, Nat<float>(N::GET_HEADING, s.a));
                Nat(N::HOGTIE_ACTOR, s.a);
                return Log("el jugador %d ha atado al personaje %d", j, t.id);
            }
    }
    juego::Actor PorId(uint16_t id) const {
        if (!id) return 0;
        if (red_.Anfitrion()) {
            for (auto& s : seres_) if (s.id == id) return s.a;
        } else for (auto& c : gente_) if (c.id == id) return c.Cuerpo();
        return 0;
    }
    juego::Actor miCarga_ = 0;
    void MiCarga(juego::Actor yo, Estado& e) {  // a quien llevo atado, al hombro o en mi caballo
        miCarga_ = 0;
        int en = 1;
        juego::Actor v = Nat(N::GET_ATTACHED_HOGTIE_VICTIM, yo);
        if (v <= 0 && juego::Valido(juego::g_caballo)) v = Nat(N::GET_ATTACHED_HOGTIE_VICTIM, juego::g_caballo), en = 2;
        if (v <= 0) return;
        miCarga_ = v;
        if (red_.Anfitrion()) {
            for (auto& s : seres_) if (s.a == v) e.lleva = s.id;
        } else for (auto& c : gente_) if (c.id && c.Cuerpo() == v) e.lleva = (uint16_t)c.id;
        if (e.lleva) e.llevaEn = (uint8_t)en;
    }
    struct Carga { uint16_t id = 0; uint8_t en = 0; juego::Actor victima = 0; uint32_t cuando = 0; } cargas_[MAX_JUGADORES];
    void Cargas(uint32_t ahora) {  // lo que llevan los demas
        for (int j = 0; j < MAX_JUGADORES; ++j) {
            Carga& g = cargas_[j];
            const Estado* u = comp_[j].Presente() ? comp_[j].Ultimo(ahora) : nullptr;
            uint16_t id = u && u->llevaEn ? u->lleva : 0;
            uint8_t en = id ? u->llevaEn : 0;
            if (g.victima && (id != g.id || en != g.en || PorId(g.id) != g.victima)) {
                if (juego::Valido(g.victima) && Nat(N::IS_ACTOR_ALIVE, g.victima)) {  // no hay funcion para dejarlo en el suelo: se suelta y se ata otra vez
                    Nat(N::FREE_FROM_HOGTIE, g.victima);
                    Nat(N::HOGTIE_ACTOR, g.victima);
                }
                g = {};
            }
            if (id && !g.victima && (int32_t)(ahora - g.cuando) > 500) {
                g.cuando = ahora;
                juego::Actor v = PorId(id), quien = en == 2 ? comp_[j].Caballo() : comp_[j].Cuerpo();
                if (juego::Valido(v) && juego::Valido(quien) && Nat(N::IS_ACTOR_HOGTIED, v)) {
                    Nat(N::ATTACH_HOGTIE_ACTOR_TO_ACTOR, v, quien);
                    g.id = id, g.en = en, g.victima = v;
                    Log("el jugador %d lleva al personaje %d %s", j, id, en == 2 ? "en el caballo" : "al hombro");
                }
            }
        }
        for (auto& c : gente_) {
            c.llevado = c.id && c.Vivo() && c.Cuerpo() == miCarga_;
            for (auto& g : cargas_) c.llevado |= g.victima && g.id == c.id;
        }
        juego::Actor yo = Nat(N::GET_PLAYER_ACTOR, -1);
        if (atadoEn_ && (int32_t)(ahora - atadoEn_) > 20000) Nat(N::FREE_FROM_HOGTIE, yo), atadoEn_ = 0, Log("me suelto solo");
    }
    void AlObjetos(const Objetos& l) override { if (conMundo_ && g_cfg.carros) copiasObj_.Llegan(l, GetTickCount()); }
    // Alguien se ha subido a un caballo que llevo yo (o que es de mi mundo): deja de ser mio
    void AlToma(int j, const Toma& t) override {
        if (t.de == red_.Yo()) {
            juego::Actor yo = Nat(N::GET_PLAYER_ACTOR, -1), c = juego::g_caballo;
            if (!juego::Valido(yo) || !juego::Valido(c) || juego::Montura(yo) == c) return;
            Log("el jugador %d se lleva mi caballo", j);
            juego::g_caballo = juego::g_ultimo = 0;
            Nat(N::DESTROY_ACTOR, c);
            return;
        }
        for (auto& s : seres_)
            if (s.id == t.id && s.animal && Nat(N::IS_ACTOR_HORSE, s.a)) {
                for (auto& q : seres_) if (!q.animal && !q.carro && juego::Montura(q.a) == s.a) return;
                Log("el jugador %d se lleva el caballo %d", j, t.id);
                Nat(N::DESTROY_ACTOR, s.a);
                return;
            }
    }
    // Me he subido a un caballo que aqui lleva otro
    void TomarCaballo(uint32_t ahora, juego::Actor yo) {
        juego::Actor m = juego::Montura(yo);
        if (!m) return;
        for (int j = 0; j < MAX_JUGADORES; ++j)
            if (comp_[j].Caballo() == m) {
                comp_[j].CederCaballo(ahora);
                red_.EnviarToma({(uint8_t)j, 0});
                return Log("me quedo el caballo del jugador %d", j);
            }
        if (red_.Anfitrion()) return;
        for (auto& c : gente_)
            if (c.id && c.EsCaballo() && c.Cuerpo() == m) {
                red_.EnviarToma({DEL_MUNDO, (uint16_t)c.id});
                omitidos_[(uint16_t)c.id] = ahora;
                Log("me quedo el caballo %d", c.id);
                c.Ceder();
                return c.Soltar();
            }
    }
    void MundoAnfitrion(uint32_t ahora, juego::Actor yo, Vec3 miPos) {
        for (int j = 1; j < MAX_JUGADORES; ++j) {  // lo que le hacen aqui a un invitado, lo sufre alli
            juego::Actor q = 0;
            float d = red_.Activo(j) ? comp_[j].Golpes(q) : 0;
            // lo que dispara otro companero llega de su propio juego: aqui no cuenta
            // sin autor es una caida o un choque de la copia al recolocarla: el de verdad no se ha dado ese golpe
            if (d <= 0 || q <= 0 || q == comp_[j].Cuerpo() || EsCompanero(q)) continue;
            if (!Mio(q, yo)) red_.EnviarHerido(j, (std::min)(d * dano::Escala(yo), dano::GOLPE_MAX), false);
            else if (Fuego()) red_.EnviarHerido(j, comp_[j].AJugador(d), true);
        }
        if ((int32_t)(ahora - gente_t_) < 100) return;
        gente_t_ = ahora;
        Enumerar();
        for (auto& s : seres_) s.visto = false;
        for (juego::Actor a : todos_) {
            if (a == yo || a <= 0 || a == juego::g_caballo || Nuestro(a)) continue;
            auto it = std::find_if(seres_.begin(), seres_.end(), [a](const Ser& s) { return s.a == a; });
            if (it == seres_.end()) {
                if (!juego::Valido(a)) continue;
                bool tirado = Nat(N::IS_ACTOR_DRAFT_VEHICLE, a) != 0;
                if (!tirado && Nat(N::IS_ACTOR_VEHICLE, a)) continue;  // trenes y demas: cada juego lleva el suyo
                bool carro = tirado;
                if (carro && !g_cfg.carros) continue;
                bool animal = !carro && Nat(N::IS_ACTOR_ANIMAL, a) != 0;
                Ser s;
                s.a = a;
                s.id = ++idSer_ ? idSer_ : ++idSer_;
                s.modelo = Nat(N::GET_ACTOR_ENUM, a);
                if (s.modelo < 0 || s.modelo >= 2000) {
                    static int raros = 0;
                    if (++raros <= 10) Log("personaje %d sin modelo conocido (%d): no se envia", a, s.modelo);
                    continue;
                }
                s.carro = carro;
                s.animal = animal;
                s.vida = Nat<float>(N::GET_ACTOR_HEALTH, a);
                seres_.push_back(s);
                it = seres_.end() - 1;
            }
            it->visto = true;
        }
        for (auto& s : seres_) if (!s.visto && !s.muerto && (s.carro || s.vida > 0)) fuera_.push_back({s.id, 3});  // muerto no: su cuerpo se queda
        seres_.erase(std::remove_if(seres_.begin(), seres_.end(), [](const Ser& s) { return !s.visto; }), seres_.end());
        std::map<juego::Actor, uint16_t> monturas;
        for (auto& s : seres_) if (s.animal) monturas[s.a] = s.id;

        struct Cand { float d; size_t i; };
        std::vector<Cand> orden;
        int hostiles = 0, distintos = 0, clones = 0;
        std::vector<Vec3> pos(seres_.size());
        std::vector<int> cerca(seres_.size());
        for (size_t i = 0; i < seres_.size(); ++i) {
            Ser& s = seres_[i];
            pos[i] = juego::Pos(s.a);
            float d = MasCerca(pos[i], miPos, cerca[i]);
            if (!s.carro && !s.muerto && !Nat(N::IS_ACTOR_ALIVE, s.a)) s.muerto = true, s.fin = ahora;
            if (!s.carro && !s.muerto && (int32_t)(ahora - s.revisado) > 500) {
                s.revisado = ahora;
                bool h = Nat(N::AI_IS_HOSTILE_OR_ENEMY, s.a, yo) != 0;
                for (int j = 1; j < MAX_JUGADORES && !h; ++j) h = comp_[j].Vivo() && Nat(N::AI_IS_HOSTILE_OR_ENEMY, s.a, comp_[j].Cuerpo());
                if (s.animal && !s.vuela && Nat(N::IS_ACTOR_FLYING, s.a)) s.vuela = true;  // no hay forma de guiar un pajaro: cada juego tiene los suyos
                if (h && !s.hostil) s.desde = ahora;
                s.hostil = h;
                if (h && (Nat(N::IS_AI_ACTOR_IN_COMBAT, s.a) || (d < 3 && EsZombi(s)))) s.combate = ahora | 1;
                Azuzar(s, cerca[i], d, Len(pos[i] - miPos), ahora);
            }
            if (!s.muerto && !s.carro) {
                float v = Nat<float>(N::GET_ACTOR_HEALTH, s.a);
                // la bala del companero ya llega como aviso: que no cuente dos veces
                if (v < s.vida && v > 0 && EsCompanero(Nat(N::GET_LAST_ATTACKER, s.a))) Nat(N::SET_ACTOR_HEALTH, s.a, s.vida);
                else s.vida = v;
                hostiles += s.hostil;
                distintos += s.hostil && !s.clon;
                clones += s.clon;
            }
            if (s.muerto && (int32_t)(ahora - s.fin) > 3000) continue;  // cada uno se queda con su cadaver: que no ocupe sitio en el paquete
            if (s.vuela || (s.animal && Nat(N::IS_ACTOR_DRAFTED, s.a))) continue;  // los de tiro van con su carro
            if (d < 150) orden.push_back({d + (s.hostil ? 0.f : 60.f), i});
        }
        std::sort(orden.begin(), orden.end(), [](const Cand& a, const Cand& b) { return a.d < b.d; });
        if (orden.size() > MAX_SERES) orden.resize(MAX_SERES);
        // Los enemigos y lo que esta mas cerca, en todos los envios; el resto, por turnos
        size_t n1 = (std::min)(orden.size(), (size_t)MAX_GENTE), resto = orden.size() - n1;
        std::vector<Cand> tanda;
        for (size_t k = 0; k < (std::min)(resto, (size_t)MAX_GENTE); ++k) tanda.push_back(orden[n1 + (turno_ + k) % resto]);
        turno_ = resto ? (turno_ + tanda.size()) % resto : 0;
        orden.resize(n1);
        asientos_.clear();
        for (auto& s : seres_)
            if (s.carro)
                for (int k = 0; k < 6; ++k) {
                    juego::Actor q = Nat(N::GET_ACTOR_IN_VEHICLE_SEAT, s.a, k);
                    if (q > 0) asientos_[q] = {s.id, (uint8_t)k};
                }
        auto apuntar = [&](const Cand& c, Gente& g) {
            Ser& s = seres_[c.i];
            GenteItem& x = g.g[g.n++];
            x.id = s.id;
            x.modelo = (int16_t)s.modelo;
            x.montura = -1;
            x.bando = (uint8_t)Nat(N::GET_ACTOR_FACTION, s.a);
            x.blanco = (uint8_t)cerca[c.i];
            x.pos = pos[c.i];
            float rumbo = Nat<float>(N::GET_HEADING, s.a);
            x.rumbo = RumboA8(rumbo);
            if (s.carro) {
                x.flags = G_CARRO;
                float r = fmodf(fmodf(rumbo, 360.f) + 360.f, 360.f) / 360.f * 256.f;
                x.blanco = (uint8_t)((r - floorf(r)) * 255.f);
                x.arma = (int16_t)std::clamp(Nat(N::GET_NUM_DRAFTED_ACTORS, s.a), 0, 6);
                for (int k = 0; k < 6 && x.montura < 0; ++k) {
                    juego::Actor t = Nat(N::GET_DRAFT_ACTOR, k, s.a);
                    if (t > 0 && juego::Valido(t)) x.montura = (int16_t)Nat(N::GET_ACTOR_ENUM, t);
                }
                return;
            }
            auto as = asientos_.find(s.a);
            if (as != asientos_.end()) x.vehiculo = as->second.first, x.asiento = as->second.second;
            int b = Nat(N::GET_BLIP_ON_ACTOR, s.a);
            if (b > 0 && Nat(N::IS_BLIP_VALID, b)) x.flags |= G_MARCA;
            int arma = Nat(N::GET_WEAPON_IN_HAND, s.a);
            x.arma = (int16_t)(arma >= 0 && arma < 200 && !s.animal && !EsZombi(s) ? arma : -1);  // un zombi o un animal ataca con el cuerpo
            if (!s.muerto && !s.animal && Nat(N::IS_ACTOR_HOGTIED, s.a)) x.arma = ARMA_ATADO;
            if (s.muerto) x.flags |= G_MUERTO;
            if (s.hostil) x.flags |= G_HOSTIL;
            if (s.hostil && s.combate && (int32_t)(ahora - s.combate) < 4000) x.flags |= G_COMBATE;
            x.asiento |= (uint8_t)((std::min)(juego::Variante(s.a), 31) << 3);
            int z = sonda::TipoZombi(s.a);
            if (z >= 0 && z < 2000) x.flags |= G_ZOMBI, x.vehiculo = (uint16_t)z;
            if (Nat(N::IS_ACTOR_SHOOTING, s.a)) x.flags |= G_DISPARA;
            if (juego::Actor m = s.muerto || s.animal ? 0 : juego::Montura(s.a))
                if (auto it = monturas.find(m); it != monturas.end() && !(x.flags & G_ZOMBI)) x.vehiculo = it->second, x.asiento = (uint8_t)((x.asiento & ~7) | A_CABALLO);
        };
        Gente g{};
        g.ms = ahora;
        for (auto& c : orden) apuntar(c, g);
        red_.EnviarGente(g);
        enviados_ = (int)(n1 + resto);
        g = {};
        g.ms = ahora;
        for (auto& f : fuera_) if (g.n < MAX_GENTE) g.g[g.n].id = f.first, g.g[g.n].montura = g.g[g.n].arma = -1, g.g[g.n++].flags = G_FUERA, --f.second;
        fuera_.erase(std::remove_if(fuera_.begin(), fuera_.end(), [](auto& f) { return f.second <= 0; }), fuera_.end());
        for (auto& c : tanda) if (g.n < MAX_GENTE) apuntar(c, g);
        if (g.n) red_.EnviarGente(g);
        ObjetosAnfitrion(ahora, miPos);
        Multiplicar(ahora, yo, miPos, pos, distintos, hostiles, clones);
    }
    // En Undead Nightmare los zombis solo iban a por el anfitrion y dejaban en paz a los demas
    unsigned azuzados_ = 0;
    static bool EsZombi(const Ser& s) { return !s.animal && !s.carro && (sonda::TipoZombi(s.a) >= 0 || (s.hostil && SoloUndead(s.modelo))); }
    void Azuzar(Ser& s, int quien, float d, float alAnfitrion, uint32_t ahora) {
        if (!undead_ || !s.hostil || quien <= 0 || d > 40 || cine_ == 1 || (int32_t)(ahora - s.tarea) < 5000) return;
        if (!comp_[quien].Vivo() || !EsZombi(s)) return;
        if (s.combate && (int32_t)(ahora - s.combate) < 1000 && alAnfitrion < d + 6) return;  // ya pelea, y con el anfitrion casi igual de cerca
        s.tarea = ahora;
        ++azuzados_;
        Nat(N::MEMORY_CONSIDER_AS, s.a, comp_[quien].Cuerpo(), 4);
        Nat(N::TASK_KILL_CHAR, s.a, comp_[quien].Cuerpo());
    }
    bool EsCompanero(juego::Actor a) const {
        for (auto& c : comp_) if (c.Es(a)) return true;
        return false;
    }
    // ---- Fuego amigo ----
    bool fuego_ = g_cfg.fuego != 0;  // lo que quiere el anfitrion
    int escala_ = -1, miBando_ = -1;
    bool Fuego() const { return enRed_ && red_.Conectado() && (red_.Anfitrion() ? fuego_ : mundo_.fuego != 0); }
    static bool Mio(juego::Actor a, juego::Actor yo) { return a > 0 && (a == yo || a == juego::Montura(yo)); }
    void AplicarFuego(juego::Actor yo) {
        bool si = Fuego();
        Companero::fuego = si;
        int b = Nat(N::GET_ACTOR_FACTION, yo);
        if (escala_ == (int)si && b == miBando_) return;
        if (b != miBando_) {  // cambiar de personaje puede cambiar de bando: los companeros van con el nuevo
            if (miBando_ >= 0) for (auto& c : comp_) c.Unir(b);
            miBando_ = b;
        }
        if (escala_ == (int)si) ;
        else if (escala_ >= 0) menu_.Aviso(si ? T("Fuego amigo activado") : T("Fuego amigo desactivado"));
        else if (si) menu_.Aviso(T("En esta partida hay fuego amigo"));
        escala_ = si;
        Nat(N::SET_FACTION_TO_FACTION_DAMAGE_SCALE_FACTOR, b, b, si ? 1.f : 0.f);
        Log("fuego amigo: %d (bando %d)", si, b);
    }
    void AlBala(int de, int a, float d) override {
        if (!Fuego()) return;
        Log("fuego amigo: el jugador %d hiere al %d (%.0f)", de, a, d);
        if (a == 0) AlHerido(d, true);
        else red_.EnviarHerido(a, d, true);
    }
    // Mas enemigos segun jugadores. Un enemigo solo (duelo, jefe) no se multiplica.
    void Multiplicar(uint32_t ahora, juego::Actor yo, Vec3 miPos, const std::vector<Vec3>& pos, int distintos, int hostiles, int clones) {
        int juntos = 0;
        for (int i = 1; i < MAX_JUGADORES; ++i) juntos += comp_[i].Presente();
        int extra = masEnemigos_ ? (juntos * g_cfg.enemigos + 50) / 100 : 0;
        size_t n = pos.size();
        for (size_t i = 0; i < n; ++i) {
            Ser s = seres_[i];
            if (s.carro || (s.animal && !s.hostil)) continue;
            int q;
            float d = MasCerca(pos[i], miPos, q);
            if (s.clon) {
                if ((s.muerto && (int32_t)(ahora - s.fin) > 60000) || (!s.muerto && d > 180)) {
                    Nat(N::DESTROY_ACTOR, s.a);
                    continue;
                }
                if (!s.muerto && (int32_t)(ahora - s.tarea) > 5000) {
                    seres_[i].tarea = ahora;
                    juego::Actor b = q ? comp_[q].Cuerpo() : yo;
                    if (!Nat(N::IS_AI_ACTOR_IN_COMBAT, s.a)) Nat(N::TASK_KILL_CHAR, s.a, b);
                }
                continue;
            }
            if (s.muerto || !s.hostil) continue;
            if (!s.avisado) {  // los enemigos tambien van a por los companeros
                seres_[i].avisado = true;
                for (int j = 1; j < MAX_JUGADORES; ++j) if (comp_[j].Vivo()) Nat(N::MEMORY_CONSIDER_AS, s.a, comp_[j].Cuerpo(), 4);
            }
            if (s.copias >= extra || distintos < 2 || clones >= 24 || hostiles >= 40 || control_ != 1 || cine_ == 1) continue;
            if ((int32_t)(ahora - s.desde) < 1000 || (int32_t)(ahora - s.desde) > 30000 || d < 20 || d > 120 || Nat(N::IS_ACTOR_HOGTIED, s.a)) continue;
            static char nombres[64][16];
            static int k = 0;
            char* nombre = nombres[k++ % 64];
            snprintf(nombre, 16, "coop_x%d", k);
            float ang = (float)s.copias * 2.1f + (float)s.id;
            juego::Actor c = juego::Crear(s.modelo, nombre, pos[i] + Vec3{2.5f * cosf(ang), 0.2f, 2.5f * sinf(ang)}, Nat<float>(N::GET_HEADING, s.a), juego::Variante(s.a));
            ++seres_[i].copias;
            if (!c) continue;
            if (int z = sonda::TipoZombi(s.a); z >= 0) Nat(N::TURN_ACTOR_INTO_ZOMBIE, c, z);
            Nat(N::SET_ACTOR_FACTION, c, Nat(N::GET_ACTOR_FACTION, s.a));
            int arma = Nat(N::GET_WEAPON_IN_HAND, s.a);
            if (arma >= 0 && arma < 200) Nat(N::GIVE_WEAPON_TO_ACTOR, c, arma, 200.f, 1, 1);
            juego::Actor b = q ? comp_[q].Cuerpo() : yo;
            Nat(N::MEMORY_CONSIDER_AS, c, b, 4);
            Nat(N::TASK_KILL_CHAR, c, b);
            Ser x;
            x.a = c;
            x.id = ++idSer_ ? idSer_ : ++idSer_;
            x.modelo = s.modelo;
            x.vida = Nat<float>(N::GET_ACTOR_HEALTH, c);
            x.hostil = x.clon = x.visto = true;
            x.desde = x.tarea = ahora;
            seres_.push_back(x);
            ++clones, ++hostiles, ++refuerzos_;
        }
    }
    void AlGolpe(int j, const Golpe& g) override {
        for (auto& s : seres_) {
            if (s.id != g.id || s.muerto || s.carro || !juego::Valido(s.a)) continue;
            float v = Nat<float>(N::GET_ACTOR_HEALTH, s.a) - g.dano;
            if (g.letal || v <= 0) {
                if (comp_[j].Vivo()) Nat(N::KILL_ACTOR_WITH_KILLER, s.a, comp_[j].Cuerpo());
                else Nat(N::KILL_ACTOR, s.a);
                ++bajas_;
            } else {
                Nat(N::SET_ACTOR_HEALTH, s.a, v);
                s.vida = v;
                if (comp_[j].Vivo()) Nat(N::MEMORY_CONSIDER_AS, s.a, comp_[j].Cuerpo(), 4);
                if (comp_[j].Vivo() && !s.animal && !Nat(N::IS_AI_ACTOR_IN_COMBAT, s.a)) Nat(N::TASK_KILL_CHAR, s.a, comp_[j].Cuerpo());  // que se defienda de quien le ha dado
            }
            return;
        }
    }
    void MisionAnfitrion(uint32_t ahora) {
        auto& v = sonda::g_visto;
        Mision m = mision_;
        if (v.mision) guionMision_ = v.mision, v.mision = 0, strncpy_s(m.nombre, v.nombre, _TRUNCATE);
        if (guionMision_ && !Nat(N::IS_SCRIPT_VALID, guionMision_)) guionMision_ = 0, m.nombre[0] = m.clave[0] = 0, ++m.numero;
        if (v.objetivo) {
            v.objetivo = false;
            ++m.numero;
            memset(m.clave, 0, sizeof m.clave);
            strncpy_s(m.clave, v.clave, _TRUNCATE);
            m.literal = v.literal;
            m.tipo = v.tipo;
            m.extra = v.extra != 0;
            m.tiempo = v.tiempo;
        }
        m.activa = guionMision_ != 0;
        v.enMision = m.activa;
        EnviarMarcas(ahora);
        m.cine = cine_ == 1;
        m.muerto = !vivo_;
        bool igual = !memcmp(&m, &mision_, sizeof m);
        if (igual && (int32_t)(ahora - mision_t_) < 3000) return;
        if (m.activa != mision_.activa) Log("mision: %s", m.activa ? m.nombre : "fin");
        mision_ = m;
        mision_t_ = ahora;
        red_.EnviarMision(m);
    }

    std::map<juego::Actor, std::pair<uint16_t, uint8_t>> asientos_;  // quien va sentado en que carro
    Marcas marcas_{};
    uint32_t marcas_t_ = 0, marcasRev_ = 0;
    void EnviarMarcas(uint32_t ahora) {
        if ((int32_t)(ahora - marcasRev_) < 250) return;
        marcasRev_ = ahora;
        auto& v = sonda::g_visto;
        Marcas m{};
        int quedan = 0;
        for (int i = 0; i < v.nMarcas; ++i) {
            auto q = v.marcas[i];
            if (!v.enMision || !Nat(N::IS_BLIP_VALID, q.blip)) continue;
            v.marcas[quedan++] = q;
            if (m.n < MAX_MARCAS) m.m[m.n++] = {std::clamp(Nat(N::GET_BLIP_ICON, q.blip), 0, 1000), {q.x, q.y, q.z}};
        }
        // y lo que tenga puesto el juego: quien da misiones y objetivos sobre objetos
        mapa::Punto pts[mapa::MAX];
        int np = mapa::Leer(pts, mapa::MAX);
        for (int i = 0; i < np && m.n < MAX_MARCAS; ++i) {
            const auto& p = pts[i];
            bool historia = mapa::Historia(p.icono), objetivo = v.enMision && p.icono >= mapa::OBJETIVO && p.icono <= mapa::OBJETIVO_FIN;
            if (!historia && !objetivo) continue;
            if (std::any_of(v.marcas, v.marcas + quedan, [&](const auto& q) { return q.blip == p.blip; })) continue;
            // un objetivo que es una persona ya viaja con ella
            if (objetivo && std::any_of(seres_.begin(), seres_.end(), [&](const Ser& s) { return s.a == p.actor; })) continue;
            Vec3 donde = p.actor && juego::Valido(p.actor) ? juego::Pos(p.actor) : p.pos;
            if (!donde.x && !donde.z) continue;
            m.m[m.n++] = {p.icono, donde};
        }
        v.nMarcas = quedan;
        if (!memcmp(&m, &marcas_, sizeof m) && (int32_t)(ahora - marcas_t_) < 3000) return;
        marcas_ = m;
        marcas_t_ = ahora;
        red_.EnviarMarcas(m);
    }

    // ---- Invitado ----
    std::vector<int> blips_;
    Marcas puestas_{};
    void AlMarcas(const Marcas& m) override {
        if (!MismoModo()) return QuitarMarcas();
        if (!memcmp(&m, &puestas_, sizeof m)) return;
        sonda::Propio propio;
        bool iguales = m.n == puestas_.n && (int)blips_.size() == m.n;
        for (int i = 0; iguales && i < m.n; ++i) iguales = m.m[i].icono == puestas_.m[i].icono;
        if (iguales) {  // solo se han movido: sin quitarlos, para que no parpadeen
            for (int i = 0; i < m.n; ++i) {
                if (!memcmp(&m.m[i], &puestas_.m[i], sizeof m.m[i]) || !Nat(N::IS_BLIP_VALID, blips_[i])) continue;
                juego::Vector p(m.m[i].pos);
                Nat(N::SET_BLIP_POS, blips_[i], p.Ptr());
            }
            puestas_ = m;
            return;
        }
        QuitarMarcas();
        puestas_ = m;
        for (int i = 0; i < m.n; ++i) {
            juego::Vector p(m.m[i].pos);
            int b = Nat(N::ADD_BLIP_FOR_COORD, p.Ptr(), mapa::Vale(m.m[i].icono) ? m.m[i].icono : (int)mapa::OBJETIVO, 0.f, 1, 0);
            if (b > 0) blips_.push_back(b);
        }
        Log("marcadores de mision: %d", (int)blips_.size());
    }
    void QuitarMarcas() {
        for (int b : blips_) if (Nat(N::IS_BLIP_VALID, b)) Nat(N::REMOVE_BLIP, b);
        blips_.clear();
        puestas_ = {};
    }
    bool MismoModo() const { return !!mundo_.undead == undead_; }
    // Las misiones que valen son las del anfitrion: quien las da en esta partida no sale en el mapa mientras dure
    std::vector<int> ocultos_;
    uint32_t ocultar_t_ = 0;
    void OcultarHistoria(uint32_t ahora) {
        if (!MismoModo()) return MostrarHistoria();
        if ((int32_t)(ahora - ocultar_t_) < 500) return;
        ocultar_t_ = ahora;
        mapa::Punto pts[mapa::MAX];
        int np = mapa::Leer(pts, mapa::MAX);
        for (int i = 0; i < np; ++i) {
            int b = pts[i].blip;
            if (!mapa::Historia(pts[i].icono) || std::find(blips_.begin(), blips_.end(), b) != blips_.end()) continue;
            Nat(N::SET_BLIP_VISIBLE, b, 0);
            if (std::find(ocultos_.begin(), ocultos_.end(), b) == ocultos_.end()) ocultos_.push_back(b);
        }
    }
    void MostrarHistoria() {
        for (int b : ocultos_) if (Nat(N::IS_BLIP_VALID, b)) Nat(N::SET_BLIP_VISIBLE, b, 1);
        ocultos_.clear();
    }
    // ---- Companeros en el mapa: a cualquier distancia, aunque aqui no tengan cuerpo ----
    int punto_[MAX_JUGADORES]{}, puntoColor_[MAX_JUGADORES]{};
    uint32_t punto_t_[MAX_JUGADORES]{};
    char puntoNombre_[MAX_JUGADORES][48]{};
    void Puntos(uint32_t ahora) {
        sonda::Propio propio;
        static const float COLOR[][3] = {{0.95f, 0.8f, 0.25f}, {0.35f, 0.7f, 1.f}, {0.4f, 0.9f, 0.4f}, {1.f, 0.55f, 0.95f}, {1.f, 0.15f, 0.1f}};
        bool con = enRed_ && red_.Conectado();
        for (int i = 0; i < MAX_JUGADORES; ++i) {
            const Estado* e = fantasma_ || (con && i != red_.Yo() && red_.Activo(i)) ? comp_[i].Reciente(ahora) : nullptr;
            int& b = punto_[i];
            if (!e || !!(e->flags & F_UNDEAD) != undead_) {
                if (b > 0 && Nat(N::IS_BLIP_VALID, b)) Nat(N::REMOVE_BLIP, b);
                b = 0;
                continue;
            }
            juego::Vector p(comp_[i].Vivo() && juego::Valido(comp_[i].Cuerpo()) ? juego::Pos(comp_[i].Cuerpo()) : e->pos);
            if (b > 0 && Nat(N::IS_BLIP_VALID, b)) Nat(N::SET_BLIP_POS, b, p.Ptr());
            else {
                if (b < 0 && ahora - punto_t_[i] < 1000) continue;
                punto_t_[i] = ahora;
                b = Nat(N::ADD_BLIP_FOR_COORD, p.Ptr(), (int)mapa::AMIGO, 0.f, 1, 0);
                Log("mapa: punto del jugador %d -> %d", i, b);
                if (b <= 0) {
                    b = -1;
                    continue;
                }
                puntoColor_[i] = -1;
                strncpy_s(puntoNombre_[i], red_.nombres[i].c_str(), _TRUNCATE);
                if (puntoNombre_[i][0]) Nat(N::SET_BLIP_NAME, b, (const void*)puntoNombre_[i]);
            }
            int q = e->flags & F_CAIDO ? 4 : i;  // caido: en rojo, para ir a levantarlo
            if (q != puntoColor_[i]) puntoColor_[i] = q, Nat(N::SET_BLIP_COLOR, b, COLOR[q][0], COLOR[q][1], COLOR[q][2], 1.f);
        }
    }
    // En que carro compartido voy y en que asiento, para contarlo a los demas
    void MiCarro(juego::Actor yo, Estado& e) {
        if (!g_cfg.carros || !Nat(N::IS_ACTOR_INSIDE_VEHICLE, yo)) return;
        if (red_.Anfitrion()) {
            auto it = asientos_.find(yo);
            if (it != asientos_.end()) e.vehiculo = it->second.first, e.asiento = it->second.second;
            return;
        }
        for (auto& c : gente_)
            if (c.carro && c.Vivo())
                for (int k = 0; k < 6; ++k)
                    if (Nat(N::GET_ACTOR_IN_VEHICLE_SEAT, c.Cuerpo(), k) == yo) e.vehiculo = (uint16_t)c.id, e.asiento = (uint8_t)k;
    }
    juego::Actor Carro(int id) const {  // el carro con ese numero en este juego
        if (!id) return 0;
        if (red_.Anfitrion()) {
            for (auto& s : seres_) if (s.carro && s.id == id) return s.a;
        } else
            for (auto& c : gente_) if (c.id == id && (c.carro || c.EsCaballo())) return c.Cuerpo();
        return 0;
    }
    std::vector<Companero> gente_ = std::vector<Companero>(MAX_SERES + 14);
    std::map<uint16_t, uint32_t> omitidos_;
    std::vector<int> bandos_;
    bool conMundo_ = false, caido_ = false, llevar_ = false;
    uint32_t limpieza_ = 0, caidoDesde_ = 0, junto_ = 0, llevarEn_ = 0;
    int levantando_ = -1;
    unsigned bajas_ = 0, refuerzos_ = 0;
    bool masEnemigos_ = true;

    void AlGente(const Gente& g) override {
        if (!conMundo_) return;
        uint32_t ahora = GetTickCount();
        juego::Actor yo = Nat(N::GET_PLAYER_ACTOR, -1);
        if (!juego::Valido(yo)) return;
        for (int i = 0; i < g.n; ++i) {
            const GenteItem& x = g.g[i];
            Companero* c = nullptr;
            for (auto& y : gente_) if (y.id == x.id) c = &y;
            if (x.flags & G_FUERA) {
                if (c) c->Soltar();
                continue;
            }
            if (!c) {
                auto o = omitidos_.find(x.id);
                if (o != omitidos_.end() && (int32_t)(ahora - o->second) < 5000) continue;
                if (!(x.flags & (G_HOSTIL | G_CARRO | G_ZOMBI)) && HayLocal(x.modelo, x.pos, yo, ahora)) {  // este juego ya tiene a esa persona ahi
                    omitidos_[x.id] = ahora;
                    continue;
                }
                for (auto& y : gente_) if (!y.id) c = &y;
                if (!c) continue;
                c->Personaje(x.id);
            }
            Vec3 b = x.blanco > 3 ? Vec3{} : x.blanco == red_.Yo() ? juego::Pos(yo) : comp_[x.blanco].Donde();
            if ((x.flags & G_HOSTIL) && std::find(bandos_.begin(), bandos_.end(), x.bando) == bandos_.end()) {
                bandos_.push_back(x.bando);  // sus balas aqui son de adorno: el dano lo decide el anfitrion
                Nat(N::SET_FACTION_TO_FACTION_DAMAGE_SCALE_FACTOR, (int)x.bando, Nat(N::GET_ACTOR_FACTION, yo), 0.f);
            }
            c->bando = x.bando;
            c->hostil = x.flags & G_HOSTIL;
            c->marcado = x.flags & G_MARCA;
            c->carro = x.flags & G_CARRO;
            c->combate = x.flags & G_COMBATE;
            c->zombi = x.flags & G_ZOMBI ? x.vehiculo : -1;
            c->victima = x.blanco > 3 ? 0 : x.blanco == red_.Yo() ? yo : comp_[x.blanco].Cuerpo();
            if (c->carro && !c->Vivo()) c->tiro = x.arma > 0 ? x.arma : 0;
            c->Recibir(DeGente(x, g.ms, b, undead_), ahora);
        }
    }
    std::map<juego::Actor, uint32_t> iguales_, nuevos_;  // los de aqui que tambien estan en el del anfitrion, y cuando se vio a cada uno
    // Los que solo existen en este juego sobran: si no, uno ve vecinos donde el otro ve zombis. Se respeta al que esta en el mismo
    // sitio en los dos (un tendero sigue vendiendo), a mi caballo y a todos mientras haya una escena o una mision propia.
    bool Sobra(juego::Actor a, juego::Actor yo, Vec3 anf, uint32_t ahora) {
        if (a == juego::g_caballo || a == juego::g_ultimo || a == juego::Montura(yo) || a == Nat(N::GET_ACTORS_HORSE, yo)) return false;
        bool carro = Nat(N::IS_ACTOR_DRAFT_VEHICLE, a) != 0;
        if (!carro && Nat(N::IS_ACTOR_VEHICLE, a)) return false;  // trenes
        if (!Nat(N::IS_ACTOR_ALIVE, a) && !carro) return false;
        if (!carro && !Nat(N::IS_ACTOR_HORSE, a) && (Nat(N::AI_IS_HOSTILE_OR_ENEMY, a, yo) || sonda::TipoZombi(a) >= 0)) return true;
        if (cine_ == 1 || control_ != 1 || (guionMision_ && Nat(N::IS_SCRIPT_VALID, guionMision_))) return false;
        if (carro) for (int k = 0; k < 6; ++k) if (Nat(N::GET_ACTOR_IN_VEHICLE_SEAT, a, k) == yo) return false;
        if (Nat(N::IS_ACTOR_FLYING, a) || Len(juego::Pos(a) - anf) > 100) return false;  // mas alla el juego del anfitrion no tiene a nadie
        uint32_t& v = nuevos_[a];
        if (!v) v = ahora | 1;
        auto i = iguales_.find(a);
        return (int32_t)(ahora - v) > 6000 && (i == iguales_.end() || (int32_t)(ahora - i->second) > 12000);
    }
    bool HayLocal(int modelo, Vec3 p, juego::Actor yo, uint32_t ahora) {
        for (juego::Actor a : todos_)
            if (a != yo && juego::Valido(a) && !Nuestro(a) && Nat(N::GET_ACTOR_ENUM, a) == modelo && Len(juego::Pos(a) - p) < 4) return iguales_[a] = ahora, true;
        return false;
    }
    int ambiente_ = -1;
    uint32_t censo_t_ = 0;
    void Censo(uint32_t ahora) {  // en el registro: que modelos hay y si son de este juego o copias del anfitrion
        if ((int32_t)(ahora - censo_t_) < 30000) return;
        censo_t_ = ahora;
        Enumerar();
        std::map<int, int> mios, copias;
        for (juego::Actor a : todos_)
            if (a > 0 && juego::Valido(a) && !EsCompanero(a)) ++(Nuestro(a) ? copias : mios)[Nat(N::GET_ACTOR_ENUM, a)];
        auto lista = [](const std::map<int, int>& m) {
            std::string s;
            for (auto& [k, n] : m) if (s.size() < 300) s += std::to_string(k) + "x" + std::to_string(n) + " ";
            return s;
        };
        Log("censo (modelo x cuantos): gente del juego=%d | propios: %s| copias: %s", mapa::Ambiente(), lista(mios).c_str(), lista(copias).c_str());
    }
    std::vector<std::pair<juego::Actor, uint32_t>> cadaveres_;  // copias muertas: siguen en el suelo un rato
    Sonido sonido_;
    int bandoAdorno_ = -1;
    void CambiarMundo(bool si) {
        if (si == conMundo_) return;
        conMundo_ = si;
        if (!si) sonido_.Tick(false, 255);
        if (si) ambiente_ = mapa::Ambiente();
        Log("mundo compartido: %d (gente del juego: %d)", si, ambiente_);
        // al acabar se deja como lo tenia el juego: en Undead Nightmare encenderla sin mas llenaba de vecinos los pueblos
        Nat(N::ENABLE_AMBIENT_SPAWNING, si ? 0 : ambiente_ < 0 ? (int)!undead_ : ambiente_);
        if (si) return;  // los que sobran se quitan poco a poco (ver Sobra)
        for (auto& c : gente_) c.SoltarLuego();
        copiasObj_.Soltar();
        for (auto& c : cadaveres_) Companero::QuitarLuego(c.first);
        cadaveres_.clear();
        omitidos_.clear();
        iguales_.clear();
        nuevos_.clear();
        juego::Actor yo = Nat(N::GET_PLAYER_ACTOR, -1);
        if (juego::Valido(yo))
            for (int b : bandos_) Nat(N::SET_FACTION_TO_FACTION_DAMAGE_SCALE_FACTOR, b, Nat(N::GET_ACTOR_FACTION, yo), 1.f);
        bandos_.clear();
    }
    void MundoInvitado(uint32_t ahora, juego::Actor yo, Vec3 miPos) {
        OcultarHistoria(ahora);
        if (auto& v = sonda::g_visto; v.mision) {  // ha pisado el inicio de una mision de su propia partida
            guionMision_ = v.mision;
            v.mision = 0;
            Log("mision propia en casa ajena: %s", v.nombre);
            if (MismoModo()) menu_.Aviso(T("Has empezado una misión de tu partida, no la del anfitrión"));
        }
        const Estado* h = comp_[0].Ultimo(ahora);
        bool mismo = h && !!(h->flags & F_UNDEAD) == undead_;
        float d = h ? Len(h->pos - miPos) : 0;
        if (Fuego())
            for (int j = 0; j < MAX_JUGADORES; ++j) {
                juego::Actor q = 0;
                float g = j == red_.Yo() ? 0 : comp_[j].Golpes(q);
                if (g > 0 && Mio(q, yo)) red_.EnviarBala(j, comp_[j].AJugador(g));
            }
        CambiarMundo(mismo && d < (conMundo_ ? 200.f : 160.f));
        if (conMundo_ && (int32_t)(ahora - limpieza_) > 500) {
            limpieza_ = ahora;
            sonido_.Tick(true, mundo_.sonido);
            if (int b = Nat(N::GET_ACTOR_FACTION, yo); b != bandoAdorno_) {  // las balas de adorno tienen que serlo para el bando de ahora
                for (int x : bandos_) Nat(N::SET_FACTION_TO_FACTION_DAMAGE_SCALE_FACTOR, x, bandoAdorno_, 1.f), Nat(N::SET_FACTION_TO_FACTION_DAMAGE_SCALE_FACTOR, x, b, 0.f);
                bandoAdorno_ = b;
            }
            if (mapa::Ambiente() == 1) ambiente_ = 1;
            Nat(N::ENABLE_AMBIENT_SPAWNING, 0);  // algun script puede volver a encenderlo
            Enumerar();
            if (nuevos_.size() > 2000) nuevos_.clear();
            if (g_cfg.limpiar) for (juego::Actor a : todos_)
                if (a > 0 && a != yo && juego::Valido(a) && !Nuestro(a) && Sobra(a, yo, h->pos, ahora))
                    Companero::QuitarLuego(a), ++quitados_;
        }
        if (conMundo_) {
            copiasObj_.Tick(ahora);
            for (auto& c : gente_) c.guiado = false;
            for (auto& c : gente_)  // un caballo con jinete lo lleva el jinete
                if (c.id && c.Montado() && c.Asiento() == A_CABALLO)
                    for (auto& cab : gente_) if (cab.id == c.Vehiculo()) cab.guiado = true;
            for (auto& c : gente_) {
                if (!c.id) continue;
                Golpe g{(uint16_t)c.id, 0, 0};
                if (c.MeGolpea(yo, ahora, g)) red_.EnviarGolpe(g);
                c.Tick(ahora, yo, miPos, undead_, true, Carro(c.Vehiculo()));
                c.Reservar();
                if (Ata t; c.PideAta(t)) red_.EnviarAta(t);
                if (c.Ultimo(ahora)) continue;
                if (juego::Actor a = c.DejarCuerpo()) cadaveres_.push_back({a, ahora});
                c.Soltar();
            }
        }
        for (size_t i = 0; i < cadaveres_.size();) {
            auto [a, t] = cadaveres_[i];
            bool hay = juego::Valido(a);
            if (hay && cadaveres_.size() <= 25 && (int32_t)(ahora - t) < 180000 && Len(juego::Pos(a) - miPos) < 120) { ++i; continue; }
            if (hay) Nat(N::DESTROY_ACTOR, a);
            cadaveres_.erase(cadaveres_.begin() + i);
        }
        // Reunirse: en mision, o al acabar una escena, no te puedes quedar atras
        bool puede = mismo && !misionAnf_.cine && !misionAnf_.muerto && cine_ != 1 && control_ == 1 && !caido_;
        if (misionAnf_.activa && d > 120 && puede) {
            if (!llevarEn_) llevarEn_ = ahora | 1, menu_.Aviso(T("Te reúnes con el anfitrión..."));
        } else if (!llevar_) llevarEn_ = 0;
        if ((llevarEn_ && (int32_t)(ahora - llevarEn_) > 3000) || (llevar_ && puede)) {
            llevarEn_ = 0;
            llevar_ = false;
            IrConAnfitrion(yo, *h);
        }
        Caida(ahora, yo, h);
    }
    void IrConAnfitrion(juego::Actor yo, const Estado& h) {
        juego::Actor m = juego::Montura(yo);
        juego::Teleportar(m ? m : yo, h.pos + Vec3{2, 0.3f, 1}, h.rumbo);
        Log("reunido con el anfitrion en (%.1f, %.1f, %.1f)", h.pos.x, h.pos.y, h.pos.z);
    }
    uint32_t levantadoEn_ = 0;
    unsigned heridas_ = 0;
    void AlHerido(float d, bool deJugador) override {
        juego::Actor yo = Nat(N::GET_PLAYER_ACTOR, -1);
        if (caido_ || !juego::Valido(yo) || cine_ == 1) return;
        if (!deJugador && !red_.Anfitrion() && !conMundo_) return;  // enemigos del anfitrion que aqui ni se ven
        if (levantadoEn_ && (int32_t)(GetTickCount() - levantadoEn_) < 2500) return;  // que no te tumben segun te levantas
        float v = Nat<float>(N::GET_ACTOR_HEALTH, yo), max = Nat<float>(N::GET_ACTOR_MAX_HEALTH, yo);
        if (v <= 0) return;
        if (++heridas_ <= 300) Log("herido por %s: %.1f (vida %.0f/%.0f)", deJugador ? "un jugador" : "un enemigo", d, v, max);
        dano::Marcar(yo, d);
        if (v - d > max * 0.1f) return (void)Nat(N::SET_ACTOR_HEALTH, yo, vida_ = v - d);
        Nat(N::SET_ACTOR_HEALTH, yo, vida_ = max * 0.1f);
        Nat(N::SET_ACTOR_INVULNERABILITY, yo, 1);
        caido_ = true;
        caidoDesde_ = GetTickCount();
        Log("caido");
    }
    juego::Actor inmovil_ = 0;
    void Inmovil(juego::Actor yo) {  // caido no andas, pero conservas el control para poder abrir los menus
        juego::Actor m = caido_ ? juego::Montura(yo) : 0, q = !caido_ ? 0 : m ? m : yo;
        if (q == inmovil_) return;
        if (juego::Valido(inmovil_)) Nat(N::CLEAR_ACTOR_MAX_SPEED, inmovil_);
        if ((inmovil_ = q)) Nat(N::SET_ACTOR_MAX_SPEED_ABSOLUTE, q, 0.01f);
    }
    void AlLevantar() override { Levantar(0.5f); }
    void Levantar(float vida) {
        if (!caido_) return;
        caido_ = false;
        Log("levantado");
        levantadoEn_ = GetTickCount() | 1;
        juego::Actor yo = Nat(N::GET_PLAYER_ACTOR, -1);
        if (!juego::Valido(yo)) return;
        Nat(N::SET_ACTOR_INVULNERABILITY, yo, 0);
        Nat(N::SET_ACTOR_HEALTH, yo, Nat<float>(N::GET_ACTOR_MAX_HEALTH, yo) * vida);
    }
    void Caida(uint32_t ahora, juego::Actor yo, const Estado* h) {
        if (caido_ && (int32_t)(ahora - caidoDesde_) > 30000) {
            Levantar(0.5f);
            if (h && !(h->flags & F_MUERTO)) IrConAnfitrion(yo, *h);
        }
    }
    void CaidaAnfitrion(uint32_t ahora) {  // al anfitrion solo lo tumba el fuego amigo
        if (caido_ && (int32_t)(ahora - caidoDesde_) > 30000) Levantar(0.5f);
    }
    void AyudarCaidos(uint32_t ahora, Vec3 miPos) {  // quedarse 4 s junto a un companero caido lo levanta
        int j = -1;
        if (!caido_ && vivo_)
            for (int i = 0; i < MAX_JUGADORES; ++i)
                if (comp_[i].Presente() && comp_[i].Caido() && Len(comp_[i].Donde() - miPos) < 3) j = i;
        if (j != levantando_) levantando_ = j, junto_ = ahora;
        if (j >= 0 && (int32_t)(ahora - junto_) > 4000) red_.EnviarLevanta(j), junto_ = ahora;
    }
    Mision misionAnf_{};
    char textoObj_[160]{};
    unsigned quitados_ = 0;
    void AlMision(const Mision& m) override {
        if (!MismoModo()) return (void)(misionAnf_ = {});
        if (m.activa != misionAnf_.activa) {
            std::string anf = red_.nombres[0].empty() ? T("El anfitrión") : red_.nombres[0];
            menu_.Aviso(F(m.activa ? "{} ha empezado una misión" : "La misión de {} ha terminado", anf));
            Log("mision del anfitrion: %s", m.activa ? m.nombre : "fin");
        }
        if (m.numero != misionAnf_.numero || m.activa != misionAnf_.activa) {
            sonda::Propio propio;
            // Lo imprime este juego, en su idioma y con su aspecto. Los punteros de icono y sonido no viajan.
            if (m.clave[0]) {
                strncpy_s(textoObj_, m.clave, _TRUNCATE);
                float seg = std::isfinite(m.tiempo) && m.tiempo > 0 && m.tiempo < 60 ? m.tiempo : 8.f;
                int tipo = m.tipo >= 0 && m.tipo < 16 ? m.tipo : 0;
                Nat(N::PRINT_OBJECTIVE_B, (const void*)textoObj_, seg, (int)m.literal, tipo, 0, 0, (int)m.extra, 0);
                Log("objetivo: %s", textoObj_);
            } else Nat(N::HUD_CLEAR_OBJECTIVE);
        }
        misionAnf_ = m;
    }
    void Carteles(uint32_t ahora) {
        std::string t;
        if (!enRed_ || !red_.Conectado()) return;
        std::string anf = red_.nombres[0].empty() ? T("El anfitrión") : red_.nombres[0];
        if (caido_) t = F("Has caído. Quien se quede a tu lado te levantará ({} s)", (int)(30 - (std::min)(30u, (ahora - caidoDesde_) / 1000)));
        else if (levantando_ >= 0) t = F("Levantando a {}...", red_.nombres[levantando_]);
        else {
            for (int i = 0; i < MAX_JUGADORES; ++i)
                if (comp_[i].Presente() && comp_[i].Caido()) t = F("{} ha caído: quédate a su lado y se levantará", red_.nombres[i]);
            if (t.empty() && !red_.Anfitrion()) {
                if (misionAnf_.muerto) t = F("{} ha muerto: espera a que vuelva", anf);
                else if (misionAnf_.cine) t = F("{} está viendo una escena", anf);
            }
        }
        if (!t.empty()) menu_.Cartel(g_pantalla, t);
    }
    uint32_t avisoNombre_ = 0;
    void Nombres() {  // el nombre de cada companero sobre su cabeza
        if (!g_cfg.nombres || !enRed_ || cine_ == 1) return;
        juego::Actor yo = Nat(N::GET_PLAYER_ACTOR, -1);
        Vec3 ojo, dir;
        if (!juego::Valido(yo) || !juego::Camara(yo, ojo, dir)) return;
        for (int i = 0; i < MAX_JUGADORES; ++i) {
            if (!comp_[i].Presente() || red_.nombres[i].empty()) continue;
            Vec3 p = (comp_[i].Vivo() && juego::Valido(comp_[i].Cuerpo()) ? juego::Pos(comp_[i].Cuerpo()) : comp_[i].Donde()) + Vec3{0, comp_[i].Montado() ? 2.9f : 2.1f, 0}, d = p - ojo;
            float lejos = Len(d);
            if (d.x * dir.x + d.y * dir.y + d.z * dir.z < 0.2f * lejos || lejos > 150) continue;  // detras de la camara
            juego::Vector v(p);
            alignas(16) float x[4]{}, y[4]{};
            Nat(N::_TRANSFORM_WORLD_TO_SCREEN, v.Ptr(), (const void*)x, (const void*)y);
            if ((int32_t)(GetTickCount() - avisoNombre_) > 30000) {  // para saber por el registro si sale y donde
                avisoNombre_ = GetTickCount();
                Log("nombres: jugador %d a %.1f m, pantalla %.3f %.3f, sentido de la camara %d", i, lejos, x[0], y[0], juego::g_sentidoCam);
            }
            if (!(x[0] > 0.02f && x[0] < 0.98f && y[0] > 0.03f && y[0] < 0.95f)) continue;
            std::string t = red_.nombres[i];
            if (lejos > 25) t += "  " + std::to_string((int)lejos) + " m";
            menu_.Nombre(g_pantalla, x[0], y[0], t, comp_[i].Caido());
        }
    }
    void SoltarMundo() {  // al salir de la partida todo vuelve a como estaba
        QuitarMarcas();
        MostrarHistoria();
        for (int& b : punto_) {
            if (b > 0 && Nat(N::IS_BLIP_VALID, b)) Nat(N::REMOVE_BLIP, b);
            b = 0;
        }
        if (misionAnf_.activa) Nat(N::HUD_CLEAR_OBJECTIVE);  // era de la partida del anfitrion
        sonda::g_callar = false;
        CambiarMundo(false);
        if (escala_ >= 0) {
            juego::Actor q = Nat(N::GET_PLAYER_ACTOR, -1);
            if (juego::Valido(q)) Nat(N::SET_FACTION_TO_FACTION_DAMAGE_SCALE_FACTOR, Nat(N::GET_ACTOR_FACTION, q), Nat(N::GET_ACTOR_FACTION, q), 1.f);
            escala_ = -1;
        }
        Companero::fuego = false;
        mundo_ = {};
        Levantar(0.5f);
        for (auto& s : seres_)
            if (s.clon && juego::Valido(s.a)) Nat(N::DESTROY_ACTOR, s.a);
        seres_.clear();
        misionAnf_ = {};
        llevar_ = false;
        llevarEn_ = 0;
        levantando_ = -1;
    }
