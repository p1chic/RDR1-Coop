// ScriptHookRDR.dll FALSO con un mundo de mentira, para probar el plugin sin el juego. No se instala nunca.
#include <windows.h>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>
#include "../src/natives.h"
#pragma comment(lib, "user32.lib")
#define X __declspec(dllexport)
using Main = void (*)();
struct A { bool vivo; int modelo, monta; float p[3], r, dest[3], v; bool enemigo, puede; int sustos; float vida = 100, max = 100; int bando = 0, atac = 0; bool inv = false; std::string nom; bool npc = false; DWORD mu = 0; int en = 0, as = 0, tira = 0; float ve = 0; };
static int g_montados, g_vestidos, g_zombis, g_melee;
// Gestos del jugador local, igual en todos los juegos falsos: recarga 7,7-8,5 s; salta 11-11,8; pelea 16,2-17,4 con dos golpes; arma guardada 18-19
static int g_nodosPuestos, g_nodoMal, g_recargas, g_guarda, g_saca, g_nodosDistintos;
static float Seg();
static Main g_main;
static A g_a[512];
static int g_mundo, g_heridas, g_hechas, g_matados, g_objetivos, g_ambiente = 1, g_puestaMal; static bool g_script; static std::string g_obj; static float g_minVida = 100;
#define NA 512
// Cadaveres (1000 + quien era), objetos puestos (1600 en adelante) y contadores de la sincronizacion de todo lo que hay
static int g_lazo, g_plantado;
static bool g_atado[NA]; static int g_carga[NA], g_atados, g_sueltas, g_cargados, g_yoAtado, g_atadoMax;
static bool g_noMonta[NA]; static int g_robos, g_vetos;
static bool g_cad[NA], g_obj16[100], g_pideObj; static std::string g_cadNom[NA]; static int g_nObj, g_objMax, g_dobles, g_cadaveres, g_creaF, g_borraF, g_creaMax, g_borraMax, g_gente, g_genteMax, g_sueltoN, g_jinete, g_pajaro, g_propio = -1, g_mio, g_sinCab;
extern "C" X int PruebaCadaver(int a) { return a > 0 && a < NA && g_cad[a] ? 1000 + a : 0; }
static void Recuento(float s) {
    g_creaMax = max(g_creaMax, g_creaF); g_borraMax = max(g_borraMax, g_borraF); g_creaF = g_borraF = 0;
    int gente = 0, jin = 0; bool suelto = false, pajaro = false, propio = false;
    for (int i = 2; i < NA; ++i) {
        A& a = g_a[i];
        if (!a.vivo) continue;
        if (a.vida > 0) a.mu = 0; else if (!a.mu) a.mu = GetTickCount();
        if (a.nom.rfind("coop_j", 0) == 0) {
            int n = 1;
            for (int k = 0; k < NA; ++k) n += k != i && ((g_a[k].vivo && g_a[k].nom == a.nom) || (g_cad[k] && g_cadNom[k] == a.nom));
            g_dobles = max(g_dobles, n);
            if (a.mu && GetTickCount() - a.mu > 2000) g_cad[i] = true, g_cadNom[i] = a.nom, a.vivo = false, ++g_cadaveres;  // como el juego: otro objeto
        }
        if (g_mundo == 2 && s > 20.8f && s < 22.3f && a.nom == "coop_j0") ++g_lazo, g_plantado += a.v <= 0;
        if (a.nom.rfind("coop_c", 0) == 0 && a.modelo == 930 && s > 15) suelto = true;
        if (a.nom.rfind("coop_g", 0) == 0) { ++gente; jin += a.modelo == 402 && a.monta && g_a[a.monta].modelo == 931; pajaro |= a.modelo == 960; }
        if (a.npc && a.modelo == 403) propio = true;
    }
    for (int i = 2; g_mundo == 2 && s > 11.5f && s < 13 && i < NA; ++i) if (g_a[i].vivo && g_a[i].modelo == 930 && !g_noMonta[i]) ++g_robos;  // con el jinete encima no se debe poder
    { static int paso; auto busca = [](int mod, const char* nom) { for (int i = 2; i < NA; ++i) if (g_a[i].vivo && g_a[i].vida > 0 && (mod ? g_a[i].modelo == mod : g_a[i].nom == nom)) return i; return 0; };
      // el anfitrion ata al 404 y lo lleva al hombro; el invitado ata al 405 y lo lleva; el 4 ata al anfitrion y el 6 lo intenta sin fuego amigo
      int q = g_mundo == 1 ? busca(404, "") : g_mundo == 2 || g_mundo == 7 ? busca(405, "") : 0;
      if (q && s > 5 && paso == 0) g_atado[q] = true, ++paso;
      if (q && s > 7 && paso == 1) g_carga[1] = q, ++paso;
      if (q && s > 9 && paso == 2) g_carga[1] = 0, ++paso;
      if (g_carga[1] && g_a[g_carga[1]].vivo) memcpy(g_a[g_carga[1]].p, g_a[1].p, 12);
      if ((g_mundo == 4 || g_mundo == 6) && s > 18 - (g_mundo == 6 ? 8 : 0) && paso == 0) if (int j = busca(0, "coop_j0")) g_atado[j] = true, ++paso;
      int n = 0; for (int i = 1; i < NA; ++i) { if (!g_a[i].vivo) g_atado[i] = false, g_carga[i] = 0; n += g_atado[i]; }
      g_atadoMax = max(g_atadoMax, n); g_yoAtado |= g_atado[1]; }
    g_gente = gente; g_genteMax = max(g_genteMax, gente); g_jinete += jin; g_sueltoN += suelto; g_pajaro += pajaro; g_propio = propio;
}
static int g_blips[64], g_marcas, g_maxMarcas, g_marcados, g_sentados, g_tiros; static int g_quietos, g_sueltos, g_reinicios, g_posturas; static int g_puntos, g_maxPuntos, g_movidos, g_historia, g_ocultado; static bool g_oculto; static float g_px[64]; static float g_marcaX, g_peorCarro; static bool g_marcaAnf;
extern "C" X WORD FakeMando = 0;  // lo lee el xinput1_4 falso
static void Cam(float* c, float* d);
static std::string g_mods; static std::string Modelos() { return g_mods; }
static float g_escala = 1; static int g_tiros2;
static uint64_t g_hash, g_args[32], g_ret;
static int g_n, g_hora = 12 << 15, g_clima = 1, g_undead, g_crash, g_creados, g_borrados, g_disparos, g_balazos, g_ilegales, g_hostil_ms, g_pedidos[2000];
static float g_radio, g_fase, g_w;
static DWORD g_t0;
static float F(int i) { float f; memcpy(&f, &g_args[i], 4); return f; }
static A* Ac(int i) { int h = (int)g_args[i]; return h > 0 && h < NA && g_a[h].vivo ? &g_a[h] : nullptr; }
// Como el ScriptHookRDR real: al volver escribe 24 bytes en cada vector, sea de entrada o de salida.
static void Vuelta(int i, float x, float y, float z) {
    float* o = (float*)g_args[i];
    float v[6] = {x, 0, y, 0, z, 0};
    memcpy(o, v, sizeof v);
}
static void Ret(float f) { g_ret = 0; memcpy(&g_ret, &f, 4); }
// ---- Dibujo y teclas: guion.txt con lineas "<ms> foto|tecla|ir|escribir <algo>" ----
extern "C" uint8_t g_listo;
uint8_t g_listo = 0;
struct D { char t; float x, y, w, h, tam; int r, g, b, a, al; std::string s; };
static std::vector<D> g_d, g_ant;
static int g_congela, g_bloqueo;
using Tec = void (*)(DWORD, WORD, BYTE, BOOL, BOOL, BOOL, BOOL);
static Tec g_tec;
extern "C" void RectReal(float x, float y, float w, float h, int r, int g, int b, int a, float) {
    if (!g_listo) ++g_congela;
    g_d.push_back({'R', x, y, w, h, 0, r, g, b, a, 0, ""});
}
X void drawText(float x, float y, const char* t, int r, int g, int b, int a, int, float tam, int al) {
    if (!g_listo) ++g_congela;
    g_d.push_back({'T', x, y, 0, 0, tam, r, g, b, a, al, t});
}
X int registerSprite(unsigned w, unsigned h, const void* d) {
    static int id; if (!g_listo) ++g_congela;
    char n[40]; sprintf(n, "sprite_%d_%u_%u.rgba", ++id, w, h); if (FILE* f = fopen(n, "wb")) { fwrite(d, 4, w * h, f); fclose(f); }
    return id;
}
X void drawSprite(float x, float y, float w, float h, int id, float, int r, int g, int b, int a) {
    if (!g_listo) ++g_congela;
    g_d.push_back({'S', x, y, w, h, 0, r, g, b, a, id, ""});
}
static float g_mun = 60; static DWORD g_tira;
static void Accion(const std::string& q, int i);
X void keyboardHandlerRegister(Tec t) { g_tec = t; }
static void Pulsa(DWORD vk) { if (g_tec) g_tec(vk, 1, (BYTE)MapVirtualKeyA(vk, 0), 0, 0, 0, 0), g_tec(vk, 1, (BYTE)MapVirtualKeyA(vk, 0), 0, 0, 1, 1); }
struct G { DWORD ms; std::string q, v; };
static void Guion() {
    static std::vector<G> g; static size_t i; static bool leido; static DWORD ult; static int bajadas;
    if (!leido) {
        leido = true;
        if (FILE* f = fopen("guion.txt", "r")) {
            char l[200], q[20], v[160]; unsigned ms;
            while (fgets(l, 200, f)) { v[0] = 0; if (sscanf(l, "%u %19s %159[^\r\n]", &ms, q, v) >= 2) g.push_back({ms, q, v}); }
            fclose(f);
        }
    }
    DWORD t = GetTickCount() - g_t0;
    if (i >= g.size() || t < g[i].ms || t - ult < 60) return;
    ult = t;
    G& a = g[i];
    if (a.q == "foto") {
        if (FILE* f = fopen((a.v + ".txt").c_str(), "w")) {
            for (auto& d : g_ant) fprintf(f, "%c|%f|%f|%f|%f|%f|%d|%d|%d|%d|%d|%s\n", d.t, d.x, d.y, d.w, d.h, d.tam, d.r, d.g, d.b, d.a, d.al, d.s.c_str());
            fclose(f);
        }
    } else if (a.q == "tecla") Pulsa(a.v == "F7" ? VK_F7 : a.v == "ATRAS" ? VK_BACK : a.v == "DER" ? VK_RIGHT : a.v == "IZQ" ? VK_LEFT : VK_RETURN);
    else if (a.q == "tiro" || a.q == "herir" || a.q == "matar" || a.q == "ajeno" || a.q == "recarga") Accion(a.q, atoi(a.v.c_str()));
    else if (a.q == "raton" || a.q == "clic" || a.q == "clicder" || a.q == "rueda") {
        static LPARAM donde; HWND h = nullptr; DWORD pid = 0;
        while ((h = FindWindowExA(nullptr, h, nullptr, "Red Dead Redemption")) != nullptr) { GetWindowThreadProcessId(h, &pid); if (pid == GetCurrentProcessId()) break; }
        float x = 0, y = 0; if (a.q == "raton" && sscanf(a.v.c_str(), "%f %f", &x, &y) == 2) donde = MAKELPARAM((int)(x * 1280), (int)(y * 720));
        PostMessageW(h, a.q == "raton" ? WM_MOUSEMOVE : a.q == "clic" ? WM_LBUTTONDOWN : a.q == "clicder" ? WM_RBUTTONDOWN : WM_MOUSEWHEEL, a.q == "rueda" ? MAKEWPARAM(0, atoi(a.v.c_str())) : 0, donde);
    } else if (a.q == "mando") FakeMando = (WORD)strtol(a.v.c_str(), nullptr, 16);
    else if (a.q == "escribir") {
        for (char c : a.v) Pulsa(VkKeyScanA(c) & 0xFF);
        Pulsa(VK_RETURN);
    } else if (a.q == "ir") {  // baja hasta la fila marcada con ese texto y la elige
        std::string sel;
        for (size_t k = 0; k + 1 < g_ant.size(); ++k) if (g_ant[k].t == 'R' && g_ant[k].h > 0.04f && g_ant[k].h < 0.043f && g_ant[k].r == 158) sel = g_ant[k + 1].s;
        if (sel.rfind(a.v, 0) != 0) {
            if (++bajadas > 40) { if (FILE* f = fopen("guion_mal.txt", "a")) { fprintf(f, "no encuentro: %s\n", a.v.c_str()); fclose(f); } bajadas = 0; ++i; }
            else Pulsa(VK_DOWN);
            return;
        }
        bajadas = 0;
        Pulsa(VK_RETURN);
    }
    ++i;
}
extern "C" X void FakeRun(int crash, int undead, float radio, float fase, int hora) {
    g_crash = crash; g_undead = undead; g_radio = radio; g_fase = fase; g_hora = hora << 15;
    g_a[1] = {true, 0, 0, {radio, 5, 0}}; g_t0 = GetTickCount();
    char m[8]{}; GetEnvironmentVariableA("MUNDO", m, 8); g_mundo = atoi(m);
    // 1 = anfitrion con 4 bandidos, un vecino y un bandido solo lejos; 2 = invitado con un vecino igual y un enemigo propio
    auto pon = [](int i, int mod, float x, float z, int bando, bool en) { A& a = g_a[i]; a = A{}; a.vivo = a.npc = true; a.modelo = mod; a.p[0] = x; a.p[1] = 5; a.p[2] = z; a.bando = bando; a.enemigo = en; };
    if (g_mundo == 1) { for (int i = 0; i < 4; ++i) pon(100 + i, 300 + i % 2, -5.f + 3 * i, 4, 7, true); pon(104, 400, 3, -3, 3, false);
        pon(110, 1100, -8, 8, 3, false); pon(111, 900, -8, 11, 3, false); pon(112, 401, -8, 8, 3, false); g_a[111].tira = 110; g_a[112].en = 110; }
    if (g_mundo == 1) {  // un caballo suelto, un ciervo, un pajaro, uno a caballo y muchos animales mas: todo tiene que llegar
        pon(113, 932, 6, 9, 3, false); pon(114, 950, 9, 9, 3, false); pon(115, 402, 12, 9, 3, false); pon(116, 931, 12, 9, 3, false); pon(117, 960, 5, 12, 3, false); pon(118, -1, 5, 6, 3, false); pon(119, 404, 7, 4, 3, false); pon(120, 405, 9, 4, 3, false); g_a[115].monta = 116;
        for (int i = 0; i < 60; ++i) pon(130 + i, 951, 40 * cosf(i * .1f), 40 * sinf(i * .1f), 3, false);
    }
    if (g_mundo == 2) pon(102, 403, -4, -4, 3, false);
    if (g_mundo == 2) { pon(100, 400, 3.5f, -3, 3, false); pon(101, 310, 6, 6, 7, true); }
    g_main();
}
static void Accion(const std::string& q, int i) {
    if (q == "recarga") { g_mun -= 6; return; }
    if (q != "ajeno") --g_mun, g_tira = GetTickCount();
    if (q == "tiro") return;
    g_a[i].vida -= q == "herir" ? 20 : 9999; g_a[i].atac = q == "ajeno" ? 101 : 1;
}
static int Cuenta(int q) {
    int n = 0;
    for (int i = 2; i < NA; ++i) { A& a = g_a[i]; if (!a.vivo) continue; bool m = a.vida <= 0; n += q == 0 ? !m && a.bando == 7 : q == 1 ? m : a.modelo == 400; }
    return n;
}
static void Cam(float* c, float* d) {
    d[0] = -sinf(g_w); d[1] = 0; d[2] = cosf(g_w);
    for (int k = 0; k < 3; ++k) c[k] = g_a[1].p[k] - d[k] * 5;
    c[1] += 2.2f;
}
// Carros: el del anfitrion anda; quien va sentado o tira va con el. El jugador 2 se sube a la copia de 16 a 20 s
static void Carros(float s, float dt) {
    if (!g_mundo) return;
    if (g_mundo == 1) g_a[110].p[0] += 1.5f * dt, g_a[110].r = fmodf(s * 7, 360.f);
    int sent = 0, tiran = 0;
    for (int i = 1; i < NA; ++i) {
        A& a = g_a[i];
        if (!a.vivo) continue;
        if (g_mundo == 2 && a.modelo == 1100) {
            if (s > 16 && s < 20) g_a[1].en = i, g_a[1].as = 1;
            static float px; static DWORD pt; DWORD t = GetTickCount();
            if (pt && t - pt < 60) g_peorCarro = max(g_peorCarro, fabsf(a.p[0] - px));
            px = a.p[0]; pt = t;
        }
        int v = a.en ? a.en : a.tira;
        if (!v) continue;
        if (!g_a[v].vivo || (i == 1 && s >= 20)) { a.en = a.tira = 0; continue; }
        memcpy(a.p, g_a[v].p, 12); a.v = 0;
        if (a.en) ++sent; else ++tiran;
    }
    g_sentados = max(g_sentados, sent); g_tiros = max(g_tiros, tiran);
}
// Puntos del mapa que "ya tiene" el juego: 1 = el anfitrion, con quien da una mision; 2 = el invitado, con otro suyo
struct PuntoFalso { int blip, icono, actor; float p[3]; };
extern "C" X int PruebaMapa(PuntoFalso* o, int) {
    if (g_mundo == 1) { o[0] = {61, 304, 0, {500, 5, 600}}; return 1; }
    if (g_mundo == 2) { o[0] = {60, 305, 0, {-300, 5, 20}}; return 1; }
    return 0;
}
static int g_sonido = 2, g_sonidoPuesto;  // el pueblo del anfitrion (mundo 1) esta atacado; el del invitado, a salvo
extern "C" X int PruebaSonido() { static bool y; if (!y) y = true, g_sonido = g_mundo == 1 ? 1 : 2; return g_sonido; }
static float Seg() { return (GetTickCount() - g_t0) / 1000.f; }
extern "C" X int PruebaGesto(int que, int actor, uint32_t* ids, int n) {
    float s = Seg(); static uint32_t ult;
    if (que == 0) { const uint32_t v[] = {0x11, 0x22, s > 11 && s < 11.8f ? 0x33u : s > 16.2f && s < 16.8f ? 0x44u : s > 16.8f && s < 17.4f ? 0x55u : 0x66u}; memcpy(ids, v, sizeof v); return actor == 1 && n >= 3 ? 3 : 0; }
    if (que == 1) { if (actor < 2 || !g_a[actor].vivo || n != 3 || ids[0] != 0x11 || ids[1] != 0x22 || ids[2] < 0x33 || ids[2] > 0x55) ++g_nodoMal; else { ++g_nodosPuestos; g_nodosDistintos += ids[2] != ult; ult = ids[2]; } return 1; }
    if (que == 2) { if (actor > 1) ++g_recargas; else ++g_nodoMal; return 1; }
    return que == 3 && actor == 1 && s > 16.2f && s < 17.4f;
}
X int worldGetAllActors(int* o, int max) { int n = 0; for (int i = 1; i < NA && n < max; ++i) if (g_a[i].vivo) o[n++] = i; return n; }
// Lo que pasa solo en el mundo falso: el jugador 2 dispara a copias y los bandidos del anfitrion a los companeros
static void Vida(float s) {
    static DWORD ult; DWORD t = GetTickCount();
    if (!g_mundo || g_mundo == 7 || t - ult < 400) return;
    ult = t;
    g_minVida = min(g_minVida, g_a[1].vida);
    // 3 = anfitrion y 4 = invitado que se disparan; 5 y 6 igual, pero con el fuego amigo quitado
    if (g_mundo >= 3) {
        bool anf = g_mundo & 1;
        for (int i = 2; i < NA; ++i) {
            A& a = g_a[i];
            if (!a.vivo || a.inv || a.nom.rfind("coop_j", 0) != 0) continue;
            if (!anf && s > 8 && s < 8.9f) a.vida -= 25 * g_escala, a.atac = 1, ++g_tiros2;
            if (anf && s > 14 && s < 17) a.vida -= 25 * g_escala, a.atac = 1, ++g_tiros2;
            if (s > 10 && s < 11) a.vida -= 40, a.atac = i;                              // bala de otro companero: no cuenta
            if (!anf && s > 11.5f && s < 12) g_a[1].vida -= 30 * g_escala, g_a[1].atac = i;  // y si me da a mi, se deshace
        }
        return;
    }
    for (int i = 2; i < NA; ++i) {
        A& a = g_a[i];
        if (!a.vivo || a.vida <= 0) continue;
        if (g_mundo == 2 && s > 10 && s < 13 && a.nom.rfind("coop_g", 0) == 0 && a.modelo == 300) { a.vida -= 25; a.atac = 1; ++g_hechas; break; }
        if (g_mundo == 1 && s > 14 && s < 19 && a.nom.rfind("coop_j", 0) == 0 && !a.inv) { a.vida -= 15; a.atac = 101; ++g_hechas; }
        if (g_mundo == 1 && s > 9 && s < 10 && i == 101) { a.vida -= 10; a.atac = 2; }  // bala del cuerpo del companero: no debe contar
    }
}
extern "C" X bool FakeRegistered() { return g_main != nullptr; }
extern "C" X void FakeInfo(char* o, int n) { snprintf(o, n, "creados=%d borrados=%d disparos=%d balazos=%d ilegales=%d hostil_ms=%d congela=%d bloqueo=%d hora=%d clima=%d | hostiles=%d muertos=%d vecinos=%d vida=%.0f minvida=%.0f hechas=%d ambiente=%d objetivos=%d obj=%s mal=%d | marcas=%d max=%d x=%.0f marcados=%d sentados=%d tiros=%d salto=%.2f | escala=%.0f tiros2=%d puntos=%d/%d movidos=%d historia=%d oculto=%d/%d reinicios=%d posturas=%d quietos=%d/%d montados=%d vestidos=%d zombis=%d melee=%d gestos=%d/%d mal=%d recargas=%d guarda=%d saca=%d sonido=%d/%d | dobles=%d cadaveres=%d gente=%d/%d crea=%d borra=%d suelto=%d jinete=%d pajaro=%d propio=%d objetos=%d/%d caballo_anf=%d robos=%d vetos=%d ata=%d/%d desata=%d carga=%d yoatado=%d plantado=%d/%d | modelos=%s", g_creados, g_borrados, g_disparos, g_balazos, g_ilegales, g_hostil_ms, g_congela, g_bloqueo, (g_hora >> 15) & 31, g_clima, Cuenta(0), Cuenta(1), Cuenta(2), g_a[1].vida, g_minVida, g_hechas, g_ambiente, g_objetivos, g_obj.c_str(), g_puestaMal, g_marcas, g_maxMarcas, g_marcaX, g_marcados, g_sentados, g_tiros, g_peorCarro, g_escala, g_tiros2, g_puntos, g_maxPuntos, g_movidos, g_historia, g_ocultado > 0, g_oculto, g_reinicios, g_posturas, g_quietos, g_sueltos, g_montados, g_vestidos, g_zombis, g_melee, g_nodosPuestos, g_nodosDistintos, g_nodoMal, g_recargas, g_guarda, g_saca, g_sonido, g_sonidoPuesto, g_dobles, g_cadaveres, g_gente, g_genteMax, g_creaMax, g_borraMax, g_sueltoN, g_jinete, g_pajaro, g_propio, [] { int n = 0; for (bool b : g_obj16) n += b; return n; }(), g_nObj, (int)g_a[113].vivo, g_robos, g_vetos, g_atados, g_atadoMax, g_sueltas, g_cargados, g_yoAtado, g_plantado, g_lazo, Modelos().c_str()); }
X void scriptRegister(HMODULE, Main m) { g_main = m; }
X void scriptWait(DWORD) {
    Sleep(8);
    if (GetTickCount() - g_t0 > 700) g_listo = 1;
    g_ant.swap(g_d); g_d.clear();
    Guion();
    static DWORD u = GetTickCount();
    DWORD t = GetTickCount();
    float dt = (t - u) / 1000.f; u = t;
    float s = (t - g_t0) / 1000.f;  // el jugador da vueltas, se para 3 s y sigue
    float av = s < 6 ? s : s < 9 ? 6 : s - 3, w = g_fase + av * 4.f / g_radio;
    g_w = w;
    if (g_mundo == 7 && s > 12 && s < 16) g_a[1].p[0] = 300;  // se aleja y vuelve
    else
    g_a[1].p[0] = g_radio * cosf(w); g_a[1].p[2] = g_radio * sinf(w); g_a[1].r = fmodf(w * 57.3f, 360.f);
    Recuento(s);
    Vida(s);
    Carros(s, dt);
    if (g_mundo == 1) {
        g_script = s > 6 && s < 20;
        static int paso; static uint64_t r;
        auto llama = [](int q, const char* t) { auto f = (void (*)(int, const char*, uint64_t*))GetProcAddress(GetModuleHandleA("RDR1Coop.asi"), "PruebaSonda"); if (f) f(q, t, &r); };
        if (s > 6 && paso == 0) llama(0, "$/content/dlc/zombiepack/missions/zombie01/zombie01"), ++paso;
        if (s > 7 && paso == 1) llama(3, "Zombie01_obj01"), ++paso;
        static float punto[3] = {50, 5, 60};
        if (s > 8 && paso == 2) g_marcaAnf = true, llama(7, (const char*)punto), ++paso;
        static bool z; if (s > 5 && !z) z = true, llama(9, "");  // un guion convierte en zombi al 103
        if (s > 11 && paso == 3) punto[0] = 70, llama(8, (const char*)punto), ++paso;
        if (s > 17) g_marcaAnf = false;
        static bool ob; if (s > 3 && !ob) {
            ob = true; auto f = (void (*)(int, const char*, const char*, float*, int))GetProcAddress(GetModuleHandleA("RDR1Coop.asi"), "PruebaObjeto");
            float p[6] = {10, 5, 10, 0, 90, 0}, q[6] = {12, 5, 10, 0, 90, 0}, l[6] = {900, 5, 10, 0, 90, 0};
            if (f) f(12, "gat", "$/content/gringo/gatling_gringo", p, 1500), f(10, "caja", "$/tune/props/caja01x", q, 1501), f(10, "lejos", "$/tune/props/lejos01x", l, 1502), f(10, "coop_o9", "$/tune/props/nuestro01x", q, 1503);
        }
    }
    for (int i = 2; i < NA; ++i) if (g_a[i].vivo && !g_a[i].npc && g_a[i].bando != 7) {  // nacen enemigos y a los 8 s el jugador vuelve a asustarlos
        if (g_a[i].enemigo) g_hostil_ms += (int)(dt * 1000);
        if (s > 8 && !g_a[i].sustos) g_a[i].sustos = 1, g_a[i].enemigo = true;
    }
    for (int i = 2; i < NA; ++i) if (g_a[i].vivo && g_a[i].v > 0) {
        float d[3], l = 0;
        for (int k = 0; k < 3; ++k) d[k] = g_a[i].dest[k] - g_a[i].p[k], l += d[k] * d[k];
        l = sqrtf(l);
        float a = (g_a[i].ve > 0 ? g_a[i].ve : g_a[i].v) * dt;
        if (l > 0.01f) for (int k = 0; k < 3; ++k) g_a[i].p[k] += d[k] * (a < l ? a / l : 1);
    }
}
X void nativeInit(uint64_t h) { g_hash = h; g_n = 0; }
X void nativePush64(uint64_t v) { g_args[g_n++] = v; }
X uint64_t* nativeCall() {
    if (g_crash) *(volatile int*)0 = 1;
    g_ret = 0;
    A* a = g_n ? Ac(0) : nullptr;
    static const float marcha[] = {0, 1.8f, 3.2f, 8.f, 5.2f, 0, 3.2f, 3.2f};  // 3 esprinta y 4 corre
    switch (g_hash) {
        case N::GET_PLAYER_ACTOR: g_ret = 1; break;
        case N::IS_ACTOR_VALID: g_ret = a != nullptr; break;
        case N::IS_ACTOR_ALIVE: g_ret = a && a->vida > 0; break;
        case N::GET_ACTOR_MAX_HEALTH: Ret(a ? a->max : 0); break;
        case N::SET_ACTOR_MAX_HEALTH: if (a) a->max = F(1); break;
        case N::SET_ACTOR_HEALTH: if (a) { if (F(1) > a->max) ++g_puestaMal; a->vida = min(F(1), a->max); } break;
        case N::KILL_ACTOR: case N::KILL_ACTOR_WITH_KILLER: if (a) a->vida = 0, ++g_matados; break;
        case N::SET_ACTOR_INVULNERABILITY: if (a) a->inv = g_args[1] != 0; break;
        case N::TURN_ACTOR_INTO_ZOMBIE: if (a && (int)g_args[1] == 1241 && a->modelo == 301) ++g_zombis; else ++g_puestaMal; break;
        case N::TASK_MELEE_ATTACK: if (a && Ac(1)) ++g_melee; else ++g_puestaMal; break;
        case N::IS_AI_ACTOR_IN_COMBAT: g_ret = a && a->npc && a->enemigo && g_args[0] != 102; break;  // el 102 no pelea: sin punto rojo
        case N::GET_MOUNT: { float s = (GetTickCount() - g_t0) / 1000.f;  // el anfitrion va a caballo de 10 a 14 s
            if (g_args[0] == 1 && g_mundo == 1 && s > 10 && s < 14) { A& c = g_a[127]; c.vivo = c.npc = true; c.modelo = 930; memcpy(c.p, g_a[1].p, 12); c.r = g_a[1].r; g_ret = 127; }
            else if (g_args[0] == 1 && g_mundo == 2 && s > 19 && s < 23) { if (!g_mio) for (int i = 2; i < NA; ++i) if (g_a[i].vivo && g_a[i].modelo == 932) g_mio = i; if (g_mio && g_a[g_mio].vivo) g_ret = g_mio, memcpy(g_a[g_mio].p, g_a[1].p, 12); }  // se sube al caballo del mundo
            else if (g_args[0] != 1 && a) g_ret = a->monta;
            break; }
        case N::IS_ACTOR_HORSE: g_ret = a && a->modelo >= 930 && a->modelo <= 932; break;
        case N::GET_ACTORS_HORSE: case N::GET_MOST_RECENT_MOUNT: g_ret = g_args[0] == 1 && g_mundo == 1 && g_a[127].vivo ? 127 : 0; break;
        case N::IS_ACTOR_HOGTIED: case N::IS_ACTOR_IN_HOGTIE: g_ret = a && g_atado[g_args[0]]; break;
        case N::HOGTIE_ACTOR: if (a) g_atado[g_args[0]] = true, ++g_atados; else ++g_puestaMal; break;
        case N::FREE_FROM_HOGTIE: if (a) { g_atado[g_args[0]] = false, ++g_sueltas; for (int& c : g_carga) if (c == (int)g_args[0]) c = 0; } else ++g_puestaMal; break;
        case N::ATTACH_HOGTIE_ACTOR_TO_ACTOR: if (a && Ac(1) && g_atado[g_args[0]] && !g_carga[g_args[1]]) g_carga[g_args[1]] = (int)g_args[0], ++g_cargados; else ++g_puestaMal; break;
        case N::GET_ATTACHED_HOGTIE_VICTIM: g_ret = a ? g_carga[g_args[0]] : 0; break;
        case N::SET_ALLOW_RIDE_BY_PLAYER: if (a && a->modelo >= 930 && a->modelo <= 932) g_noMonta[g_args[0]] = !g_args[1], g_vetos += !g_args[1]; else ++g_puestaMal; break;
        case N::IS_ACTOR_FLYING: g_ret = a && a->modelo == 960; break;
        case N::IS_ACTOR_DRAFTED: g_ret = a && a->tira; break;
        case N::IS_ACTOR_VEHICLE: g_ret = a && a->modelo == 1100; break;
        case N::IS_OBJECT_VALID: { int o = (int)g_args[0]; g_ret = o == 1500 || o == 1501 ? Seg() < 9 : o == 1502 || o == 1503 ? 1 : o >= 1600 && o < 1700 ? g_obj16[o - 1600] : o >= 1000 && o < 1000 + NA ? g_cad[o - 1000] : a != nullptr; break; }
        case N::GET_OBJECT_POSITION: { float o = (float)g_args[0]; Vuelta(1, o == 1501 ? 12.f : 0, 5, 10); g_ret = 1; break; }
        case N::GET_ASSET_ID: { const char* n = (const char*)g_args[0]; if (g_args[1] != (strstr(n, "gringo") ? 1u : 0u)) ++g_puestaMal; g_ret = strstr(n, "caja") ? 0x1234 : 0x9234; break; }
        case N::STREAMING_REQUEST_PROP: case N::STREAMING_REQUEST_GRINGO: g_pideObj = true; break;
        case N::STREAMING_IS_PROP_LOADED: case N::STREAMING_IS_GRINGO_LOADED: g_ret = g_pideObj; break;
        case N::CREATE_PROP_IN_LAYOUT_BY_ID: case N::CREATE_GRINGO_IN_LAYOUT_BY_ID: if (g_nObj < 100 && F(4) == 10 && g_args[2] == (g_hash == N::CREATE_PROP_IN_LAYOUT_BY_ID ? 0x1234u : 0x9234u)) { g_obj16[g_nObj] = true; g_ret = 1600 + g_nObj++; } else ++g_puestaMal; break;
        case N::ACTOR_MOUNT_ACTOR: if (a && Ac(1) && Ac(1)->modelo >= 930 && Ac(1)->modelo <= 932) a->monta = (int)g_args[1], ++g_montados; else ++g_puestaMal; break;
        case N::ACTOR_DISMOUNT_NOW: if (a) a->monta = 0; break;
        case N::IS_ACTOR_RAGDOLL: { float s = (GetTickCount() - g_t0) / 1000.f; g_ret = g_args[0] == 1 && g_mundo == 2 && s > 9 && s < 10.5f; break; }  // el invitado se cae de 9 a 10,5 s
        case N::SWITCH_ACTOR_ENUM_VARIATION: if (!a || (int)g_args[1] < 0 || (int)g_args[1] >= 2) ++g_puestaMal; else ++g_vestidos; break;
        case N::GET_LAST_HIT_TIME: {  // solo cambia cuando le quitan vida, no cuando se la reponen
            static float antes[NA], cuando[NA];
            if (!a) break;
            int i = (int)(a - g_a);
            if (a->vida < antes[i]) cuando[i] += 1;
            antes[i] = a->vida;
            Ret(cuando[i]);
            break; }
        case N::GET_LAST_ATTACKER: g_ret = a ? a->atac : 0; break;
        case N::GET_ACTOR_FACTION: g_ret = a ? a->bando : 0; break;
        case N::SET_ACTOR_FACTION: if (a) a->bando = (int)g_args[1]; break;
        case N::IS_SCRIPT_VALID: g_ret = g_script; break;
        case N::ENABLE_AMBIENT_SPAWNING: g_ambiente = (int)g_args[0]; break;
        case N::PRINT_OBJECTIVE_B: ++g_objetivos; g_obj = (const char*)g_args[0]; if (g_n != 8) ++g_puestaMal; break;
        case N::GET_ACTOR_HEALTH: Ret(a ? a->vida : 0); break;
        case N::GET_POSITION: Vuelta(1, a ? a->p[0] : 0, a ? a->p[1] : 0, a ? a->p[2] : 0); break;
        case N::GET_HEADING: Ret(a ? a->r : 0); break;
        case N::GET_ACTOR_ENUM_VARIATION_COUNT: g_ret = g_args[0] == 551 ? 0 : 2; break;
        case N::GET_CURRENT_ACTOR_ENUM_VARIATION: g_ret = 1; break;
        case N::SWITCH_PLAYER_TO_ENUM: if (g_bloqueo || (int)g_args[1] < 0) ++g_puestaMal; g_a[1].modelo = (int)g_args[0]; g_a[1].max = 40; g_a[1].vida = 40; if (FILE* f = fopen("modelos.txt", "a")) { fprintf(f, "%d:%d ", (int)g_args[0], (int)g_args[1]); fclose(f); } break;
        case N::ACTOR_GET_WEAPON_AMMO: Ret(g_mun); break;
        case N::GET_ACTOR_ENUM: g_ret = a ? a->modelo : -1; break;
        case N::GET_WEAPON_IN_HAND: g_ret = g_args[0] == 1 && Seg() > 18 && Seg() < 19 ? -1 : g_args[0] == 1 && g_mundo == 1 && Seg() > 20 && Seg() < 23 ? 21 : 5; break;
        case N::IS_ACTOR_THROWING: case N::IS_PLAYER_WEAPON_ZOOMED: g_ret = g_args[0] <= 1 && g_mundo == 1 && Seg() > 20 && Seg() < 23; break;  // gira el lazo andando
        case N::AUDIO_SET_CURRENT_AREA_IS_UNDER_ZOMBIE_ATTACK: g_sonido = (g_sonido & 2) | (g_args[0] != 0); ++g_sonidoPuesto; break;
        case N::AUDIO_SHUT_OFF_WALLA: g_sonido &= 1; ++g_sonidoPuesto; break;
        case N::AUDIO_TURN_ON_WALLA: g_sonido |= 2; ++g_sonidoPuesto; break;
        case N::ACTOR_HOLSTER_WEAPON: if (a && g_args[0] != 1) ++g_guarda; else ++g_puestaMal; break;
        case N::ACTOR_DRAW_WEAPON: if (a && g_args[0] != 1 && g_args[1] == 5) ++g_saca; else ++g_puestaMal; break;
        case N::GET_ACTOR_GAIT_TYPE: g_ret = 2; break;
        case N::IS_ACTOR_RELOADING: g_ret = g_args[0] == 1 && Seg() > 7.7f && Seg() < 8.5f; break;
        case N::IS_ACTOR_JUMPING: g_ret = g_args[0] == 1 && Seg() > 11 && Seg() < 11.8f; break;
        case N::IS_ACTOR_CROUCHING: { DWORD s = GetTickCount() - g_t0; g_ret = s > 9500 && s < 10500; break; }
        case N::IS_ACTOR_SHOOTING: { DWORD s = GetTickCount() - g_t0; g_ret = (s > 7000 && s < 7600) || GetTickCount() - g_tira < 100; break; }
        case N::FIND_NAMED_LAYOUT: case N::CREATE_LAYOUT: case N::IS_LAYOUTREF_VALID: g_ret = 9; break;
        case N::STREAMING_REQUEST_ACTOR: if (!g_pedidos[(int)g_args[0]]) g_pedidos[(int)g_args[0]] = (int)GetTickCount(); break;
        case N::IS_ACTORENUM_INSTALLED: g_ret = g_args[0] != 608; break;
        case N::SET_FACTION_TO_FACTION_DAMAGE_SCALE_FACTOR: if (g_args[0] == g_args[1]) g_escala = F(2); break;
        case N::STREAMING_IS_ACTOR_LOADED: g_ret = g_args[0] != 700 && g_pedidos[(int)g_args[0]] && (int)GetTickCount() - g_pedidos[(int)g_args[0]] > 80; break;
        case N::CREATE_ACTOR_VARIATION_IN_LAYOUT: if ((int)g_args[3] < 0) ++g_puestaMal;
            for (int i = 2; i < NA; i = i == 99 ? 200 : i + 1) if (!g_a[i].vivo && !g_cad[i]) {
                g_a[i] = A{}; g_a[i].vivo = true; g_a[i].modelo = (int)g_args[2]; g_a[i].nom = (const char*)g_args[1]; memcpy(g_a[i].p, &g_args[4], 8); g_a[i].p[2] = F(5); g_a[i].enemigo = g_a[i].puede = true;
                if (g_a[i].nom.rfind("coop_j", 0) == 0) g_mods += std::to_string(g_a[i].modelo) + ",";
                g_ret = i; ++g_creados; g_creaF += g_a[i].nom.rfind("coop_g", 0) == 0; break;
            }
            break;
        case N::DESTROY_ACTOR: case N::DESTROY_OBJECT: { int o = (int)g_args[0]; if (o >= 1600 && o < 1700) g_obj16[o - 1600] = false; else if (o >= 1000 && o < 1000 + NA) g_cad[o - 1000] = false; else if (a) a->vivo = false, ++g_borrados, g_borraF += a->nom.rfind("coop_g", 0) == 0; break; }
        case N::TELEPORT_ACTOR_WITH_HEADING: if (a) memcpy(a->p, &g_args[1], 8), a->p[2] = F(2), a->r = F(3), a->v = 0, g_reinicios += a->modelo != 1100; break;  // con o sin indicador, reinicia la animacion (0xCF01F0)
        case N::TASK_OVERRIDE_SET_MOVESPEED_ABSOLUTE: if (a && a->v > 0) a->ve = F(1); break;
        case N::TASK_OVERRIDE_CLEAR_MOVETYPE: if (a) a->ve = 0; break;
        case N::SET_ACTOR_MAX_SPEED_ABSOLUTE: if ((int)g_args[0] == 112 || F(1) > 1) ++g_puestaMal; else ++g_quietos; break;
        case N::CLEAR_ACTOR_MAX_SPEED: ++g_sueltos; break;
        case N::TASK_OVERRIDE_SET_POSTURE: ++g_posturas; break;
        case N::SET_ACTOR_HEADING: if (a) a->r = F(1); break;
        case N::TASK_GO_TO_COORD: if (a) memcpy(a->dest, (void*)g_args[1], 12), a->v = marcha[(int)g_args[2]], Vuelta(1, a->dest[0], a->dest[1], a->dest[2]); break;
        case N::TASK_STAND_STILL: if (a) a->v = 0; break;
        case N::TASK_SHOOT_AT_COORD: { float d[3]; memcpy(d, (void*)g_args[1], 12); Vuelta(1, d[0], d[1], d[2]); ++g_disparos;
            if (a && !a->puede) ++g_ilegales;
            if (a) {  // la bala pasa a menos de 1 m del jugador?
                float vx = d[0] - a->p[0], vz = d[2] - a->p[2], jx = g_a[1].p[0] - a->p[0], jz = g_a[1].p[2] - a->p[2];
                float l = sqrtf(vx * vx + vz * vz) + 0.001f, t = (jx * vx + jz * vz) / l;
                if (t > -0.5f && fabsf(jx * vz - jz * vx) / l < 1) ++g_balazos;
            }
            break; }
        case N::AI_IS_HOSTILE_OR_ENEMY: g_ret = a && a->enemigo; break;
        case N::MEMORY_CONSIDER_AS: if (a && g_args[1] == 1 && g_args[2] == 1) a->enemigo = false; break;
        case N::MEMORY_ALLOW_SHOOTING: if (a) a->puede = g_args[1] != 0; break;
        case N::IS_ACTOR_DRAFT_VEHICLE: g_ret = a && a->modelo == 1100; break;
        case N::IS_ACTOR_ANIMAL: g_ret = a && (a->modelo >= 900 && a->modelo <= 1100); break;
        case N::GET_NUM_DRAFT_POSITIONS: g_ret = a && a->modelo == 1100 ? 2 : 0; break;
        case N::GET_NUM_DRAFTED_ACTORS: for (auto& q : g_a) g_ret += q.vivo && q.tira == (int)g_args[0]; break;
        case N::GET_DRAFT_ACTOR: if (!g_args[0]) for (int i = 1; i < NA; ++i) if (g_a[i].vivo && g_a[i].tira == (int)g_args[1]) g_ret = i; break;
        case N::ATTACH_DRAFT_TO_VEHICLE: if (a) a->tira = (int)g_args[1]; break;
        case N::GET_ACTOR_IN_VEHICLE_SEAT: for (int i = 1; i < NA; ++i) if (g_a[i].vivo && g_a[i].en == (int)g_args[0] && g_a[i].as == (int)g_args[1]) g_ret = i; break;
        case N::SET_ACTOR_IN_VEHICLE: if (a && Ac(1)) a->en = (int)g_args[1], a->as = (int)g_args[2]; else ++g_puestaMal; break;
        case N::IS_ACTOR_INSIDE_VEHICLE: g_ret = a && a->en; break;
        case N::GET_BLIP_ON_ACTOR: g_ret = g_mundo == 1 && g_args[0] == 112 ? 43 : 0; break;
        case N::GET_BLIP_ICON: g_ret = 330; break;
        case N::IS_BLIP_VALID: { int b = (int)g_args[0]; g_ret = b == 60 ? 1 : b == 42 ? g_marcaAnf : b == 43 ? 1 : b > 0 && b < 42 && g_blips[b]; break; }
        case N::ADD_BLIP_FOR_COORD: case N::ADD_BLIP_FOR_ACTOR: {
            bool punto = g_hash == N::ADD_BLIP_FOR_COORD;
            if (punto) { float v[3]; memcpy(v, (void*)g_args[0], 12); Vuelta(0, v[0], v[1], v[2]);
                if (g_args[1] == 325) { for (int i = 1; i < 42; ++i) if (!g_blips[i]) { g_blips[i] = 3; g_px[i] = v[0]; g_ret = i; ++g_puntos; g_maxPuntos = max(g_maxPuntos, g_puntos); break; } break; }
                if (g_args[1] == 304) ++g_historia; else g_marcaX = v[0];
                if (g_args[1] != 330 && g_args[1] != 304) ++g_puestaMal; }
            else if (a && a->modelo == 401) ++g_marcados;
            for (int i = 1; i < 42; ++i) if (!g_blips[i]) { g_blips[i] = punto ? 1 : 2; g_ret = i; if (punto) ++g_marcas, g_maxMarcas = max(g_maxMarcas, g_marcas); break; }
            break; }
        case N::SET_BLIP_POS: { float v[3]; memcpy(v, (void*)g_args[1], 12); Vuelta(1, v[0], v[1], v[2]); int b = (int)g_args[0]; if (b <= 0 || b >= 42 || !g_blips[b]) ++g_puestaMal; else if (g_blips[b] == 3) { ++g_movidos; if ((fabsf(v[0]) > 35 && fabsf(v[0] - 300) > 1) || fabsf(v[2]) > 35) ++g_puestaMal; } else g_marcaX = v[0]; break; }
        case N::SET_BLIP_VISIBLE: if (g_args[0] != 60) ++g_puestaMal; g_oculto = !g_args[1]; g_ocultado += g_oculto; break;
        case N::REMOVE_BLIP: { int b = (int)g_args[0]; if (b > 0 && b < 42) { if (g_blips[b] == 1) --g_marcas; if (g_blips[b] == 3) --g_puntos; g_blips[b] = 0; } break; }
        case N::GET_CAMERA_POSITION: { float c[3], d[3]; Cam(c, d); Vuelta(1, c[0], c[1], c[2]); break; }
        case N::_TRANSFORM_WORLD_TO_SCREEN: {
            float c[3], d[3], p[3]; Cam(c, d); memcpy(p, (void*)g_args[0], 12);
            float x = p[0] - c[0], y = p[1] - c[1], z = p[2] - c[2], f = x * d[0] + z * d[2], l = -x * d[2] + z * d[0];
            *(float*)g_args[1] = 0.5f + l / f * 0.62f; *(float*)g_args[2] = 0.45f - y / f * 1.1f; Vuelta(0, p[0], p[1], p[2]); g_ret = 1; break; }
        case N::GET_GAME_CAMERA: g_ret = (uint32_t)0x90010003; break;  // negativo, como puede salir en el juego
        case N::GET_CAMERA_DIRECTION: Vuelta(1, sinf(g_w), 0, -cosf(g_w)); break;  // la guarda del reves
        case N::IS_PLAYER_CONTROLLABLE: g_ret = !g_bloqueo; break;
        case N::SET_PLAYER_CONTROL: g_bloqueo = !g_args[1]; break;
        case N::GET_TIME_OF_DAY: g_ret = g_hora; break;
        case N::SET_TIME_OF_DAY: g_hora = (int)g_args[0]; break;
        case N::GET_WEATHER: g_ret = g_clima; break;
        case N::SET_WEATHER: g_clima = (int)g_args[0]; break;
        case N::IS_DLC_ZOMBIEPACK_ACTIVE: g_ret = g_undead; break;
    }
    return &g_ret;
}
BOOL APIENTRY DllMain(HMODULE, DWORD, LPVOID) { return TRUE; }
