    // Parte de Coop: une sala de Steam, red, menu y Discord. Se incluye dentro de la clase.
    using P = Menu::Pagina;

    void Sesion() {
        sala_.Iniciar();
        g_steam.Atender();
        if (SteamID s = sala_.Pedida()) {
            if (s != sala_.id) {
                if (sala_.fase != Sala::FUERA) Dejar();
                pendiente_ = s;
                menu_.Aviso(T("Entrando en la partida..."));
            }
        }
        if (pendiente_ && sala_.fase == Sala::FUERA) {
            claveSala_.clear();
            sala_.Entrar(pendiente_);
            pendiente_ = 0;
        }
        auto antes = sala_.fase;
        if (sala_.Tick()) {
            AbrirRed();
            menu_.Aviso(sala_.soyAnfitrion ? T("Partida creada") : T("Conectando con el anfitrión..."));
            if (menu_.Abierto()) menu_.Abrir([this](Menu& m) { PSala(m); });
        } else if (antes != Sala::FUERA && sala_.fase == Sala::FUERA && !sala_.error.empty()) menu_.Aviso(sala_.error);
        sala_.Publicar(undead_, mision_.activa ? mision_.nombre : "");
        PresenciaDiscord();
        if (!g_pantalla.Lista()) return;
        g_pantalla.Mando(menu_.Abierto());
        if (!pausa_.Menu()) Nombres(), Carteles(GetTickCount());
        if (!avisoVersion_ && !actualizar_.Nueva().empty()) avisoVersion_ = true, menu_.Aviso(F(actualizar_.Puesta() ? "Versión {} instalada: se usará al volver a abrir el juego" : "Hay una versión nueva: {}", actualizar_.Nueva()));
        menu_.undead = undead_;
        menu_.Tick(g_pantalla, [this](Menu& m) { Principal(m); });
    }
    void AbrirRed() {
        SteamID sala = sala_.id;
        red_.AbrirSteam(sala_.anfitrion, claveSala_.empty() ? 0 : HashClave(claveSala_.c_str()), g_steam.MiNombre(),
                        [sala](SteamID q) { return g_steam.EsMiembro(sala, q); },
                        [this](SteamID q) { return std::find(invitados_.begin(), invitados_.end(), q) != invitados_.end(); },
                        [sala] { return g_steam.LosDe(sala); });
        enRed_ = salaRed_ = true;
        avisoModo_ = false;
    }
    void Dejar() {
        SoltarMundo();
        red_.Cerrar();
        enRed_ = salaRed_ = false;
        for (auto& c : comp_) c.Olvidar();
        sala_.Salir();
        invitados_.clear();
        mundoPend_ = false;
    }
    void PedirClave() {
        menu_.Pedir(T("Contraseña de la partida"), "", 32, true, [this](std::string v) {
            if (sala_.fase != Sala::DENTRO) return;
            claveSala_ = v;
            AbrirRed();
        });
    }
    void FinRed() {
        SoltarMundo();
        enRed_ = salaRed_ = false;
        for (auto& c : comp_) c.Olvidar();
        if (red_.fin == Red::CLAVE_MAL) {
            menu_.Aviso(claveSala_.empty() ? T("La partida tiene contraseña") : T("Contraseña incorrecta"));
            menu_.Abrir([this](Menu& m) { PSala(m); });
            PedirClave();
            return;
        }
        static const char* q[] = {"Has salido de la partida", "La partida está llena", "", "El anfitrión te ha expulsado",
                                  "Se ha perdido la conexión", "El anfitrión ha cerrado la partida"};
        menu_.Aviso(T(q[red_.fin]));
        Dejar();
    }
    // Con el menu abierto el personaje no debe andar ni disparar.
    void Bloquear(bool si) {
        bool cine = cine_ == 1;
        if (si && !bloqueado_ && control_ == 1 && !cine) Nat(N::SET_PLAYER_CONTROL, 0, 0, 0, 0), bloqueado_ = true;
        if (!si && bloqueado_) {
            if (!cine) Nat(N::SET_PLAYER_CONTROL, 0, 1, 0, 0);
            bloqueado_ = false;
        }
    }
    int Jugadores() const {
        int n = 0;
        for (int i = 0; i < MAX_JUGADORES; ++i) n += red_.Conectado() && red_.Activo(i);
        return n;
    }
    void PresenciaDiscord() {
        Discord::Estado e;
        e.linea1 = undead_ ? "Undead Nightmare" : T("Historia");
        e.linea2 = mision_.activa ? T("En una misión") : T("En solitario");
        e.pie = "RDR1-Coop " COOP_VERSION;
        if (!actualizar_.Repo().empty()) {  // los iconos estan en el repositorio, en arte/
            e.imagen = "https://raw.githubusercontent.com/" + actualizar_.Repo() + "/main/arte/" + (undead_ ? "undead.png" : "historia.png");
            e.boton = T("Conseguir el mod");
            e.enlace = actualizar_.Pagina();
        }
        if (sala_.fase == Sala::DENTRO && red_.Conectado()) {
            e.linea2 = (red_.Anfitrion() ? mision_.activa : misionAnf_.activa) ? T("En una misión, en cooperativo") : T("En cooperativo");
            e.pie = F("Jugando como {}", T(NombrePersonaje(g_cfg.modelo)));
            e.sala = std::to_string(sala_.id);
            e.jugadores = (std::max)(1, Jugadores());
            e.max = (std::max)(e.jugadores, g_steam.Limite(sala_.id));
        }
        if (punteria_.bajas || punteria_.disparos) e.linea1 += " \xC2\xB7 " + F("Bajas: {}", punteria_.bajas);
        if (punteria_.disparos) e.linea1 += " \xC2\xB7 " + F("Precisión: {} %", punteria_.Precision());
        discord_.Poner(e);
    }

    // ---- Paginas ----
    static Menu::Fila Boton(std::string t, std::function<void()> f, bool activa = true, std::string der = "") { return {t, der, f, nullptr, activa}; }
    static Menu::Fila Dato(std::string t, std::string der = "") { return {t, der, nullptr, nullptr, false}; }

    void PonerPropio(int si) {
        g_cfg.propio = si;
        WritePrivateProfileStringA("coop", "cambiar_modelo", si ? "1" : "0", g_cfg.ruta);
    }
    void PonerModelo(int m) {
        g_cfg.modelo = m;
        if (g_cfg.propio < 0) PonerPropio(1);
        WritePrivateProfileStringA("coop", "modelo", std::to_string(m).c_str(), g_cfg.ruta);
        Log("personaje: %d (%s)", m, NombrePersonaje(m));
    }
    Menu::Fila FilaPersonaje() {
        return {T("Tu personaje"), T(NombrePersonaje(g_cfg.modelo)), [this] { menu_.Ir([this](Menu& q) { PPersonaje(q); }); }, nullptr, true};
    }
    Menu::Fila FilaIdioma() {
        return {T("Idioma"), IDIOMAS[g_idioma].nombre, nullptr, [](int d) {
                    g_idioma = (g_idioma + d + NUM_IDIOMAS) % NUM_IDIOMAS;
                    WritePrivateProfileStringA("coop", "idioma", IDIOMAS[g_idioma].id, g_cfg.ruta);
                }, true};
    }
    void PPersonaje(Menu& m) {
        m.titulo = T("Tu personaje");
        auto cambia = [this](int) { PonerPropio(g_cfg.propio != 1); };
        m.filas.push_back({T("Verme así en mi pantalla"), g_cfg.propio == 1 ? T("Sí") : T("No"), [cambia] { cambia(1); }, cambia, true});
        for (auto& p : PERSONAJES) {
            int casilla = menu_.fotos.Hay() ? (int)(&p - PERSONAJES) : -1;
            if ((p.undead && !undead_) || !Nat(N::IS_ACTORENUM_INSTALLED, p.modelo)) continue;
            m.filas.push_back(Boton(T(p.nombre), [this, q = p.modelo] { PonerModelo(q); }, true, p.modelo == g_cfg.modelo ? T("elegido") : ""));
            m.filas.back().foto = casilla;
        }
        m.nota = m.filas.size() < 2 ? T("Este juego no tiene ninguno de la lista.") : g_cfg.propio == 1 ? T("El cambio se hace al cerrar el menú, a pie y fuera de escenas.") : T("Así te ven los demás. En tu pantalla sigues igual.");
    }
    void Principal(Menu& m) {
        if (sala_.fase == Sala::DENTRO) return PSala(m);
        m.titulo = T("Cooperativo");
        bool ok = g_steam.listo && sala_.fase == Sala::FUERA;
        m.filas = {
            Boton(T("Crear partida"), [this] {
                if (nombreSala_.empty()) nombreSala_ = Limpio(F("Partida de {}", g_steam.MiNombre()), 40);
                claveSala_.clear();
                menu_.Ir([this](Menu& q) { PCrear(q); });
            }, ok),
            Boton(T("Buscar partidas"), [this] {
                sala_.Buscar();
                menu_.Ir([this](Menu& q) { PBuscar(q); });
            }, ok),
            FilaPersonaje(),
            FilaIdioma(),
        };
        auto cambia = [](int) {
            g_cfg.actualizar = !g_cfg.actualizar;
            WritePrivateProfileStringA("coop", "actualizar", g_cfg.actualizar ? "1" : "0", g_cfg.ruta);
        };
        if (!actualizar_.Repo().empty()) m.filas.push_back({T("Actualizar el mod solo"), g_cfg.actualizar ? T("Sí") : T("No"), [cambia] { cambia(1); }, cambia, true});
        std::string v = actualizar_.Nueva();
        if (actualizar_.Puesta()) m.filas.push_back(Dato(F("Versión {} instalada: reabre el juego", v)));
        else if (!v.empty()) m.filas.push_back(Boton(F("Hay una versión nueva: {}", v), [this] { actualizar_.Abrir(); }, true, T("abrir la página")));
        if (sala_.fase != Sala::FUERA) {
            m.filas.push_back(Boton(T("Cancelar"), [this] { Dejar(); }));
            m.nota = sala_.fase == Sala::CREANDO ? T("Creando la partida...") : T("Entrando en la partida...");
        } else if (!g_steam.listo) m.nota = T("Steam no está disponible. Abre el juego desde Steam.");
        else if (!sala_.error.empty()) m.nota = sala_.error;
        else m.nota = T("También puedes unirte a un amigo desde Steam o Discord.");
    }
    void PCrear(Menu& m) {
        if (sala_.fase != Sala::FUERA) return Principal(m);
        static const char* tipos[] = {"Solo con invitación", "Amigos", "Pública"};
        m.titulo = T("Crear partida");
        m.filas = {
            {T("Nombre"), nombreSala_, [this] {
                 menu_.Pedir(T("Nombre de la partida"), nombreSala_, 40, false, [this](std::string v) { if (!v.empty()) nombreSala_ = Limpio(v, 40); });
             }, nullptr, true},
            {T("Quién puede entrar"), T(tipos[tipoSala_]), nullptr, [this](int d) { tipoSala_ = (tipoSala_ + d + 3) % 3; }, true},
            {T("Jugadores"), std::to_string(maxSala_), nullptr, [this](int d) { maxSala_ = 2 + (maxSala_ - 2 + d + MAX_JUGADORES - 1) % (MAX_JUGADORES - 1); }, true},
            {T("Contraseña"), claveSala_.empty() ? T("Ninguna") : T("Puesta"), [this] {
                 menu_.Pedir(T("Contraseña (vacía = ninguna)"), "", 32, true, [this](std::string v) { claveSala_ = v; });
             }, nullptr, true},
            {T("Enemigos"), masEnemigos_ ? T("Más con más jugadores") : T("Los normales"), nullptr, [this](int) { masEnemigos_ = !masEnemigos_; }, true},
            {T("Fuego amigo"), fuego_ ? T("Sí") : T("No"), nullptr, [this](int) { fuego_ = !fuego_; }, true},
            Boton(T("Empezar"), [this] { sala_.Crear(tipoSala_, maxSala_, nombreSala_, !claveSala_.empty()); }),
        };
        m.nota = tipoSala_ == SALA_PUBLICA ? T("Cualquiera podrá verla en el buscador.") : tipoSala_ == SALA_AMIGOS ? T("Tus amigos podrán unirse sin invitación.") : T("Solo entra quien tú invites.");
    }
    void PBuscar(Menu& m) {
        if (sala_.fase != Sala::FUERA) return Principal(m);
        m.titulo = T("Buscar partidas");
        m.filas.push_back(Boton(sala_.buscando ? T("Buscando...") : T("Actualizar"), [this] { sala_.Buscar(); }, !sala_.buscando));
        for (auto& s : sala_.lista) {
            bool llena = s.jugadores >= s.max;
            std::string d = std::string(s.compatible ? "" : T("otra versión") + std::string("   ")) + (s.clave ? T("con contraseña") + std::string("   ") : "") + (s.undead ? "Undead" : T("Historia")) + "   " +
                            std::to_string(s.jugadores) + "/" + std::to_string(s.max);
            m.filas.push_back(Boton(s.nombre, [this, s] {
                auto entrar = [this, s](std::string v) {
                    claveSala_ = v;
                    if (sala_.fase == Sala::FUERA) sala_.Entrar(s.id);
                };
                if (s.clave) menu_.Pedir(T("Contraseña de la partida"), "", 32, true, entrar);
                else entrar("");
            }, s.compatible && !llena, d));
        }
        if (!sala_.buscando && sala_.lista.empty()) m.nota = T("No hay partidas públicas ahora mismo. Crea una.");
    }
    void PSala(Menu& m) {
        if (sala_.fase != Sala::DENTRO) return Principal(m);
        SalaInfo s = Sala::Leer(sala_.id);
        m.titulo = s.nombre;
        for (int i = 0; i < MAX_JUGADORES; ++i) {
            if (!red_.Conectado() || !red_.Activo(i)) continue;
            std::string n = i == red_.Yo() ? Limpio(g_steam.MiNombre(), 32) : red_.nombres[i];
            std::string d = i == 0 ? T("anfitrión") : i == red_.Yo() ? T("tú") : "";
            if (sala_.soyAnfitrion && i) m.filas.push_back(Boton(n, [this, i, n] { menu_.Ir([this, i, n](Menu& q) { PJugador(q, i, n); }); }, true, d));
            else m.filas.push_back(Dato(n, d));
        }
        if (!red_.Abierta()) m.filas.push_back(Boton(T("Escribir la contraseña"), [this] { PedirClave(); }));
        if (red_.Conectado() && !sala_.soyAnfitrion && s.undead == undead_)
            m.filas.push_back(Boton(T("Ir con el anfitrión"), [this] { llevar_ = true, menu_.Cerrar(); }));
        m.filas.push_back(FilaPersonaje());
        if (sala_.soyAnfitrion) m.filas.push_back({T("Fuego amigo"), fuego_ ? T("Sí") : T("No"), nullptr, [this](int) { fuego_ = !fuego_; }, true});
        else if (red_.Conectado()) m.filas.push_back(Dato(T("Fuego amigo"), Fuego() ? T("Sí") : T("No")));
        if (red_.Conectado() && !sala_.soyAnfitrion) m.filas.push_back(Dato(T("Misión del anfitrión"), misionAnf_.activa ? T("En marcha") : T("Ninguna")));
        m.filas.push_back(FilaIdioma());
        m.filas.push_back(Boton(T("Invitar a un amigo"), [this] { menu_.Ir([this](Menu& q) { PAmigos(q); }); }));
        m.filas.push_back(Boton(T("Copiar enlace de invitación"), [this] { Copiar(sala_.Enlace()); }));
        m.filas.push_back(Boton(sala_.soyAnfitrion ? T("Cerrar la partida") : T("Salir de la partida"), [this] {
            Dejar();
            menu_.Abrir([this](Menu& q) { Principal(q); });
        }));
        if (!red_.Abierta()) m.nota = T("Falta la contraseña.");
        else if (!red_.Conectado()) m.nota = T("Conectando con el anfitrión...");
        else if (!s.anfitrion) m.nota = "";
        else if (s.undead != undead_) m.nota = s.undead ? T("El anfitrión está en Undead Nightmare: carga ese modo.") : T("El anfitrión está en la historia: carga ese modo.");
        else m.nota = std::string(undead_ ? "Undead Nightmare" : T("Historia")) + ", " + F("{} de {} jugadores", Jugadores(), s.max);
    }
    void PJugador(Menu& m, int i, const std::string& n) {
        if (!red_.Conectado() || !red_.Activo(i) || red_.nombres[i] != n) return PSala(m);
        m.titulo = n;
        m.filas = {Boton(T("Expulsar de la partida"), [this, i] {
                       red_.Expulsar(i, *this);
                       menu_.Volver();
                   }),
                   Boton(T("Volver"), [this] { menu_.Volver(); })};
    }
    void PAmigos(Menu& m) {
        if (sala_.fase != Sala::DENTRO) return Principal(m);
        m.titulo = T("Invitar a un amigo");
        if (g_steam.Superposicion())
            m.filas.push_back(Boton(T("Abrir la ventana de Steam"), [this] {
                g_steam.VentanaInvitar(sala_.id);
                menu_.Cerrar();
            }));
        std::vector<std::pair<std::string, SteamID>> v;
        for (int i = 0, n = (std::min)(g_steam.Amigos(), 500); i < n; ++i) {
            SteamID a = g_steam.Amigo(i);
            if (a && g_steam.EstadoAmigo(a) > 0) v.push_back({Limpio(g_steam.Nombre(a), 32), a});
        }
        std::sort(v.begin(), v.end());
        for (auto& [n, a] : v) {
            bool ya = std::find(invitados_.begin(), invitados_.end(), a) != invitados_.end();
            m.filas.push_back(Boton(n, [this, n = n, a = a, ya] {
                if (g_steam.Invitar(sala_.id, a)) {
                    if (!ya) invitados_.push_back(a);
                    menu_.Aviso(F("Invitación enviada a {}", n));
                } else menu_.Aviso(T("Steam no ha podido enviar la invitación"));
            }, true, ya ? T("invitado") : ""));
        }
        m.nota = v.empty() ? T("No tienes amigos conectados en Steam.") : sala_.soyAnfitrion ? T("A quien invites aquí no se le pide contraseña.") : "";
    }
    void Copiar(const std::string& t) {
        bool ok = false;
        if (OpenClipboard(nullptr)) {
            EmptyClipboard();
            if (HGLOBAL g = GlobalAlloc(GMEM_MOVEABLE, t.size() + 1)) {
                memcpy(GlobalLock(g), t.c_str(), t.size() + 1);
                GlobalUnlock(g);
                ok = SetClipboardData(CF_TEXT, g) != nullptr;
                if (!ok) GlobalFree(g);
            }
            CloseClipboard();
        }
        menu_.Aviso(ok ? T("Enlace copiado: pégalo en Discord") : T("No se ha podido copiar"));
    }
