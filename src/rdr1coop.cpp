// RDR1-Coop: salas por Steam, de dos a cuatro jugadores en el mundo libre y sonda de misiones.
#include "red.h"
#include "sala.h"
#include "textos.h"
#include "menu.h"
#include "discord.h"
#include "companero.h"
#include "sonda.h"
#include "mapa.h"
#include "pausa.h"
#include "deadeye.h"
#include "sonido.h"
#include "dano.h"
#include "actualizar.h"
#include "punteria.h"
#include "disfraz.h"
#include <cwchar>
#include <map>
#include <memory>

#define COOP_VERSION "0.13.0"

struct Config {
    char modo[16], ip[64], clave[64], nombre[33], discord[32];
    int tecla, puerto, modelo, fantasmas, retraso, sonda, enemigos, limpiar, nombres, carros, mando, fuego, deadeye, raton, propio, actualizar, sinpausa, gestos;
    char idioma[8], repo[128];
    char ruta[MAX_PATH];
} g_cfg;

static void LeerConfig(HMODULE self) {
    char p[MAX_PATH];
    GetModuleFileNameA(self, p, MAX_PATH);
    char* s = strrchr(p, '\\');
    if (!s || s - p > MAX_PATH - 20) return;
    strcpy_s(s + 1, MAX_PATH - (s + 1 - p), "RDR1Coop.ini");
    strcpy_s(g_cfg.ruta, p);
    auto t = [&](const char* k, const char* d, char* o, int n) { GetPrivateProfileStringA("coop", k, d, o, n, p); };
    auto i = [&](const char* k, int d, int a, int b) {
        int v = (int)GetPrivateProfileIntA("coop", k, d, p);
        return v < a ? a : v > b ? b : v;
    };
    t("modo", "menu", g_cfg.modo, sizeof g_cfg.modo);
    t("ip", "127.0.0.1", g_cfg.ip, sizeof g_cfg.ip);
    t("clave", "", g_cfg.clave, sizeof g_cfg.clave);
    t("nombre", "Forastero", g_cfg.nombre, sizeof g_cfg.nombre);
    t("discord_id", "", g_cfg.discord, sizeof g_cfg.discord);
    g_cfg.tecla = i("tecla_menu", VK_F7, 1, 254);
    g_cfg.puerto = i("puerto", 27910, 1024, 65535);
    g_cfg.modelo = i("modelo", 547, 0, 1999);
    if (g_cfg.modelo == 1281) g_cfg.modelo = MARSTON;  // hasta la 0.12.0 la lista ofrecia ese por error
    g_cfg.fantasmas = i("fantasmas", 1, 1, MAX_JUGADORES - 1);
    g_cfg.retraso = i("retraso", 3000, 500, 20000);
    g_cfg.sonda = i("sonda", 1, 0, 1);
    g_cfg.enemigos = i("enemigos_por_jugador", 100, 0, 200);
    g_cfg.fuego = i("fuego_amigo", 0, 0, 1);
    g_cfg.deadeye = i("dead_eye_sin_lenta", 1, 0, 1);
    t("idioma", "auto", g_cfg.idioma, sizeof g_cfg.idioma);
    t("repositorio", "", g_cfg.repo, sizeof g_cfg.repo);
    g_cfg.raton = i("raton", 1, 0, 1);
    g_cfg.actualizar = i("actualizar", 1, 0, 1);
    g_cfg.sinpausa = i("menu_sin_pausa", 1, 0, 1);
    g_cfg.propio = i("cambiar_modelo", -1, -1, 1);
    gestos::g_activo = (g_cfg.gestos = i("gestos", 1, 0, 1)) != 0;
    g_idioma = BuscarIdioma(g_cfg.idioma);
    g_cfg.nombres = i("nombres", 1, 0, 1);
    g_cfg.carros = i("carros", 1, 0, 1);
    g_cfg.mando = i("mando", 1, 0, 1);
    g_cfg.limpiar = i("limpiar_mundo", 1, 0, 1);
}

struct Fantasmas {  // repite tus movimientos con retraso: prueba con un solo PC
    static constexpr int N = 512;
    Estado e[N];
    unsigned w = 0, r[MAX_JUGADORES]{};
};

static Pantalla g_pantalla;

class Coop : Red::Eventos {
    Red red_;
    Companero comp_[MAX_JUGADORES];
    Fantasmas fan_;
    bool fantasma_ = false, enRed_ = false, undead_ = false, mundoPend_ = false;
    bool reinicio_ = false, vivo_ = true;
    float vida_ = 0;
    Vec3 antes_{};
    int control_ = -1, cine_ = -1, climaEnviado_ = -1, fuegoEnviado_ = -1;
    uint32_t envio_ = 0, envioMundo_ = 0, info_ = 0, aplicado_ = 0;
    Mundo mundo_{};
    Sala sala_;
    Menu menu_;
    Discord discord_;
    DeadEye deadeye_;
    Actualizar actualizar_;
    Disfraz disfraz_;
    Pausa pausa_;
    Punteria punteria_;  // desde que se abrio el juego
    bool avisoVersion_ = false;
    bool hayMenu_ = false, salaRed_ = false, bloqueado_ = false, avisoModo_ = false;
    std::string claveSala_, nombreSala_;
    int tipoSala_ = SALA_PUBLICA, maxSala_ = MAX_JUGADORES;
    std::vector<SteamID> invitados_;
    SteamID pendiente_ = 0;

    void AlEstado(int j, const Estado& e) override { comp_[j].Recibir(e, GetTickCount()); }
    void AlMundo(const Mundo& m) override {
        mundo_ = m;
        mundoPend_ = true;
    }
    void AlSalir(int j) override {
        comp_[j].Olvidar();
        if (!red_.nombres[j].empty()) menu_.Aviso(F("{} se ha ido", red_.nombres[j]));
    }
    void AlEntrar(int j) override { climaEnviado_ = -1, menu_.Aviso(F("{} se ha unido", red_.nombres[j])); }

public:
    void Iniciar() {
        for (int i = 0; i < MAX_JUGADORES; ++i) comp_[i].Id(i);
        mapa::Preparar();
        fantasma_ = !_stricmp(g_cfg.modo, "fantasma");
        bool anf = !_stricmp(g_cfg.modo, "anfitrion"), inv = !_stricmp(g_cfg.modo, "invitado");
        if ((anf || inv) && !*g_cfg.clave) Log("ERROR: falta 'clave' en RDR1Coop.ini; no se abre la red");
        else if (anf || inv) enRed_ = red_.Abrir(anf, g_cfg.ip, (uint16_t)g_cfg.puerto, HashClave(g_cfg.clave), g_cfg.nombre);
        Log("modo %s", g_cfg.modo);
        hayMenu_ = !fantasma_ && !anf && !inv && g_pantalla.Iniciar(GetModuleHandleW(L"ScriptHookRDR.dll"), g_cfg.tecla);
        menu_.raton = g_cfg.raton;
        menu_.fotos.Iniciar(GetModuleHandleW(L"ScriptHookRDR.dll"));
        if (hayMenu_) {
            static const char* volatile marca = "RDR1COOP_VERSION=" COOP_VERSION ";";  // lo busca la version anterior antes de instalar esta
            actualizar_.Iniciar(g_cfg.repo, strchr(marca, '=') ? COOP_VERSION : "", g_cfg.actualizar);
        }
        if (GetPrivateProfileIntA("coop", "cambio_en_curso", 0, g_cfg.ruta)) {
            Log("disfraz: el juego se cerro justo despues de cambiar de modelo; se apaga");
            WritePrivateProfileStringA("coop", "cambio_en_curso", nullptr, g_cfg.ruta);
            PonerPropio(0);
            menu_.Aviso(T("El juego se cerró al cambiarte el modelo: lo he desactivado"));
        }
        if (hayMenu_ && g_cfg.mando) g_pantalla.IniciarMando();
        if (hayMenu_) discord_.Iniciar(g_cfg.discord, [this](uint64_t s) { sala_.Pedir(s, "Discord"); });
    }

    void Reiniciar() { reinicio_ = true; }  // el juego recargo la partida

    // Para saber por el registro si un tiron es del mod o del juego
    double antesT_ = 0;
    unsigned tirones_ = 0;
    static double Ms() {
        static LARGE_INTEGER f{};
        LARGE_INTEGER t;
        if (!f.QuadPart) QueryPerformanceFrequency(&f);
        QueryPerformanceCounter(&t);
        return t.QuadPart * 1000.0 / f.QuadPart;
    }
    void Tick() {
        double t0 = Ms(), hueco = antesT_ > 0 ? t0 - antesT_ : 0;
        Companero::NuevoFotograma();
        Hacer();
        double t1 = Ms();
        antesT_ = t1;
        if ((t1 - t0 > 8 || (hueco > 80 && hueco < 3000)) && enRed_ && red_.Conectado() && ++tirones_ <= 400) {
            const Estado* h = comp_[red_.Anfitrion() ? 1 : 0].Ultimo(GetTickCount());
            Log("tiron: mod %.1f ms, juego %.0f ms (creados %d, quitados %d, por quitar %d, mundo %d, a %.0f m)", t1 - t0, hueco, Companero::creadas, Companero::quitadas, (int)Companero::sobran.size(), conMundo_, h ? Len(h->pos - antes_) : -1.f);
        }
    }

private:
    void Hacer() {
        uint32_t ahora = GetTickCount() | 1;  // impar: 0 significa "nunca" en las marcas de tiempo
        if (reinicio_) {
            reinicio_ = false;
            Limpiar();
            punteria_.Olvidar();
            disfraz_.Olvidar();
            menu_.fotos.Olvidar();
        }
        if (hayMenu_) Sesion();
        if (enRed_) red_.Tick(ahora, *this);
        sonda::g_callar = enRed_ && red_.Conectado() && !red_.Anfitrion() && misionAnf_.activa && MismoModo();
        pausa_.Tick(g_cfg.sinpausa && enRed_ && Jugadores() > 1, ahora);
        Bloquear(menu_.Abierto());  // ni en el menu de pausa ni caido: sin el control, el juego no deja abrir sus menus
        if (salaRed_ && !red_.Abierta()) FinRed();
        juego::Actor yo = Nat(N::GET_PLAYER_ACTOR, -1);
        if (!juego::Valido(yo)) return;
        Inmovil(yo);
        deadeye_.Tick(g_cfg.deadeye && enRed_, ahora);  // en toda la partida, aunque alguien deje de responder un rato
        Vigilar();
        if (ahora - envio_ >= 33) {
            envio_ = ahora;
            Estado e;
            if (juego::LeerLocal(yo, SoloUndead(g_cfg.modelo) && !undead_ ? MODELO_SEGURO : g_cfg.modelo, ahora, e)) {
                undead_ = e.flags & F_UNDEAD;
                if (caido_) e.flags |= F_CAIDO;
                e.atado = Nat(N::IS_ACTOR_HOGTIED, yo) != 0;
                if (e.atado) e.flags &= ~F_TIRADO;  // atado tambien esta por los suelos, pero su copia se ata, no se tumba
                if (enRed_ && red_.Conectado()) MiCarro(yo, e), MiCarga(yo, e);
                if (fantasma_ && Len(e.pos - antes_) > 15) Limpiar();  // reaparicion: no repetir lo de antes
                antes_ = e.pos;
                VigilarVida(yo, e);
                if (enRed_) red_.EnviarEstado(e);
                if (fantasma_) fan_.e[fan_.w++ % Fantasmas::N] = e;
            }
        }
        if (hayMenu_) {
            bool vale = g_cfg.propio == 1 && !(SoloUndead(g_cfg.modelo) && !undead_);
            bool puede = control_ == 1 && cine_ != 1 && !bloqueado_ && !caido_ && Nat(N::IS_ACTOR_ALIVE, yo) && !juego::Montura(yo) && !Nat(N::IS_ACTOR_INSIDE_VEHICLE, yo);
            if (disfraz_.Tick(ahora, yo, vale ? g_cfg.modelo : -1, puede, g_cfg.ruta)) menu_.Aviso(T("Ese personaje no se puede llevar en tu pantalla"));
            disfraz_.Mantener();
        }
        punteria_.Tick(ahora, yo, [this](int a) {  // antes que el mundo, que repone la vida de las copias
            for (auto& c : comp_) if (c.Es(a)) return true;
            return false;
        });
        if (fantasma_) MoverFantasmas(ahora);
        if (enRed_) SincronizarMundo(ahora);
        sonido_.Anotar(ahora);
        Vec3 p = juego::Pos(yo);
        int n = 0;
        if (enRed_ && red_.Conectado()) {
            AplicarFuego(yo);
            if (red_.Anfitrion()) CaidaAnfitrion(ahora), MundoAnfitrion(ahora, yo, p), MisionAnfitrion(ahora);
            else MundoInvitado(ahora, yo, p);
            AyudarCaidos(ahora, p);
            TomarCaballo(ahora, yo);
        } else MisionAnfitrion(ahora);  // en solitario, para el estado de Discord
        for (auto& c : comp_) {
            c.Vulnerable(enRed_ && (red_.Anfitrion() || Fuego()));
            c.Tick(ahora, yo, p, undead_, control_ == 1 || bloqueado_, Carro(c.Vehiculo()));
            c.Reservar();
            if (Ata t; c.PideAta(t) && enRed_ && red_.Conectado()) red_.EnviarAta(t);
            n += c.Presente();
        }
        if (enRed_ && red_.Conectado()) Cargas(ahora);
        Puntos(ahora);
        if (enRed_ && red_.Conectado()) Censo(ahora);
        if (ahora - info_ >= 5000) {
            info_ = ahora;
            juego::SoltarModelos();
            Log("estado: pos=(%.1f, %.1f, %.1f) undead=%d companeros=%d", p.x, p.y, p.z, undead_, n);
            int g = 0;
            for (auto& c : gente_) g += c.Vivo();
            if (punteria_.disparos || punteria_.bajas) Log("  punteria: disparos=%d aciertos=%d bajas=%d", punteria_.disparos, punteria_.aciertos, punteria_.bajas);
            if (enRed_) Log("  mundo: propios=%d refuerzos=%u bajas_ajenas=%u copias=%d quitados=%u zombis=%u azuzados=%u cadaveres=%d", (int)seres_.size(), refuerzos_, bajas_, g, quitados_, sonda::g_nZombis, azuzados_, (int)cadaveres_.size());
            if (enRed_ && red_.Conectado()) {
                if (red_.Anfitrion()) Log("  reparto: envio %d personajes", enviados_);
                else Log("  reparto: listas recibidas=%u ilegibles=%u personajes descartados=%d", red_.genteLlega, red_.genteRota, red_.genteMala);
            }
            float peor = 0, suma = 0;
            unsigned saltos = 0;
            for (auto& c : gente_) if (c.Vivo()) suma += c.error, peor = (std::max)(peor, c.errorMax), saltos += c.saltos, c.errorMax = 0;
            if (g) Log("  copias: a %.2f m de su sitio de media, %.2f la peor, saltos=%u, objetos=%d", suma / g, peor, saltos, copiasObj_.Hay());
            for (int i = 0; i < MAX_JUGADORES; ++i)
                if (comp_[i].Vivo()) {
                    Log("  companero %d: error=%.2f max=%.2f saltos=%u", i, comp_[i].error, comp_[i].errorMax, comp_[i].saltos);
                    comp_[i].errorMax = 0;
                }
        }
    }

private:
#include "sesion.inl"
#include "mundo.inl"
    void Limpiar() {
        for (auto& c : comp_) c.Olvidar();
        for (auto& c : gente_) c.Soltar();
        blips_.clear();
        ocultos_.clear();
        for (int& b : punto_) b = 0;
        puestas_ = {};
        cadaveres_.clear();
        copiasObj_.Olvidar();
        fuera_.clear();
        for (auto& g : cargas_) g = {};
        miCarga_ = 0;
        atadoEn_ = 0;
        Companero::sobran.clear();
        nuevos_.clear();
        iguales_.clear();
        juego::g_caballo = juego::g_ultimo = 0;
        seres_.clear();  // el juego ya se los ha llevado con la recarga
        conMundo_ = caido_ = false;
        for (auto& r : fan_.r) r = fan_.w;
    }
    void VigilarVida(juego::Actor yo, const Estado& e) {
        bool vivo = !(e.flags & F_MUERTO);
        if (e.vida < vida_ || (vivo_ && !vivo)) {
            int a = Nat(N::GET_LAST_ATTACKER, yo), quien = -1;
            for (int i = 0; i < MAX_JUGADORES; ++i)
                if (comp_[i].Es(a)) quien = i;
            if (quien >= 0 || !vivo) Log("%s: vida %.0f -> %.0f, atacante=%d companero=%d", vivo ? "herido" : "MUERTO", vida_, e.vida, a, quien);
            if (quien >= 0 && vivo && Fuego()) {  // el tiro de verdad lo cuenta el juego de quien dispara
                Nat(N::SET_ACTOR_HEALTH, yo, vida_);
                return;
            }
        }
        vida_ = e.vida;
        vivo_ = vivo;
    }
    void MoverFantasmas(uint32_t ahora) {
        for (int g = 1; g <= g_cfg.fantasmas; ++g) {
            unsigned& r = fan_.r[g];
            if (fan_.w - r > Fantasmas::N) r = fan_.w - Fantasmas::N;
            uint32_t ret = (uint32_t)(g_cfg.retraso * g);
            while (r != fan_.w && ahora - fan_.e[r % Fantasmas::N].ms >= ret) {
                Estado e = fan_.e[r++ % Fantasmas::N];
                e.ms += ret;
                static const Vec3 lado[] = {{}, {2.5f, 0, 0}, {-2.5f, 0, 0}, {0, 0, 2.5f}};
                e.pos = e.pos + lado[g];  // a un lado: si no, te empujan al pararte
                comp_[g].Recibir(e, ahora);
            }
        }
    }
    int sonidoEnviado_ = -2;
    void SincronizarMundo(uint32_t ahora) {
        if (red_.Anfitrion()) {
            int clima = Nat(N::GET_WEATHER), sonido = Sonido::Leer();
            if (ahora - envioMundo_ < 5000 && clima == climaEnviado_ && sonido == sonidoEnviado_ && (int)fuego_ == fuegoEnviado_) return;
            envioMundo_ = ahora;
            climaEnviado_ = clima;
            sonidoEnviado_ = sonido;
            fuegoEnviado_ = fuego_;
            red_.EnviarMundo({Nat(N::GET_TIME_OF_DAY), clima, (uint8_t)undead_, (uint8_t)fuego_, (uint8_t)sonido});
        } else if (mundoPend_ && ahora - aplicado_ >= 2000) {
            mundoPend_ = false;
            aplicado_ = ahora;
            if (!!mundo_.undead != undead_) return;  // cada uno en un modo distinto
            if (HoraDistinta(Nat(N::GET_TIME_OF_DAY), mundo_.hora)) Nat(N::SET_TIME_OF_DAY, mundo_.hora);
            if (mundo_.clima >= 0 && mundo_.clima < 32 && Nat(N::GET_WEATHER) != mundo_.clima)
                Nat(N::SET_WEATHER, mundo_.clima, TRANSICION_CLIMA);
        }
    }
    void Vigilar() {
        int c = Nat(N::IS_PLAYER_CONTROLLABLE, 0) != 0, k = Nat(N::CUTSCENE_MANAGER_IS_CUTSCENE_PLAYING) != 0;
        if (c != control_) Log("SONDA control del jugador: %d", control_ = c);
        if (k != cine_) Log("SONDA cinematica en marcha: %d", cine_ = k);
    }
};

static DWORD TickSeguro(Coop* c) {
    __try {
        c->Tick();
        return 0;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return GetExceptionCode();
    }
}

static void ScriptLoop() {
    static bool sonda = false;
    static std::unique_ptr<Coop> coop;  // si el juego reinicia el script, se conserva
    Log("script en marcha (hilo %lu)", GetCurrentThreadId());
    if (g_cfg.sonda && !sonda) {
        sonda = true;
        sonda::Arrancar();
    }
    if (!coop) {
        coop = std::make_unique<Coop>();
        coop->Iniciar();
    } else
        coop->Reiniciar();
    int fallos = 0;
    for (;;) {
        if (fallos < 3)
            if (DWORD e = TickSeguro(coop.get())) {
                Log("ERROR: excepcion 0x%08lX en el juego%s", e, ++fallos == 3 ? "; cooperativo apagado" : "");
            }
        pWait(0);
    }
}

template <class T>
static bool Resolve(HMODULE m, const char* name, T& out) {
    out = reinterpret_cast<T>(GetProcAddress(m, name));
    if (!out) Log("ERROR: ScriptHookRDR no exporta %s", name);
    return out != nullptr;
}

static void Start(HMODULE self) {
    GetModuleFileNameW(self, g_log, MAX_PATH);
    wchar_t* slash = wcsrchr(g_log, L'\\');
    if (!slash || slash - g_log > MAX_PATH - 20) return;
    wcscpy_s(slash + 1, MAX_PATH - (slash + 1 - g_log), L"RDR1Coop.log");
    Log("==== RDR1-Coop " COOP_VERSION " (pid %lu)", GetCurrentProcessId());
    LeerConfig(self);
    HMODULE sh = GetModuleHandleW(L"ScriptHookRDR.dll");
    if (!sh) sh = LoadLibraryW(L"ScriptHookRDR.dll");
    if (!sh) return Log("ERROR: no se pudo cargar ScriptHookRDR.dll (%lu)", GetLastError());
    bool ok = Resolve(sh, "?scriptRegister@@YAXPEAUHINSTANCE__@@P6AXXZ@Z", pRegister);
    ok &= Resolve(sh, "?scriptWait@@YAXK@Z", pWait);
    ok &= Resolve(sh, "?nativeInit@@YAX_K@Z", pInit);
    ok &= Resolve(sh, "?nativePush64@@YAX_K@Z", pPush);
    ok &= Resolve(sh, "?nativeCall@@YAPEA_KXZ", pCall);
    if (!ok) return;
    Resolve(sh, "?worldGetAllActors@@YAHPEAHH@Z", pTodos);
    pRegister(self, ScriptLoop);
    Log("script registrado; carga una partida para que empiece");
}

// Solo para las pruebas: como si la historia lanzara un script o un objetivo. El juego no la llama.
extern "C" __declspec(dllexport) void PruebaSonda(int que, const char* t, uint64_t* r) {
    if (GetModuleHandleW(L"RDR.exe")) return;
    uint64_t a[8] = {(uint64_t)t, 0x40A00000, 0, 1, 0, 0, 0, 0};
    if (que == 8) a[0] = 42, a[1] = (uint64_t)t;
    if (que == 9) a[0] = 103, a[1] = 1241;
    CtxNativa c{r, 8, a};
    sonda::g_puntos[que].original = [](CtxNativa* x) { *x->ret = 42; };
    sonda::Entra(que, &c);
}

extern "C" __declspec(dllexport) void PruebaObjeto(int que, const char* nombre, const char* ruta, float* p, int num) {
    if (GetModuleHandleW(L"RDR.exe")) return;
    static int n;
    n = num;
    uint64_t a[8]{9, (uint64_t)nombre, (uint64_t)ruta}, r = 0;
    memcpy(&a[3], p, 8), memcpy(&a[4], p + 2, 4), memcpy(&a[5], p + 3, 8), memcpy(&a[6], p + 5, 4);
    CtxNativa c{&r, 8, a};
    sonda::g_puntos[que].original = [](CtxNativa* x) { *x->ret = n; };
    sonda::Entra(que, &c);
}

BOOL APIENTRY DllMain(HMODULE self, DWORD reason, LPVOID) {
    if (reason == DLL_PROCESS_ATTACH) {
        DisableThreadLibraryCalls(self);
        Start(self);
    }
    return TRUE;
}
