// Aviso de version nueva: pregunta una vez por partida a GitHub cual es la ultima publicada. No descarga ni instala nada.
#pragma once
#include <windows.h>
#include <shellapi.h>
#include <winhttp.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <mutex>
#include <string>
#include <thread>
#include "log.h"
#pragma comment(lib, "winhttp.lib")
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

class Actualizar {
    std::mutex m_;
    std::string nueva_, repo_;

    static std::string Pedir(const std::string& repo) {
        wchar_t host[80] = L"api.github.com";
        INTERNET_PORT puerto = INTERNET_DEFAULT_HTTPS_PORT;
        DWORD seguro = WINHTTP_FLAG_SECURE;
        if (char p[16]{}; GetEnvironmentVariableA("RDR1COOP_PRUEBA_API", p, sizeof p))  // solo para las pruebas: puerto de este PC
            wcscpy_s(host, L"127.0.0.1"), puerto = (INTERNET_PORT)atoi(p), seguro = 0;
        std::string r;
        HINTERNET s = WinHttpOpen(L"RDR1-Coop", WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY, nullptr, nullptr, 0);
        if (!s) return r;
        WinHttpSetTimeouts(s, 8000, 8000, 8000, 8000);
        std::wstring ruta = L"/repos/" + std::wstring(repo.begin(), repo.end()) + L"/releases/latest";
        HINTERNET c = WinHttpConnect(s, host, puerto, 0);
        HINTERNET q = c ? WinHttpOpenRequest(c, L"GET", ruta.c_str(), nullptr, nullptr, nullptr, seguro) : nullptr;
        if (q && WinHttpSendRequest(q, L"Accept: application/vnd.github+json\r\n", (DWORD)-1, nullptr, 0, 0, 0) && WinHttpReceiveResponse(q, nullptr)) {
            DWORD cod = 0, n = sizeof cod;
            WinHttpQueryHeaders(q, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER, nullptr, &cod, &n, nullptr);
            char b[4096];
            while (cod == 200 && r.size() < 262144 && WinHttpReadData(q, b, sizeof b, &n) && n) r.append(b, n);
            if (cod != 200) Log("version: GitHub contesta %lu", cod);
        } else Log("version: sin respuesta (%lu)", GetLastError());
        if (q) WinHttpCloseHandle(q);
        if (c) WinHttpCloseHandle(c);
        WinHttpCloseHandle(s);
        return r;
    }

public:
    void Iniciar(const char* ini, const char* mia) {
        std::string r = *ini ? ini : REPOSITORIO;
        if (r.empty() || r == "no") return;
        if (!RepoValido(r)) return Log("version: 'repositorio' no es usuario/nombre");
        repo_ = r;
        std::thread([this, r, mia] {
            Version yo, ult;
            std::string j = Pedir(r);
            if (j.empty() || !LeerVersion(mia, yo) || !VersionDeJson(j, ult)) return;
            Log("version: esta es la %s y la ultima la %s", mia, ult.Texto().c_str());
            std::lock_guard<std::mutex> g(m_);
            if (yo < ult) nueva_ = ult.Texto();
        }).detach();
    }
    std::string Nueva() {
        std::lock_guard<std::mutex> g(m_);
        return nueva_;
    }
    const std::string& Repo() const { return repo_; }
    std::string Pagina() const { return "https://github.com/" + repo_ + "/releases/latest"; }
    void Abrir() const { ShellExecuteA(nullptr, "open", Pagina().c_str(), nullptr, nullptr, SW_SHOWNORMAL); }
};
