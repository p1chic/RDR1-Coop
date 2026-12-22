// Pruebas sin juego ni red: interpolacion, validacion, hora y enganche de la sonda.
#include "../src/red.h"
#include "../src/sonda.h"
#include "../src/gestos.h"
#include "../src/deadeye.h"
#include "../src/personajes.h"
#include "../src/textos.h"
#include "../src/actualizar.h"
static int g_mal;
#define OK(x) ((x) ? (void)printf("ok    %s\n", #x) : (void)(printf("FALLO %s\n", #x), ++g_mal))
int main() {
    GetTempPathW(MAX_PATH, g_log); wcscat_s(g_log, L"rdr1coop_unidad.log"); DeleteFileW(g_log);
    Interpolador b; Muestra m; Estado e{}; e.modelo = 1; e.montura = e.arma = -1;
    OK(EstadoValido(e)); OK(!b.Leer(0, m));
    // reloj remoto cerca del desborde y 10 % de perdidas
    uint32_t rem = 0xFFFFFF00u, loc = 5000; float peor = 0;
    for (int i = 0; i < 200; ++i) {
        e.ms = rem + i * 50; e.pos = {i * 0.25f, 0, 0};
        if (i % 10 != 3) b.Push(e, loc + i * 50 + (i * 7 % 30));
        if (i > 10) { b.Leer(loc + i * 50 + 30, m); float esp = (i * 50 + 30 - 120) / 1000.f * 5; float d = fabsf(m.e.pos.x - esp); if (d > peor) peor = d; }
    }
    printf("      peor error de interpolacion %.3f m\n", peor); OK(peor < 0.3f); OK(fabsf(Len(m.vel) - 5) < 0.1f);
    Vec3 a = m.e.pos; b.Leer(loc + 60000, m); OK(m.e.pos.x - a.x < 3 && Len(m.vel) == 0);
    e.pos.x = NAN; OK(!EstadoValido(e)); e.pos.x = 0; e.modelo = -5; OK(!EstadoValido(e));
    OK(EnLineaDeTiro({0,0,0}, {1,0,0}, {10,0,0})); OK(EnLineaDeTiro({0,0,0}, {1,0,0}, {20,0,3})); OK(EnLineaDeTiro({0,0,0}, {1,0,0}, {-1,0,0}));
    OK(!EnLineaDeTiro({0,0,0}, {1,0,0}, {-10,0,0})); OK(!EnLineaDeTiro({0,0,0}, {1,0,0}, {10,0,6}));
    OK(fabsf(DifAngulo(359, 1) + 2) < 0.001f);
    OK(MinutosDe((13 << 15) | (45 << 20)) == 825); OK(!HoraDistinta((23 << 15) | (59 << 20), 0)); OK(HoraDistinta(12 << 15, 13 << 15));
    e.modelo = 1; e.nodos = MAX_NODO; e.gesto = GE_GOLPE; OK(EstadoValido(e)); e.nodos = MAX_NODO + 1; OK(!EstadoValido(e)); e.nodos = 0; e.gesto = GE_NUM; OK(!EstadoValido(e)); e.gesto = 0; e.paso = 9; OK(!EstadoValido(e)); e.paso = 0;
    OK(MarchaDePaso(3) == 4 && MarchaDePaso(4) == 3 && MarchaDePaso(0) == 0 && Marcha(5, false) == 4 && Marcha(8, false) == 3 && Marcha(12, true) == 3 && Marcha(8, true) == 4);
    OK(!gestos::Listo() && !gestos::Peleando(1) && !gestos::Poner(1, e));  // sin el juego delante no toca nada
    Gente g{}; g.n = 2; g.g[0].id = 1; g.g[1].id = 2; int bg = CAB_GENTE + 2 * (int)sizeof(GenteItem);
    OK(sizeof(Cabecera) + sizeof(Gente) <= 1200); OK(GenteValida(g, bg)); OK(!GenteValida(g, bg - 1)); g.n = 200; OK(!GenteValida(g, CAB_GENTE + 200 * (int)sizeof(GenteItem)));
    g.n = 2; g.g[1].pos.y = NAN; { int malos = 0; Gente h = g; OK(GenteValida(h, bg, &malos) && h.n == 1 && h.g[0].id == 1 && malos == 1); h = g; h.g[1].pos.y = 0; h.g[1].blanco = 9; OK(GenteValida(h, bg) && h.n == 1); h = g; h.g[0].modelo = -1; h.g[1].pos.y = 0; OK(GenteValida(h, bg) && h.n == 1 && h.g[0].id == 2); } g.g[1].pos.y = 0; OK(!GolpeValido({1, INFINITY, 0})); OK(!GolpeValido({1, -5, 0}));
    { Objetos l{}; l.n = 1; l.o[0].id = 1; strcpy_s(l.o[0].nombre, "gatling01x"); int bo = 1 + (int)sizeof(ObjetoItem);
      OK(sizeof(Cabecera) + sizeof(Objetos) <= 1200); OK(ObjetosValidos(l, bo)); OK(!ObjetosValidos(l, bo - 1)); l.o[0].nombre[2] = '/'; OK(!ObjetosValidos(l, bo)); memset(l.o[0].nombre, 'a', sizeof l.o[0].nombre); OK(!ObjetosValidos(l, bo)); strcpy_s(l.o[0].nombre, "x"); l.o[0].ori.y = NAN; OK(!ObjetosValidos(l, bo)); l.o[0].ori.y = 0; l.o[0].clase = O_NUM; OK(!ObjetosValidos(l, bo)); }
    { GenteItem q{}; q.id = 5; q.montura = q.arma = -1; q.vehiculo = 7; q.asiento = A_CABALLO; OK(DeGente(q, 5, {}, true).flags & F_MONTADO); q.asiento = 1; OK(!(DeGente(q, 5, {}, true).flags & F_MONTADO)); }
    OK(RumboA8(-90) == 192 && RumboA8(360) == 0 && RumboA8(359.9f) == 255); OK(DeGente(g.g[0], 5, {0, 0, 10}, true).mira.z == 1);
    { DeadEye q; float f[2] = {0.2f, 0.1f}; q.Poner(true, f); OK(f[0] == 0.98f && f[1] == 0.98f); f[1] = 0.3f; q.Poner(true, f); OK(f[1] == 0.98f); q.Poner(false, f); OK(f[0] == 0.2f && f[1] == 0.3f);
      float r[2] = {0, 5}; q.Poner(true, r); OK(r[0] == 0 && r[1] == 5); q.Poner(true, nullptr); q.Tick(true, 1000); OK(true); }
    { bool bien = !strcmp(NombrePersonaje(MODELO_SEGURO), "Marshal Johnson"); for (auto& x : PERSONAJES) { bien &= x.undead == SoloUndead(x.modelo); int n = 0; for (auto& y : PERSONAJES) n += y.modelo == x.modelo || !strcmp(x.nombre, y.nombre); bien &= n == 1; } OK(bien); }
    { Version a, b; OK(LeerVersion("v0.6.0", a) && LeerVersion("0.10.0", b) && a < b && !(b < a) && !(a < a)); OK(!LeerVersion("0.6", a) && !LeerVersion("nueva", a) && !LeerVersion("0.6.0-beta", a) && !LeerVersion("", a));
      OK(VersionDeJson("{\"url\":\"x\", \"tag_name\" : \"v1.2.3\",\"n\":1}", b) && b.Texto() == "1.2.3"); OK(!VersionDeJson("{\"tag_name\":null}", b) && !VersionDeJson("{\"tag_name\"", b));
      OK(RepoValido("ana/RDR1-Coop") && !RepoValido("ana") && !RepoValido("a/b/c") && !RepoValido("a/b?x") && !RepoValido("a/..") && !RepoValido("/b") && !RepoValido("a/")); }
    { OK(BuscarIdioma("de", 0) == 3 && BuscarIdioma("auto", MAKELANGID(LANG_SPANISH, 1)) == 0 && BuscarIdioma("auto", MAKELANGID(LANG_JAPANESE, 1)) == 1);
      g_idioma = 1; OK(F("{} de {} jugadores", 2, 4) == "2 of 4 players" && F("{} se ha ido", std::string("{}x")) == "{}x has left" && !strcmp(T("no existe"), "no existe")); g_idioma = 0; }
    // funcion con el mismo comienzo que LAUNCH_NEW_SCRIPT: devuelve args[1]
    const uint8_t cod[] = {0x40,0x53,0x48,0x83,0xEC,0x30,0x48,0x8B,0x41,0x10,0x48,0x8B,0x09,0x8B,0x40,0x08,0x89,0x01,0x48,0x83,0xC4,0x30,0x5B,0xC3};
    auto* f = (uint8_t*)VirtualAlloc(nullptr, 4096, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE); memcpy(f, cod, sizeof cod);
    uint8_t* z = nullptr; auto& p = sonda::g_puntos[0]; uint8_t malo[6]{};
    OK(!sonda::Enganchar(f, malo, 6, sonda::Detour<0>, z) && !memcmp(f, cod, sizeof cod));
    p.original = sonda::Enganchar(f, p.bytes, p.robados, sonda::Detour<0>, z); OK(p.original != nullptr);
    uint64_t r = 0, args[2] = {(uint64_t) "$/content/prueba", 42}; CtxNativa c{&r, 2, args};
    ((Handler)f)(&c); OK(r == 42); OK(sonda::Resultado(&c) == 42); c.ret = nullptr; OK(sonda::Resultado(&c) == 0); c.ret = &r; args[0] = 1; ((Handler)f)(&c); OK(r == 42);
    char t[2000]{}; if (FILE* g = _wfopen(g_log, L"rb")) { fread(t, 1, 1999, g); fclose(g); }
    OK(strstr(t, "script: $/content/prueba -> 42")); OK(strstr(t, "(sin texto)"));
    printf(g_mal ? "%d FALLOS\n" : "todo bien\n", g_mal); return g_mal;
}
