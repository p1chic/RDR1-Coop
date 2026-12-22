// Aviso de version nueva: pregunta una vez por partida a GitHub cual es la ultima publicada.
// Si es mas nueva y 'actualizar' no esta a 0, baja su RDR1Coop.asi, lo comprueba y lo deja puesto para la proxima vez.
#pragma once
#include <windows.h>
#include <shellapi.h>
#include <winhttp.h>
#include <bcrypt.h>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <mutex>
#include <string>
#include <thread>
#include "log.h"
#pragma comment(lib, "winhttp.lib")
#pragma comment(lib, "bcrypt.lib")
#pragma comment(lib, "shell32.lib")

#define REPOSITORIO "p1chic/RDR1-Coop"  // "usuario/nombre" en GitHub

struct Version {
    int a = 0, b = 0, c = 0;
    bool operator<(const Version& o) const { return a != o.a ? a < o.a : b != o.b ? b < o.b : c < o.c; }
    std::string Texto() const { return std::to_string(a) + "." + std::to_string(b) + "." + std::to_string(c); }
};
inline bool LeerVersion(const char* s, Version& v) {
    if (*s == 'v' || *s == 'V') ++s;
    Version q;
    char resto = 0;
    int n = sscanf_s(s, "%5d.%5d.%5d%c", &q.a, &q.b, &q.c, &resto, 1);
    if (n < 3 || q.a < 0 || q.b < 0 || q.c < 0 || (n == 4 && resto != '"')) return false;
    v = q;
    return true;
}
inline bool VersionDeJson(const std::string& j, Version& v) {
    size_t p = j.find("\"tag_name\"");
    if (p == std::string::npos) return false;
    p = j.find('"', j.find(':', p + 10));
    return p != std::string::npos && LeerVersion(j.c_str() + p + 1, v);
}
inline bool RepoValido(const std::string& r) {  // va dentro de una direccion
    size_t b = r.find('/');
    return b != std::string::npos && b > 0 && b + 1 < r.size() && r.find('/', b + 1) == std::string::npos && r.size() < 120 && r.find("..") == std::string::npos &&
           r.find_first_not_of("ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-_./") == std::string::npos;
}

// Datos de un archivo adjunto a la version. En las notas las comillas van escapadas, asi que no se confunden con esto.
inline bool AdjuntoDeJson(const std::string& j, const std::string& nombre, size_t& bytes, std::string& sha256) {
    size_t p = j.find("\"name\":\"" + nombre + "\"");
    if (p == std::string::npos) return false;
    size_t fin = j.find("\"name\":\"", p + 8);
    auto valor = [&](const char* k) {
        size_t q = j.find(k, p);
        return q == std::string::npos || q >= fin ? std::string::npos : q + strlen(k);
    };
    size_t t = valor("\"size\":"), d = valor("\"digest\":\"sha256:");
    if (t == std::string::npos || d == std::string::npos || d + 64 >= j.size() || j[d + 64] != '"') return false;
    bytes = (size_t)strtoull(j.c_str() + t, nullptr, 10);
    sha256 = j.substr(d, 64);
    return sha256.find_first_not_of("0123456789abcdef") == std::string::npos;
}
inline std::string Sha256(const std::string& d) {
    BCRYPT_ALG_HANDLE a = nullptr;
    uint8_t h[32]{};
    if (BCryptOpenAlgorithmProvider(&a, BCRYPT_SHA256_ALGORITHM, nullptr, 0)) return "";
    bool ok = !BCryptHash(a, nullptr, 0, (PUCHAR)d.data(), (ULONG)d.size(), h, sizeof h);
    BCryptCloseAlgorithmProvider(a, 0);
    std::string o;
    for (int i = 0; ok && i < 32; ++i) o += "0123456789abcdef"[h[i] >> 4], o += "0123456789abcdef"[h[i] & 15];
    return o;
}
// Vacio = vale. La version de dentro tiene que ser la anunciada; si no, se instalaria otra vez en cada arranque.
inline const char* PegaDelMod(const std::string& d, size_t bytes, const std::string& sha256, const std::string& version) {
    if (d.size() != bytes) return "ha llegado incompleto";
    if (Sha256(d) != sha256) return "la huella no coincide";
    uint32_t pe = 0;
    if (d.size() < 1024 || d.compare(0, 2, "MZ")) return "no es un .asi";
    memcpy(&pe, d.data() + 0x3C, 4);
    if (pe > d.size() - 24 || memcmp(d.data() + pe, "PE\0\0\x64\x86", 6)) return "no es un .asi de 64 bits";
    if (d.find("RDR1COOP_VERSION=" + version + ";") == std::string::npos) return "dentro lleva otra version";
    return "";
}

class Actualizar {
    static constexpr size_t TOPE = 32 << 20;
    std::mutex m_;
    std::string nueva_, repo_;
    bool puesta_ = false;

    static bool Prueba(INTERNET_PORT* p = nullptr) {  // solo para las pruebas: puerto de este PC
        char t[16]{};
        if (!GetEnvironmentVariableA("RDR1COOP_PRUEBA_API", t, sizeof t)) return false;
        if (p) *p = (INTERNET_PORT)atoi(t);
        return true;
    }
    static std::string Pedir(const wchar_t* host, const std::string& ruta, size_t tope) {
        INTERNET_PORT puerto = INTERNET_DEFAULT_HTTPS_PORT;
        DWORD seguro = WINHTTP_FLAG_SECURE;
        if (Prueba(&puerto)) host = L"127.0.0.1", seguro = 0;
        std::string r;
        HINTERNET s = WinHttpOpen(L"RDR1-Coop", WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY, nullptr, nullptr, 0);
        if (!s) return r;
        WinHttpSetTimeouts(s, 8000, 8000, 8000, 15000);
        HINTERNET c = WinHttpConnect(s, host, puerto, 0);
        HINTERNET q = c ? WinHttpOpenRequest(c, L"GET", std::wstring(ruta.begin(), ruta.end()).c_str(), nullptr, nullptr, nullptr, seguro) : nullptr;
        const wchar_t* cab = tope > (1 << 20) ? L"Accept: application/octet-stream\r\n" : L"Accept: application/vnd.github+json\r\n";
        if (q && WinHttpSendRequest(q, cab, (DWORD)-1, nullptr, 0, 0, 0) && WinHttpReceiveResponse(q, nullptr)) {
            DWORD cod = 0, n = sizeof cod;
            WinHttpQueryHeaders(q, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER, nullptr, &cod, &n, nullptr);
            char b[16384];
            while (cod == 200 && r.size() < tope && WinHttpReadData(q, b, sizeof b, &n) && n) r.append(b, n);
            if (cod != 200) Log("version: GitHub contesta %lu", cod);
        } else Log("version: sin respuesta (%lu)", GetLastError());
        if (q) WinHttpCloseHandle(q);
        if (c) WinHttpCloseHandle(c);
        WinHttpCloseHandle(s);
        return r;
    }
    static void Nada() {}
    // Windows deja renombrar un .asi en uso: este sigue en marcha y el nuevo se carga la proxima vez.
    static bool Poner(const std::string& d) {
        HMODULE yo = nullptr;
        wchar_t p[MAX_PATH]{};
        GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, (LPCWSTR)&Nada, &yo);
        DWORD n = GetModuleFileNameW(yo, p, MAX_PATH);
        if (!yo || !n || n >= MAX_PATH) return false;
        std::wstring mio = p, base = mio.substr(0, mio.find_last_of(L'.')), nuevo = base + L".nueva", viejo = base + L".anterior";
        HANDLE f = CreateFileW(nuevo.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
        if (f == INVALID_HANDLE_VALUE) return Log("version: no se puede escribir en la carpeta del juego (%lu)", GetLastError()), false;
        DWORD k = 0;
        bool ok = WriteFile(f, d.data(), (DWORD)d.size(), &k, nullptr) && k == d.size() && FlushFileBuffers(f);
        CloseHandle(f);
        if (ok && MoveFileExW(mio.c_str(), viejo.c_str(), MOVEFILE_REPLACE_EXISTING)) {
            if (MoveFileExW(nuevo.c_str(), mio.c_str(), MOVEFILE_WRITE_THROUGH)) return true;
            MoveFileExW(viejo.c_str(), mio.c_str(), 0);
        }
        Log("version: no se puede cambiar el archivo (%lu)", GetLastError());
        DeleteFileW(nuevo.c_str());
        return false;
    }
    bool Instalar(const std::string& j, const std::string& v) {
        size_t bytes = 0;
        std::string sha;
        if (!AdjuntoDeJson(j, "RDR1Coop.asi", bytes, sha) || bytes > TOPE) return Log("version: la %s no trae RDR1Coop.asi suelto", v.c_str()), false;
        std::string d = Pedir(L"github.com", "/" + repo_ + "/releases/download/v" + v + "/RDR1Coop.asi", TOPE);
        if (const char* pega = PegaDelMod(d, bytes, sha, v); *pega) return Log("version: no se instala la %s: %s", v.c_str(), pega), false;
        if (!Poner(d)) return false;
        Log("version: %s instalada, se usa al volver a abrir el juego", v.c_str());
        return true;
    }

public:
    void Iniciar(const char* ini, const char* mia, bool sola) {
        std::string r = *ini ? ini : REPOSITORIO;
        if (r.empty() || r == "no") return;
        if (!RepoValido(r)) return Log("version: 'repositorio' no es usuario/nombre");
        repo_ = r;
        sola = sola && (r == REPOSITORIO || Prueba());  // de otro repositorio solo se avisa
        std::thread([this, r, mia, sola] {
            Version yo, ult;
            std::string j = Pedir(L"api.github.com", "/repos/" + r + "/releases/latest", 262144);
            if (j.empty() || !LeerVersion(mia, yo) || !VersionDeJson(j, ult)) return;
            std::string v = ult.Texto();
            Log("version: esta es la %s y la ultima la %s", mia, v.c_str());
            if (!(yo < ult)) return;
            bool p = sola && Instalar(j, v);
            std::lock_guard<std::mutex> g(m_);
            nueva_ = v;
            puesta_ = p;
        }).detach();
    }
    bool Puesta() {
        std::lock_guard<std::mutex> g(m_);
        return puesta_;
    }
    std::string Nueva() {
        std::lock_guard<std::mutex> g(m_);
        return nueva_;
    }
    const std::string& Repo() const { return repo_; }
    std::string Pagina() const { return "https://github.com/" + repo_ + "/releases/latest"; }
    void Abrir() const { ShellExecuteA(nullptr, "open", Pagina().c_str(), nullptr, nullptr, SW_SHOWNORMAL); }
};
