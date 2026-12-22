    // Parte de Coop: mundo compartido. El anfitrion manda personajes, dano y mision; el invitado los copia.
    // ---- Anfitrion ----
    struct Ser {
        juego::Actor a = 0;
        uint16_t id = 0;
        bool hostil = false, avisado = false, clon = false, muerto = false, visto = false, carro = false;
        float vida = 0;
        int modelo = 0, copias = 0;
        uint32_t desde = 0, revisado = 0, tarea = 0, fin = 0;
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
    void MundoAnfitrion(uint32_t ahora, juego::Actor yo, Vec3 miPos) {
        for (int j = 1; j < MAX_JUGADORES; ++j) {  // lo que le hacen aqui a un invitado, lo sufre alli
            juego::Actor q = 0;
            float d = red_.Activo(j) ? comp_[j].Golpes(q) : 0;
            // lo que dispara otro companero llega de su propio juego: aqui no cuenta
            if (d > 0 && !EsCompanero(q) && (!Mio(q, yo) || Fuego())) red_.EnviarHerido(j, d);
        }
        if (ahora - gente_t_ < 100) return;
        gente_t_ = ahora;
        Enumerar();
        for (auto& s : seres_) s.visto = false;
        for (juego::Actor a : todos_) {
            if (a == yo || a <= 0 || Nuestro(a)) continue;
            auto it = std::find_if(seres_.begin(), seres_.end(), [a](const Ser& s) { return s.a == a; });
            if (it == seres_.end()) {
                if (!juego::Valido(a)) continue;
                bool carro = g_cfg.carros && Nat(N::IS_ACTOR_DRAFT_VEHICLE, a);
                bool animal = !carro && Nat(N::IS_ACTOR_ANIMAL, a) != 0;
                if (animal && (Nat(N::IS_ACTOR_HORSE, a) || !Nat(N::AI_IS_HOSTILE_OR_ENEMY, a, yo))) continue;
                Ser s;
                s.a = a;
                s.id = ++idSer_ ? idSer_ : ++idSer_;
                s.modelo = Nat(N::GET_ACTOR_ENUM, a);
                s.carro = carro;
                s.vida = Nat<float>(N::GET_ACTOR_HEALTH, a);
                seres_.push_back(s);
                it = seres_.end() - 1;
            }
            it->visto = true;
        }
        seres_.erase(std::remove_if(seres_.begin(), seres_.end(), [](const Ser& s) { return !s.visto; }), seres_.end());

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
            if (!s.carro && !s.muerto && ahora - s.revisado > 500) {
                s.revisado = ahora;
                bool h = Nat(N::AI_IS_HOSTILE_OR_ENEMY, s.a, yo) != 0;
                if (h && !s.hostil) s.desde = ahora;
                s.hostil = h;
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
            if (d < 150) orden.push_back({d + (s.hostil ? 0.f : 60.f), i});
        }
        std::sort(orden.begin(), orden.end(), [](const Cand& a, const Cand& b) { return a.d < b.d; });
        if (orden.size() > MAX_GENTE) orden.resize(MAX_GENTE);
        Gente g{};
        g.ms = ahora;
        asientos_.clear();
        for (auto& s : seres_)
            if (s.carro)
                for (int k = 0; k < 6; ++k) {
                    juego::Actor q = Nat(N::GET_ACTOR_IN_VEHICLE_SEAT, s.a, k);
                    if (q > 0) asientos_[q] = {s.id, (uint8_t)k};
                }
        for (auto& c : orden) {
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
                continue;
            }
            auto as = asientos_.find(s.a);
            if (as != asientos_.end()) x.vehiculo = as->second.first, x.asiento = as->second.second;
            int b = Nat(N::GET_BLIP_ON_ACTOR, s.a);
            if (b > 0 && Nat(N::IS_BLIP_VALID, b)) x.flags |= G_MARCA;
            int arma = Nat(N::GET_WEAPON_IN_HAND, s.a);
            x.arma = (int16_t)(arma >= 0 && arma < 200 ? arma : -1);
            if (s.muerto) x.flags |= G_MUERTO;
            if (s.hostil) x.flags |= G_HOSTIL;
            if (Nat(N::IS_ACTOR_SHOOTING, s.a)) x.flags |= G_DISPARA;
            if (!s.muerto && Nat(N::IS_ACTOR_MOUNTED, s.a)) {
                juego::Actor m = Nat(N::GET_MOUNT, s.a);
                if (juego::Valido(m)) x.montura = (int16_t)Nat(N::GET_ACTOR_ENUM, m);
            }
        }
        red_.EnviarGente(g);
        Multiplicar(ahora, yo, miPos, pos, distintos, hostiles, clones);
    }
    bool EsCompanero(juego::Actor a) const {
        for (auto& c : comp_) if (c.Es(a)) return true;
        return false;
    }
    // ---- Fuego amigo ----
    bool fuego_ = g_cfg.fuego != 0;  // lo que quiere el anfitrion
    int escala_ = -1;
    bool Fuego() const { return enRed_ && red_.Conectado() && (red_.Anfitrion() ? fuego_ : mundo_.fuego != 0); }
    static bool Mio(juego::Actor a, juego::Actor yo) { return a > 0 && (a == yo || (Nat(N::IS_ACTOR_MOUNTED, yo) && a == Nat(N::GET_MOUNT, yo))); }
    void AplicarFuego(juego::Actor yo) {
        bool si = Fuego();
        Companero::fuego = si;
        if (escala_ == (int)si) return;
        if (escala_ >= 0) menu_.Aviso(si ? T("Fuego amigo activado") : T("Fuego amigo desactivado"));
        else if (si) menu_.Aviso(T("En esta partida hay fuego amigo"));
        escala_ = si;
        int b = Nat(N::GET_ACTOR_FACTION, yo);
        Nat(N::SET_FACTION_TO_FACTION_DAMAGE_SCALE_FACTOR, b, b, si ? 1.f : 0.f);
        Log("fuego amigo: %d", si);
    }
    void AlBala(int de, int a, float d) override {
        if (!Fuego()) return;
        Log("fuego amigo: el jugador %d hiere al %d (%.0f)", de, a, d);
        if (a == 0) AlHerido(d);
        else red_.EnviarHerido(a, d);
    }
    // Mas enemigos segun jugadores. Un enemigo solo (duelo, jefe) no se multiplica.
    void Multiplicar(uint32_t ahora, juego::Actor yo, Vec3 miPos, const std::vector<Vec3>& pos, int distintos, int hostiles, int clones) {
        int juntos = 0;
        for (int i = 1; i < MAX_JUGADORES; ++i) juntos += comp_[i].Vivo();
        int extra = masEnemigos_ ? (juntos * g_cfg.enemigos + 50) / 100 : 0;
        size_t n = pos.size();
        for (size_t i = 0; i < n; ++i) {
            Ser s = seres_[i];
            if (s.carro) continue;
            int q;
            float d = MasCerca(pos[i], miPos, q);
            if (s.clon) {
                if ((s.muerto && ahora - s.fin > 60000) || (!s.muerto && d > 180)) {
                    Nat(N::DESTROY_ACTOR, s.a);
                    continue;
                }
                if (!s.muerto && ahora - s.tarea > 5000) {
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
            if (ahora - s.desde < 1000 || ahora - s.desde > 30000 || d < 12 || d > 120 || Nat(N::IS_ACTOR_HOGTIED, s.a)) continue;
            static char nombres[64][16];
            static int k = 0;
            char* nombre = nombres[k++ % 64];
            snprintf(nombre, 16, "coop_x%d", k);
            float ang = (float)s.copias * 2.1f + (float)s.id;
            juego::Actor c = juego::Crear(s.modelo, nombre, pos[i] + Vec3{2.5f * cosf(ang), 0.2f, 2.5f * sinf(ang)}, Nat<float>(N::GET_HEADING, s.a));
            ++seres_[i].copias;
            if (!c) continue;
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
        if (igual && ahora - mision_t_ < 3000) return;
        if (m.activa != mision_.activa) Log("mision: %s", m.activa ? m.nombre : "fin");
        mision_ = m;
        mision_t_ = ahora;
        red_.EnviarMision(m);
    }

    std::map<juego::Actor, std::pair<uint16_t, uint8_t>> asientos_;  // quien va sentado en que carro
    Marcas marcas_{};
    uint32_t marcas_t_ = 0, marcasRev_ = 0;
    void EnviarMarcas(uint32_t ahora) {
        if (ahora - marcasRev_ < 250) return;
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
        v.nMarcas = quedan;
        if (!memcmp(&m, &marcas_, sizeof m) && ahora - marcas_t_ < 3000) return;
        marcas_ = m;
        marcas_t_ = ahora;
        red_.EnviarMarcas(m);
    }

    // ---- Invitado ----
    std::vector<int> blips_;
    Marcas puestas_{};
    void AlMarcas(const Marcas& m) override {
        if (!memcmp(&m, &puestas_, sizeof m)) return;
        QuitarMarcas();
        if (!conMundo_ && !misionAnf_.activa) return;
        puestas_ = m;
        for (int i = 0; i < m.n; ++i) {
            juego::Vector p(m.m[i].pos);
            int b = Nat(N::ADD_BLIP_FOR_COORD, p.Ptr(), m.m[i].icono, 0.f, 1, 0);
            if (b > 0) blips_.push_back(b);
        }
        Log("marcadores de mision: %d", (int)blips_.size());
    }
    void QuitarMarcas() {
        for (int b : blips_) if (Nat(N::IS_BLIP_VALID, b)) Nat(N::REMOVE_BLIP, b);
        blips_.clear();
        puestas_ = {};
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
            for (auto& c : gente_) if (c.carro && c.id == id) return c.Cuerpo();
        return 0;
    }
    std::vector<Companero> gente_ = std::vector<Companero>(MAX_GENTE);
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
            if (!c) {
                auto o = omitidos_.find(x.id);
                if (o != omitidos_.end() && ahora - o->second < 5000) continue;
                if (!(x.flags & (G_HOSTIL | G_CARRO)) && HayLocal(x.modelo, x.pos, yo)) {  // este juego ya tiene a esa persona ahi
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
            if (c->carro && !c->Vivo()) c->tiro = x.arma > 0 ? x.arma : 0;
            c->Recibir(DeGente(x, g.ms, b, undead_), ahora);
        }
    }
    bool HayLocal(int modelo, Vec3 p, juego::Actor yo) {
        for (juego::Actor a : todos_)
            if (a != yo && juego::Valido(a) && !Nuestro(a) && Nat(N::GET_ACTOR_ENUM, a) == modelo && Len(juego::Pos(a) - p) < 4) return true;
        return false;
    }
    void CambiarMundo(bool si) {
        if (si == conMundo_) return;
        conMundo_ = si;
        Log("mundo compartido: %d", si);
        Nat(N::ENABLE_AMBIENT_SPAWNING, si ? 0 : 1);
        if (si) return (void)Nat(N::DESTROY_AMBIENT_ACTORS_IF_POSSIBLE);
        for (auto& c : gente_) c.Soltar();
        omitidos_.clear();
        juego::Actor yo = Nat(N::GET_PLAYER_ACTOR, -1);
        if (juego::Valido(yo))
            for (int b : bandos_) Nat(N::SET_FACTION_TO_FACTION_DAMAGE_SCALE_FACTOR, b, Nat(N::GET_ACTOR_FACTION, yo), 1.f);
        bandos_.clear();
    }
    void MundoInvitado(uint32_t ahora, juego::Actor yo, Vec3 miPos) {
        const Estado* h = comp_[0].Ultimo(ahora);
        bool mismo = h && !!(h->flags & F_UNDEAD) == undead_;
        float d = h ? Len(h->pos - miPos) : 0;
        if (Fuego())
            for (int j = 0; j < MAX_JUGADORES; ++j) {
                juego::Actor q = 0;
                float g = j == red_.Yo() ? 0 : comp_[j].Golpes(q);
                if (g > 0 && Mio(q, yo)) red_.EnviarBala(j, g);
            }
        CambiarMundo(mismo && d < (conMundo_ ? 200.f : 160.f));
        if (conMundo_ && ahora - limpieza_ > 500) {
            limpieza_ = ahora;
            Nat(N::ENABLE_AMBIENT_SPAWNING, 0);  // algun script puede volver a encenderlo
            Enumerar();
            for (juego::Actor a : todos_)  // enemigos que solo existirian en este juego
                if (g_cfg.limpiar && a > 0 && a != yo && juego::Valido(a) && !Nuestro(a) && !Nat(N::IS_ACTOR_HORSE, a) && Nat(N::IS_ACTOR_ALIVE, a) &&
                    Nat(N::AI_IS_HOSTILE_OR_ENEMY, a, yo))
                    Nat(N::DESTROY_ACTOR, a), ++quitados_;
        }
        if (conMundo_)
            for (auto& c : gente_) {
                if (!c.id) continue;
                Golpe g{(uint16_t)c.id, 0, 0};
                if (c.MeGolpea(yo, ahora, g)) red_.EnviarGolpe(g);
                c.Tick(ahora, yo, miPos, undead_, true, Carro(c.Vehiculo()));
                if (!c.Ultimo(ahora)) c.Soltar();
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
        juego::Actor m = Nat(N::IS_ACTOR_MOUNTED, yo) ? Nat(N::GET_MOUNT, yo) : 0;
        juego::Teleportar(juego::Valido(m) ? m : yo, h.pos + Vec3{2, 0.3f, 1}, h.rumbo);
        Log("reunido con el anfitrion en (%.1f, %.1f, %.1f)", h.pos.x, h.pos.y, h.pos.z);
    }
    void AlHerido(float d) override {
        juego::Actor yo = Nat(N::GET_PLAYER_ACTOR, -1);
        if (caido_ || !juego::Valido(yo) || cine_ == 1) return;
        float v = Nat<float>(N::GET_ACTOR_HEALTH, yo), max = Nat<float>(N::GET_ACTOR_MAX_HEALTH, yo);
        if (v <= 0) return;
        if (v - d > max * 0.1f) return (void)Nat(N::SET_ACTOR_HEALTH, yo, vida_ = v - d);
        Nat(N::SET_ACTOR_HEALTH, yo, vida_ = max * 0.1f);
        Nat(N::SET_ACTOR_INVULNERABILITY, yo, 1);
        caido_ = true;
        caidoDesde_ = GetTickCount();
        Log("caido");
    }
    void AlLevantar() override { Levantar(0.5f); }
    void Levantar(float vida) {
        if (!caido_) return;
        caido_ = false;
        Log("levantado");
        juego::Actor yo = Nat(N::GET_PLAYER_ACTOR, -1);
        if (!juego::Valido(yo)) return;
        Nat(N::SET_ACTOR_INVULNERABILITY, yo, 0);
        Nat(N::SET_ACTOR_HEALTH, yo, Nat<float>(N::GET_ACTOR_MAX_HEALTH, yo) * vida);
    }
    void Caida(uint32_t ahora, juego::Actor yo, const Estado* h) {
        if (caido_ && ahora - caidoDesde_ > 30000) {
            Levantar(0.5f);
            if (h && !(h->flags & F_MUERTO)) IrConAnfitrion(yo, *h);
        }
    }
    void CaidaAnfitrion(uint32_t ahora) {  // al anfitrion solo lo tumba el fuego amigo
        if (caido_ && ahora - caidoDesde_ > 30000) Levantar(0.5f);
    }
    void AyudarCaidos(uint32_t ahora, Vec3 miPos) {  // quedarse 4 s junto a un companero caido lo levanta
        int j = -1;
        if (!caido_ && vivo_)
            for (int i = 0; i < MAX_JUGADORES; ++i)
                if (comp_[i].Vivo() && comp_[i].Caido() && Len(comp_[i].Donde() - miPos) < 3) j = i;
        if (j != levantando_) levantando_ = j, junto_ = ahora;
        if (j >= 0 && ahora - junto_ > 4000) red_.EnviarLevanta(j), junto_ = ahora;
    }
    Mision misionAnf_{};
    char textoObj_[160]{};
    unsigned quitados_ = 0;
    void AlMision(const Mision& m) override {
        if (m.numero != misionAnf_.numero || m.activa != misionAnf_.activa) {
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
                if (comp_[i].Vivo() && comp_[i].Caido()) t = F("{} ha caído: quédate a su lado y se levantará", red_.nombres[i]);
            if (t.empty() && !red_.Anfitrion()) {
                if (misionAnf_.muerto) t = F("{} ha muerto: espera a que vuelva", anf);
                else if (misionAnf_.cine) t = F("{} está viendo una escena", anf);
            }
        }
        if (!t.empty()) menu_.Cartel(g_pantalla, t);
    }
    void Nombres() {  // el nombre de cada companero sobre su cabeza
        if (!g_cfg.nombres || !enRed_ || cine_ == 1) return;
        int cam = Nat(N::GET_GAME_CAMERA);
        if (cam <= 0) return;
        juego::Vector cp, cd;
        Nat(N::GET_CAMERA_POSITION, cam, cp.Ptr());
        Nat(N::GET_CAMERA_DIRECTION, cam, cd.Ptr());
        Vec3 ojo = cp.Salida(), dir = cd.Salida();
        for (int i = 0; i < MAX_JUGADORES; ++i) {
            if (!comp_[i].Vivo() || red_.nombres[i].empty()) continue;
            Vec3 p = juego::Pos(comp_[i].Cuerpo()) + Vec3{0, comp_[i].Montado() ? 2.9f : 2.1f, 0}, d = p - ojo;
            float lejos = Len(d);
            if (d.x * dir.x + d.y * dir.y + d.z * dir.z < 0.2f * lejos || lejos > 150) continue;  // detras de la camara
            juego::Vector v(p);
            alignas(16) float x[4]{}, y[4]{};
            Nat(N::_TRANSFORM_WORLD_TO_SCREEN, v.Ptr(), (const void*)x, (const void*)y);
            if (!(x[0] > 0.02f && x[0] < 0.98f && y[0] > 0.03f && y[0] < 0.95f)) continue;
            std::string t = red_.nombres[i];
            if (lejos > 25) t += "  " + std::to_string((int)lejos) + " m";
            menu_.Nombre(g_pantalla, x[0], y[0], t, comp_[i].Caido());
        }
    }
    void SoltarMundo() {  // al salir de la partida todo vuelve a como estaba
        QuitarMarcas();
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
