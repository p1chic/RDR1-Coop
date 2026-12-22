// Uso: anfitrion.exe <segundos> <crash> <undead> <radio> <fase> <hora>. Carga el .asi con el hook falso.
#include <winsock2.h>
#include <windows.h>
#pragma comment(lib, "ws2_32.lib")
#pragma comment(lib, "user32.lib")
#include <cstdio>
#include <cstdlib>
#include <cstring>
static int g_c, g_u, g_h; static float g_r, g_f;
static DWORD WINAPI Run(LPVOID p) { ((void (*)(int, int, float, float, int))p)(g_c, g_u, g_r, g_f, g_h); return 0; }
// Discord falso: acepta, y al recibir la actividad manda "unirse" a la sala de DISCORD_SALA.
static DWORD WINAPI DiscordFalso(LPVOID) {
    char s[32]{}, n[80]; GetEnvironmentVariableA("DISCORD_SALA", s, 32);
    GetEnvironmentVariableA("RDR1COOP_PRUEBA_DISCORD", n + 40, 40); sprintf(n, "\\\\.\\pipe\\%s0", n + 40);
    HANDLE h = CreateNamedPipeA(n, PIPE_ACCESS_DUPLEX, 0, 1, 65536, 65536, 0, nullptr); ConnectNamedPipe(h, nullptr);
    FILE* f = fopen("discord.txt", "w"); bool pedido = false;
    auto manda = [&](const char* j) { DWORD c[2] = {1, (DWORD)strlen(j)}, w; char b[600]; memcpy(b, c, 8); memcpy(b + 8, j, c[1]); WriteFile(h, b, 8 + c[1], &w, nullptr); };
    for (DWORD c[2], r; ReadFile(h, c, 8, &r, nullptr) && r == 8;) {
        static char b[5000]; if (c[1] >= sizeof b || !ReadFile(h, b, c[1], &r, nullptr)) break;
        b[c[1]] = 0; fprintf(f, "%lu %s\n", c[0], b); fflush(f);
        if (c[0] == 0) manda("{\"cmd\":\"DISPATCH\",\"evt\":\"READY\",\"data\":{\"v\":1}}");
        if (strstr(b, "SUBSCRIBE")) manda("{\"cmd\":\"SUBSCRIBE\",\"data\":{\"evt\":\"ACTIVITY_JOIN\"}}");
        if (strstr(b, "SET_ACTIVITY") && *s && !pedido) {
            pedido = true; Sleep(6000); char j[200]; sprintf(j, "{\"cmd\":\"DISPATCH\",\"evt\":\"ACTIVITY_JOIN\",\"data\":{\"secret\":\"%s\"}}", s); manda(j);
        }
    }
    return 0;
}
// Ventana oculta con el titulo del juego: recibe el raton de mentira y cuenta lo que le llegaria al juego.
static int g_alJuego, g_curMin = 99, g_curFin;
static LRESULT CALLBACK VProc(HWND h, UINT m, WPARAM w, LPARAM l) { if (m == WM_LBUTTONDOWN) ++g_alJuego; if (m == WM_TIMER) ShowCursor(TRUE), g_curFin = ShowCursor(FALSE), g_curMin = min(g_curMin, g_curFin); return DefWindowProcW(h, m, w, l); }
static DWORD WINAPI Ventana(LPVOID) {
    WNDCLASSW c{}; c.lpfnWndProc = VProc; c.lpszClassName = L"falso"; c.hInstance = GetModuleHandleW(nullptr); RegisterClassW(&c);
    SetTimer(CreateWindowExW(0, L"falso", L"Red Dead Redemption", WS_POPUP, 0, 0, 1280, 720, nullptr, nullptr, c.hInstance, nullptr), 1, 50, nullptr);
    MSG m; while (GetMessageW(&m, nullptr, 0, 0)) DispatchMessageW(&m);
    return 0;
}
// GitHub falso: contesta siempre con la version de API_VERSION.
static DWORD WINAPI GitHubFalso(LPVOID) {
    WSADATA w; WSAStartup(MAKEWORD(2, 2), &w); SOCKET s = socket(AF_INET, SOCK_STREAM, 0); sockaddr_in a{}; a.sin_family = AF_INET; a.sin_port = htons((u_short)atoi(getenv("RDR1COOP_PRUEBA_API"))); a.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    if (bind(s, (sockaddr*)&a, sizeof a)) return 1;
    listen(s, 4);
    for (;;) {
        SOCKET c = accept(s, nullptr, nullptr); char b[2048]; int n = recv(c, b, 2047, 0); b[n > 0 ? n : 0] = 0;
        if (FILE* f = fopen("api.txt", "a")) { fputs(b, f); fclose(f); }
        const char* sha = getenv("API_SHA");  // con archivo adjunto: nuevo.bin
        if (strstr(b, "/releases/download/")) {
            static char d[8 << 20]; int t = 0; if (FILE* f = fopen("nuevo.bin", "rb")) { t = (int)fread(d, 1, sizeof d, f); fclose(f); }
            char h[100]; int e = sprintf(h, "HTTP/1.1 200 OK\r\nConnection: close\r\n\r\n"); send(c, h, e, 0);
            for (int i = 0; i < t;) { int q = send(c, d + i, t - i, 0); if (q <= 0) break; i += q; }
            shutdown(c, SD_SEND); closesocket(c); continue;
        }
        char j[600], r[900]; if (sha) sprintf(j, "{\"tag_name\":\"v%s\",\"name\":\"x\",\"assets\":[{\"name\":\"otro.zip\",\"size\":5,\"digest\":\"sha256:00\"},{\"name\":\"RDR1Coop.asi\",\"label\":null,\"size\":%s,\"digest\":\"sha256:%s\"}]}", getenv("API_VERSION"), getenv("API_TAM"), sha);
        else sprintf(j, "{\"tag_name\":\"v%s\"}", getenv("API_VERSION")); int k = sprintf(r, "HTTP/1.1 200 OK\r\nContent-Length: %d\r\nConnection: close\r\n\r\n%s", (int)strlen(j), j);
        send(c, r, k, 0); shutdown(c, SD_SEND); closesocket(c);
    }
}
int main(int, char** v) {
    CreateThread(nullptr, 0, Ventana, nullptr, 0, nullptr);
    if (getenv("RDR1COOP_PRUEBA_API")) CreateThread(nullptr, 0, GitHubFalso, nullptr, 0, nullptr);
    if (getenv("RDR1COOP_PRUEBA_DISCORD")) CreateThread(nullptr, 0, DiscordFalso, nullptr, 0, nullptr);
    LoadLibraryA("steam_api64.dll");  // el falso, si esta
    if (getenv("STEAM_REAL")) { char e[1024]{}; auto f = (int (*)(char*))GetProcAddress(GetModuleHandleA("steam_api64.dll"), "SteamAPI_InitFlat"); printf("steam de verdad: %d %s\n", f ? f(e) : -1, e); }
    g_c = atoi(v[2]); g_u = atoi(v[3]); g_r = (float)atof(v[4]); g_f = (float)atof(v[5]); g_h = atoi(v[6]);
    if (!LoadLibraryA("RDR1Coop.asi")) return 1;
    HMODULE h = GetModuleHandleA("ScriptHookRDR.dll");
    if (!h) return 2;
    if (!((bool (*)())GetProcAddress(h, "FakeRegistered"))()) return 3;
    CreateThread(nullptr, 0, Run, (LPVOID)GetProcAddress(h, "FakeRun"), 0, nullptr);
    Sleep(atoi(v[1]) * 1000);
    char b[1500];
    ((void (*)(char*, int))GetProcAddress(h, "FakeInfo"))(b, sizeof b);
    if (FILE* f = fopen("fin.txt", "w")) { fputs(b, f); fprintf(f, " clics_al_juego=%d cursor=%d/%d", g_alJuego, g_curMin, g_curFin); fclose(f); }
    ExitProcess(0);
}
