// Steam API que ya trae el juego (steam_api64.dll cargada en su proceso). Sin SDK: interfaz plana, resuelta por nombre.
#pragma once
#include <windows.h>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>
#include "log.h"

using SteamID = uint64_t;
using Llamada = uint64_t;

// Mismo orden de metodos virtuales que CCallbackBase; tiene que compilarse con MSVC.
class SteamCallbackBase {
public:
    virtual void Run(void*) = 0;
    virtual void Run(void*, bool, Llamada) = 0;
    virtual int Tam() = 0;
    uint8_t flags = 0;
    int id = 0;
};

namespace cb {
struct SalaCreada { static constexpr int ID = 513; int resultado; SteamID sala; };
struct ListaSalas { static constexpr int ID = 510; uint32_t n; };
struct SalaEntrada { static constexpr int ID = 504; SteamID sala; uint32_t permisos; bool cerrada; uint32_t respuesta; };
struct Invitacion { static constexpr int ID = 503; SteamID de, sala; uint64_t juego; };
struct PedirUnirse { static constexpr int ID = 333; SteamID sala, amigo; };
struct PedirUnirseTexto { static constexpr int ID = 337; SteamID amigo; char texto[256]; };
static_assert(sizeof(SalaCreada) == 16 && sizeof(SalaEntrada) == 24 && sizeof(PedirUnirseTexto) == 264);
}  // namespace cb

struct IdentidadRed { alignas(8) uint8_t b[136]; };
struct MensajeRed {
    void* datos;
    int n;
    uint32_t con;
    IdentidadRed de;
};

enum { SALA_PRIVADA = 0, SALA_AMIGOS = 1, SALA_PUBLICA = 2 };
constexpr int ENVIO_RAPIDO = 1, ENVIO_SEGURO = 8, ENVIO_REABRE = 32, CANAL = 27;

class Steam {
    template <class T>
    bool F(T& out, const char* n) {
        out = (T)GetProcAddress(dll_, n);
        if (!out) Log("steam: falta %s", n);
        return out != nullptr;
    }
    HMODULE dll_ = nullptr;
    void *mm_ = nullptr, *am_ = nullptr, *ut_ = nullptr, *ms_ = nullptr;
    bool avisado_ = false;
    int envioMal_ = 1;
    void (*bombear_)() = nullptr;
    int (*cert_)(void*, void*) = nullptr;
    int (*reles_)(void*, void*) = nullptr;
    void *so_ = nullptr, *nu_ = nullptr;
    uint32_t desde_ = 0, mirado_ = 0;
    int certAntes_ = -999, relesAntes_ = -999;
    bool bombeo_ = false;

public:
    bool listo = false;
    SteamID yo = 0;
    uint32_t app = 0;

#define F_STEAM(X)                                                                                             \
    X(Llamada, CreateLobby, ISteamMatchmaking, (void*, int, int))                                              \
    X(Llamada, JoinLobby, ISteamMatchmaking, (void*, SteamID))                                                 \
    X(void, LeaveLobby, ISteamMatchmaking, (void*, SteamID))                                                   \
    X(bool, InviteUserToLobby, ISteamMatchmaking, (void*, SteamID, SteamID))                                   \
    X(Llamada, RequestLobbyList, ISteamMatchmaking, (void*))                                                   \
    X(void, AddRequestLobbyListStringFilter, ISteamMatchmaking, (void*, const char*, const char*, int))        \
    X(void, AddRequestLobbyListDistanceFilter, ISteamMatchmaking, (void*, int))                                \
    X(void, AddRequestLobbyListResultCountFilter, ISteamMatchmaking, (void*, int))                             \
    X(SteamID, GetLobbyByIndex, ISteamMatchmaking, (void*, int))                                               \
    X(int, GetNumLobbyMembers, ISteamMatchmaking, (void*, SteamID))                                            \
    X(SteamID, GetLobbyMemberByIndex, ISteamMatchmaking, (void*, SteamID, int))                                \
    X(int, GetLobbyMemberLimit, ISteamMatchmaking, (void*, SteamID))                                           \
    X(const char*, GetLobbyData, ISteamMatchmaking, (void*, SteamID, const char*))                             \
    X(bool, SetLobbyData, ISteamMatchmaking, (void*, SteamID, const char*, const char*))                       \
    X(SteamID, GetLobbyOwner, ISteamMatchmaking, (void*, SteamID))                                             \
    X(const char*, GetPersonaName, ISteamFriends, (void*))                                                     \
    X(int, GetFriendCount, ISteamFriends, (void*, int))                                                        \
    X(SteamID, GetFriendByIndex, ISteamFriends, (void*, int, int))                                             \
    X(const char*, GetFriendPersonaName, ISteamFriends, (void*, SteamID))                                      \
    X(int, GetFriendPersonaState, ISteamFriends, (void*, SteamID))                                             \
    X(void, ActivateGameOverlayInviteDialog, ISteamFriends, (void*, SteamID))                                  \
    X(bool, SetRichPresence, ISteamFriends, (void*, const char*, const char*))                                 \
    X(bool, IsAPICallCompleted, ISteamUtils, (void*, Llamada, bool*))                                          \
    X(bool, GetAPICallResult, ISteamUtils, (void*, Llamada, void*, int, int, bool*))                           \
    X(uint32_t, GetAppID, ISteamUtils, (void*))                                                                \
    X(bool, IsOverlayEnabled, ISteamUtils, (void*))                                                            \
    X(int, SendMessageToUser, ISteamNetworkingMessages, (void*, const IdentidadRed&, const void*, uint32_t, int, int)) \
    X(int, ReceiveMessagesOnChannel, ISteamNetworkingMessages, (void*, int, MensajeRed**, int))                \
    X(bool, AcceptSessionWithUser, ISteamNetworkingMessages, (void*, const IdentidadRed&))                     \
    X(int, GetSessionConnectionInfo, ISteamNetworkingMessages, (void*, const IdentidadRed&, void*, void*))     \
    X(bool, CloseSessionWithUser, ISteamNetworkingMessages, (void*, const IdentidadRed&))
#define X(r, n, i, a) r(*n##_) a = nullptr;
    F_STEAM(X)
#undef X
    void (*PonerID)(IdentidadRed*, uint64_t) = nullptr;
    void (*LimpiarID)(IdentidadRed*) = nullptr;
    uint64_t (*LeerID)(IdentidadRed*) = nullptr;
    void (*Soltar)(MensajeRed*) = nullptr;
    void (*Registrar)(SteamCallbackBase*, int) = nullptr;

    // El juego inicia Steam por su cuenta; aqui solo se usa cuando ya esta en marcha.
    bool Iniciar() {
        if (listo) return true;
        dll_ = GetModuleHandleW(L"steam_api64.dll");
        if (!dll_) return Falta("el juego no ha cargado steam_api64.dll");
        int (*usuario)() = nullptr;
        if (!F(usuario, "SteamAPI_GetHSteamUser") || !usuario()) return Falta("Steam no esta iniciado en el juego");
        void *(*mm)(), *(*am)(), *(*ut)(), *(*ms)(), *(*us)();
        uint64_t (*miID)(void*);
        bool ok = F(mm, "SteamAPI_SteamMatchmaking_v009") & F(am, "SteamAPI_SteamFriends_v017") & F(ut, "SteamAPI_SteamUtils_v010") &
                  F(ms, "SteamAPI_SteamNetworkingMessages_SteamAPI_v002") & F(us, "SteamAPI_SteamUser_v023") &
                  F(miID, "SteamAPI_ISteamUser_GetSteamID") & F(PonerID, "SteamAPI_SteamNetworkingIdentity_SetSteamID64") &
                  F(LimpiarID, "SteamAPI_SteamNetworkingIdentity_Clear") & F(LeerID, "SteamAPI_SteamNetworkingIdentity_GetSteamID64") &
                  F(Soltar, "SteamAPI_SteamNetworkingMessage_t_Release") & F(Registrar, "SteamAPI_RegisterCallback");
#define X(r, n, i, a) ok &= F(n##_, "SteamAPI_" #i "_" #n);
        F_STEAM(X)
#undef X
        if (!ok) return Falta("faltan funciones en steam_api64.dll");
        mm_ = mm(), am_ = am(), ut_ = ut(), ms_ = ms();
        void* u = us();
        if (!mm_ || !am_ || !ut_ || !ms_ || !u) return Falta("Steam no da sus interfaces");
        yo = miID(u);
        app = GetAppID_(ut_);
        listo = yo != 0;
        // Los repetidores de Steam tardan unos segundos: se preparan ya, no al entrar en la primera sala.
        auto nu = (void* (*)())GetProcAddress(dll_, "SteamAPI_SteamNetworkingUtils_SteamAPI_v004");
        auto rele = (void (*)(void*))GetProcAddress(dll_, "SteamAPI_ISteamNetworkingUtils_InitRelayNetworkAccess");
        nu_ = nu ? nu() : nullptr;
        auto so = (void* (*)())GetProcAddress(dll_, "SteamAPI_SteamNetworkingSockets_SteamAPI_v012");
        so_ = so ? so() : nullptr;
        F(bombear_, "SteamAPI_RunCallbacks");
        F(cert_, "SteamAPI_ISteamNetworkingSockets_GetAuthenticationStatus");
        F(reles_, "SteamAPI_ISteamNetworkingUtils_GetRelayNetworkStatus");
        if (nu_ && rele) rele(nu_);
        desde_ = GetTickCount();
        Log("steam: listo, app %u, superposicion %d", app, IsOverlayEnabled_(ut_));
        return listo;
    }
    // En cada fotograma. El juego no atiende los avisos de Steam, y sin eso el certificado se queda pedido para siempre,
    // ningun saludo llega al otro y no llegan las invitaciones aceptadas. Los 4 primeros segundos solo se mira, para el registro.
    void Atender() {
        if (!listo) return;
        uint32_t ahora = GetTickCount();
        if (ahora - mirado_ > 500) {
            mirado_ = ahora;
            int c = cert_ && so_ ? cert_(so_, nullptr) : 0, r = reles_ && nu_ ? reles_(nu_, nullptr) : 0;
            if (c != certAntes_ || r != relesAntes_) Log("steam: certificado %d, repetidores %d (100 = listo)", c, r);
            certAntes_ = c, relesAntes_ = r;
        }
        if (!bombeo_ && ahora - desde_ > 4000) {
            bombeo_ = true;
            Log("steam: %s", certAntes_ == 100 ? "el juego ya atendia los avisos" : "el juego no atiende los avisos; los atiende el mod");
        }
        if (bombeo_ && bombear_) bombear_();
    }
    bool RedLista() const { return certAntes_ == 100; }
    bool Falta(const char* q) {
        if (!avisado_) Log("steam: %s", q);
        avisado_ = true;
        return false;
    }

    IdentidadRed Id(SteamID s) {
        IdentidadRed i;
        LimpiarID(&i);
        PonerID(&i, s);
        return i;
    }
    void Enviar(SteamID a, const void* d, int n, int modo) {
        int r = SendMessageToUser_(ms_, Id(a), d, (uint32_t)n, modo, CANAL);
        if (r != 1 && r != envioMal_) Log("steam: envio rechazado (%d)", r);
        envioMal_ = r == 1 ? envioMal_ : r;
    }
    // Steam no entrega nada de alguien nuevo hasta que se le acepta. Sin peticion pendiente no hace nada.
    bool Aceptar(SteamID a) { return AcceptSessionWithUser_(ms_, Id(a)); }
    // 0 nada, 1 conectando, 2 buscando ruta, 3 conectado, 4 cerrada por el otro, 5 fallo
    int Sesion(SteamID a, int& motivo, std::string& texto) {
        alignas(8) char i[2048]{};  // SteamNetConnectionInfo_t (696): motivo en 180, texto en 184
        int e = GetSessionConnectionInfo_(ms_, Id(a), i, nullptr);
        memcpy(&motivo, i + 180, 4);
        i[184 + 127] = 0;
        texto = i + 184;
        return e;
    }
    void CerrarCon(SteamID a) { CloseSessionWithUser_(ms_, Id(a)); }
    int Recibir(void* d, int max, SteamID& de) {
        MensajeRed* m = nullptr;
        if (ReceiveMessagesOnChannel_(ms_, CANAL, &m, 1) != 1 || !m) return -1;
        int n = m->n > max ? 0 : m->n;
        if (n > 0) memcpy(d, m->datos, n);
        de = LeerID(&m->de);
        Soltar(m);
        return n < 0 ? 0 : n;
    }
    // 1 = hay resultado, 0 = esperando, -1 = fallo
    template <class T>
    int Resultado(Llamada c, T& t) {
        bool mal = false;
        if (!IsAPICallCompleted_(ut_, c, &mal)) return 0;
        if (mal || !GetAPICallResult_(ut_, c, &t, sizeof t, T::ID, &mal) || mal) return -1;
        return 1;
    }
    Llamada Crear(int tipo, int max) { return CreateLobby_(mm_, tipo, max); }
    Llamada Entrar(SteamID s) { return JoinLobby_(mm_, s); }
    void Salir(SteamID s) { LeaveLobby_(mm_, s); }
    bool Invitar(SteamID s, SteamID a) { return InviteUserToLobby_(mm_, s, a); }
    Llamada Buscar(const char* k, const char* v) {
        AddRequestLobbyListStringFilter_(mm_, k, v, 0);
        AddRequestLobbyListDistanceFilter_(mm_, 3);  // todo el mundo
        AddRequestLobbyListResultCountFilter_(mm_, 50);
        return RequestLobbyList_(mm_);
    }
    SteamID SalaN(int i) { return GetLobbyByIndex_(mm_, i); }
    int Miembros(SteamID s) { return GetNumLobbyMembers_(mm_, s); }
    int Limite(SteamID s) { return GetLobbyMemberLimit_(mm_, s); }
    SteamID Duenyo(SteamID s) { return GetLobbyOwner_(mm_, s); }
    std::vector<SteamID> LosDe(SteamID s) {
        std::vector<SteamID> o;
        for (int i = 0, n = Miembros(s); i < n; ++i) o.push_back(GetLobbyMemberByIndex_(mm_, s, i));
        return o;
    }
    bool EsMiembro(SteamID s, SteamID q) {
        for (int i = 0, n = Miembros(s); i < n; ++i)
            if (GetLobbyMemberByIndex_(mm_, s, i) == q) return true;
        return false;
    }
    std::string Dato(SteamID s, const char* k) {
        const char* v = GetLobbyData_(mm_, s, k);
        return v ? v : "";
    }
    void Poner(SteamID s, const char* k, const char* v) { SetLobbyData_(mm_, s, k, v); }
    std::string MiNombre() { return GetPersonaName_(am_); }
    std::string Nombre(SteamID s) { return GetFriendPersonaName_(am_, s); }
    int Amigos() { return GetFriendCount_(am_, 4); }
    SteamID Amigo(int i) { return GetFriendByIndex_(am_, i, 4); }
    int EstadoAmigo(SteamID s) { return GetFriendPersonaState_(am_, s); }
    bool Superposicion() { return IsOverlayEnabled_(ut_); }
    void VentanaInvitar(SteamID s) { ActivateGameOverlayInviteDialog_(am_, s); }
    void Presencia(const char* k, const char* v) { SetRichPresence_(am_, k, v); }
};
inline Steam g_steam;
