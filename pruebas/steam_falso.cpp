// steam_api64.dll FALSO: salas, amigos y mensajes en memoria compartida entre procesos. No se instala nunca.
#include <windows.h>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#define S extern "C" __declspec(dllexport)
#define N(i, n) SteamAPI_##i##_##n
using ID = uint64_t;
struct Par { char k[16], v[80]; };
struct SalaF { ID id, duenyo; int tipo, max, n; ID m[8]; Par d[12]; };
struct Msg { ID a, de; int n; char d[1200]; };
struct Inv { ID a, sala, de; };
struct Mem { SalaF s[6]; LONG w; Msg m[4096]; Inv inv[16]; LONG ni; struct { ID id; char n[24]; } am[16]; LONG na; };
static Mem* M; static HANDLE mx; static ID yo; static LONG leido, invLeida;
struct L { L() { WaitForSingleObject(mx, INFINITE); } ~L() { ReleaseMutex(mx); } };
struct CB { virtual void Run(void*) = 0; virtual void Run(void*, bool, uint64_t) = 0; virtual int Tam() = 0; };
static CB* pedir;
struct Ll { int tipo; ID sala; DWORD t; int res; ID lista[6]; int nl; } ll[64]; static int nll; static Ll ultima;
static SalaF* B(ID s) { for (auto& x : M->s) if (s && x.id == s) return &x; return nullptr; }
static bool Es(SalaF* s, ID q) { for (int i = 0; s && i < s->n; ++i) if (s->m[i] == q) return true; return false; }
BOOL APIENTRY DllMain(HMODULE, DWORD r, LPVOID) {
    if (r == DLL_PROCESS_ATTACH) {
        yo = strtoull(getenv("FALSO_ID") ? getenv("FALSO_ID") : "0", nullptr, 10);
        mx = CreateMutexA(nullptr, FALSE, "rdr1coop_steam_falso_m");
        M = (Mem*)MapViewOfFile(CreateFileMappingA(INVALID_HANDLE_VALUE, nullptr, PAGE_READWRITE, 0, sizeof(Mem), "rdr1coop_steam_falso"), FILE_MAP_ALL_ACCESS, 0, 0, 0);
        L l; leido = M->w; M->am[M->na].id = yo; strcpy(M->am[M->na++].n, getenv("FALSO_NOMBRE") ? getenv("FALSO_NOMBRE") : "?");
    }
    return TRUE;
}
S int SteamAPI_GetHSteamUser() { return yo != 0; }
#define IF(n) S void* n() { return M; }
IF(SteamAPI_SteamMatchmaking_v009) IF(SteamAPI_SteamFriends_v017) IF(SteamAPI_SteamUtils_v010) IF(SteamAPI_SteamNetworkingMessages_SteamAPI_v002) IF(SteamAPI_SteamUser_v023) IF(SteamAPI_SteamNetworkingUtils_SteamAPI_v004) IF(SteamAPI_SteamNetworkingSockets_SteamAPI_v012)
S ID SteamAPI_ISteamUser_GetSteamID(void*) { return yo; }
S void SteamAPI_SteamNetworkingIdentity_Clear(char* i) { memset(i, 0, 136); }
S void SteamAPI_SteamNetworkingIdentity_SetSteamID64(char* i, ID s) { *(int*)i = 16; *(int*)(i + 4) = 8; memcpy(i + 8, &s, 8); }
S ID SteamAPI_SteamNetworkingIdentity_GetSteamID64(char* i) { ID s; memcpy(&s, i + 8, 8); return *(int*)i == 16 ? s : 0; }
struct Real { void* d; int n; unsigned con; char de[136]; int64_t x[8]; };
S void SteamAPI_SteamNetworkingMessage_t_Release(Real* r) { free(r->d); delete r; }
S void SteamAPI_RegisterCallback(CB* c, int id) { if (id == 333) pedir = c; }
// Como el de verdad: el certificado y los repetidores solo avanzan si alguien llama a RunCallbacks, y tardan un poco.
static DWORD bombeo, desde;
static bool RedLista() { DWORD t = GetTickCount(); return desde && t - desde > 1000 && t - bombeo < 2000; }
S int SteamAPI_ISteamNetworkingSockets_GetAuthenticationStatus(void*, void*) { return RedLista() ? 100 : 3; }
S int SteamAPI_ISteamNetworkingUtils_GetRelayNetworkStatus(void*, void*) { return RedLista() ? 100 : 2; }
S void SteamAPI_ISteamNetworkingUtils_InitRelayNetworkAccess(void*) {}
S void SteamAPI_RunCallbacks() {
    bombeo = GetTickCount(); if (!desde) desde = bombeo;
    ID p[2]{};
    { L l; while (invLeida < M->ni) { Inv& i = M->inv[invLeida++]; if (i.a == yo) p[0] = i.sala, p[1] = i.de; } }
    if (p[0] && pedir) pedir->Run(p);  // como si el usuario aceptara la invitacion
}
static uint64_t Nueva(Ll x) { x.t = GetTickCount(); ll[nll % 64] = x; return ++nll; }
S uint64_t SteamAPI_ISteamMatchmaking_CreateLobby(void*, int tipo, int max) {
    L l; for (auto& s : M->s) if (!s.id) { s = {}; s.id = 9000 + yo; s.duenyo = yo; s.tipo = tipo; s.max = max; s.n = 1; s.m[0] = yo; return Nueva({513, s.id, 0, 1}); }
    return Nueva({513, 0, 0, 2});
}
S uint64_t SteamAPI_ISteamMatchmaking_JoinLobby(void*, ID id) {
    L l; SalaF* s = B(id); if (!s) return Nueva({504, id, 0, 2}); if (s->n >= s->max) return Nueva({504, id, 0, 4});
    if (!Es(s, yo)) s->m[s->n++] = yo; return Nueva({504, id, 0, 1});
}
S void SteamAPI_ISteamMatchmaking_LeaveLobby(void*, ID id) {
    L l; SalaF* s = B(id); if (!s) return; int k = 0; for (int i = 0; i < s->n; ++i) if (s->m[i] != yo) s->m[k++] = s->m[i];
    s->n = k; if (!k) s->id = 0; else if (s->duenyo == yo) s->duenyo = s->m[0];
}
S bool SteamAPI_ISteamMatchmaking_InviteUserToLobby(void*, ID s, ID a) { L l; M->inv[M->ni % 16] = {a, s, yo}; ++M->ni; return true; }
S uint64_t SteamAPI_ISteamMatchmaking_RequestLobbyList(void*) { L l; Ll x{510, 0, 0, 1}; for (auto& s : M->s) if (s.id && s.tipo == 2) x.lista[x.nl++] = s.id; return Nueva(x); }
S void SteamAPI_ISteamMatchmaking_AddRequestLobbyListStringFilter(void*, const char*, const char*, int) {}
S void SteamAPI_ISteamMatchmaking_AddRequestLobbyListDistanceFilter(void*, int) {}
S void SteamAPI_ISteamMatchmaking_AddRequestLobbyListResultCountFilter(void*, int) {}
S ID SteamAPI_ISteamMatchmaking_GetLobbyByIndex(void*, int i) { return i < ultima.nl ? ultima.lista[i] : 0; }
S int SteamAPI_ISteamMatchmaking_GetNumLobbyMembers(void*, ID s) { L l; auto* x = B(s); return x ? x->n : 0; }
S ID SteamAPI_ISteamMatchmaking_GetLobbyMemberByIndex(void*, ID s, int i) { L l; auto* x = B(s); return x && i < x->n ? x->m[i] : 0; }
S int SteamAPI_ISteamMatchmaking_GetLobbyMemberLimit(void*, ID s) { L l; auto* x = B(s); return x ? x->max : 0; }
S const char* SteamAPI_ISteamMatchmaking_GetLobbyData(void*, ID s, const char* k) { static char o[80]; L l; o[0] = 0; if (auto* x = B(s)) for (auto& p : x->d) if (!strcmp(p.k, k)) strcpy(o, p.v); return o; }
S bool SteamAPI_ISteamMatchmaking_SetLobbyData(void*, ID s, const char* k, const char* v) {
    L l; auto* x = B(s); if (!x || x->duenyo != yo) return false;
    for (auto& p : x->d) if (!p.k[0] || !strcmp(p.k, k)) { strcpy_s(p.k, k); strncpy_s(p.v, v, _TRUNCATE); return true; }
    return false;
}
S ID SteamAPI_ISteamMatchmaking_GetLobbyOwner(void*, ID s) { L l; auto* x = B(s); return x && Es(x, yo) ? x->duenyo : 0; }
static const char* Nom(ID q) { for (auto& a : M->am) if (a.id == q) return a.n; return "[unknown]"; }
S const char* SteamAPI_ISteamFriends_GetPersonaName(void*) { return Nom(yo); }
S int SteamAPI_ISteamFriends_GetFriendCount(void*, int) { return M->na; }
S ID SteamAPI_ISteamFriends_GetFriendByIndex(void*, int i, int) { return M->am[i].id == yo ? 0 : M->am[i].id; }
S const char* SteamAPI_ISteamFriends_GetFriendPersonaName(void*, ID q) { return Nom(q); }
S int SteamAPI_ISteamFriends_GetFriendPersonaState(void*, ID) { return 1; }
S void SteamAPI_ISteamFriends_ActivateGameOverlayInviteDialog(void*, ID) {}
S bool SteamAPI_ISteamFriends_SetRichPresence(void*, const char*, const char*) { return true; }
S bool SteamAPI_ISteamUtils_IsAPICallCompleted(void*, uint64_t c, bool* mal) { *mal = false; return GetTickCount() - ll[(c - 1) % 64].t > 150; }
S bool SteamAPI_ISteamUtils_GetAPICallResult(void*, uint64_t c, void* o, int n, int id, bool* mal) {
    Ll& x = ll[(c - 1) % 64]; *mal = false; if (x.tipo != id) return false;
    char b[24]{};
    if (id == 513) { *(int*)b = x.res; memcpy(b + 8, &x.sala, 8); if (n != 16) return false; }
    if (id == 504) { memcpy(b, &x.sala, 8); *(int*)(b + 16) = x.res; if (n != 24) return false; }
    if (id == 510) { *(int*)b = x.nl; ultima = x; if (n != 4) return false; }
    memcpy(o, b, n); return true;
}
S unsigned SteamAPI_ISteamUtils_GetAppID(void*) { return 2668510; }
S bool SteamAPI_ISteamUtils_IsOverlayEnabled(void*) { return true; }
// Como el de verdad: lo de alguien nuevo no se entrega hasta aceptarlo o escribirle. Aqui se pierde, que es el caso peor.
static ID acepto[16], pend[16]; static int nAc;
static bool Acepto(ID q) { for (ID a : acepto) if (q && a == q) return true; return false; }
static void Aceptar(ID q) { if (!Acepto(q)) acepto[nAc++ % 16] = q; for (ID& x : pend) if (x == q) x = 0; }
static void Pendiente(ID q) { for (ID x : pend) if (x == q) return; for (ID& x : pend) if (!x) { x = q; return; } }
S bool SteamAPI_ISteamNetworkingMessages_AcceptSessionWithUser(void*, char* id) { ID q; memcpy(&q, id + 8, 8); for (ID x : pend) if (q && x == q) { Aceptar(q); return true; } return false; }
S int SteamAPI_ISteamNetworkingMessages_GetSessionConnectionInfo(void*, char* id, char* o, void*) { ID q; memcpy(&q, id + 8, 8); int e = !RedLista() ? 1 : Acepto(q) ? 3 : 0; if (o) memset(o, 0, 696), *(int*)(o + 176) = e; return e; }
S int SteamAPI_ISteamNetworkingMessages_SendMessageToUser(void*, char* id, const void* d, unsigned n, int, int) {
    L l; if (n > 1200) return 8; if (!RedLista()) return 1; { ID q; memcpy(&q, id + 8, 8); Aceptar(q); } Msg& m = M->m[M->w % 4096]; memcpy(&m.a, id + 8, 8); m.de = yo; m.n = (int)n; memcpy(m.d, d, n); ++M->w; return 1;
}
S int SteamAPI_ISteamNetworkingMessages_ReceiveMessagesOnChannel(void*, int, Real** o, int) {
    L l; if (!RedLista()) { leido = M->w; return 0; } while (leido < M->w) { Msg& m = M->m[leido++ % 4096]; if (m.a != yo) continue; if (!Acepto(m.de)) { Pendiente(m.de); continue; }
        auto* r = new Real{}; r->d = malloc(m.n); memcpy(r->d, m.d, m.n); r->n = m.n; SteamAPI_SteamNetworkingIdentity_SetSteamID64(r->de, m.de); *o = r; return 1; }
    return 0;
}
S bool SteamAPI_ISteamNetworkingMessages_CloseSessionWithUser(void*, char* id) { ID q; memcpy(&q, id + 8, 8); for (ID& a : acepto) if (a == q) a = 0; return true; }
