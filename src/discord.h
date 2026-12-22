// Discord por su canal local (sin SDK): muestra la partida e invita con el sistema de "Unirse" de Discord.
// Necesita el id de una aplicacion de Discord en RDR1Coop.ini (discord_id); vacio = apagado.
#pragma once
#include <windows.h>
#include <atomic>
#include <functional>
#include <ctime>
#include <mutex>
#include <string>
#include <thread>
#include "log.h"

class Discord {
public:
    struct Estado {
        std::string imagen, pie, boton, enlace;  // enlace: solo sin sala, Discord no admite boton y "Unirse" a la vez
        std::string linea1, linea2, sala;  // sala vacia: sin boton de unirse
        int jugadores = 0, max = 0;
        bool operator==(const Estado& o) const {
            return linea1 == o.linea1 && linea2 == o.linea2 && sala == o.sala && jugadores == o.jugadores && max == o.max && imagen == o.imagen && pie == o.pie && boton == o.boton && enlace == o.enlace;
        }
    };
    void Iniciar(const std::string& id, std::function<void(uint64_t)> unirse) {
        if (id.empty() || id.size() > 24 || id.find_first_not_of("0123456789") != std::string::npos) return;
        id_ = id;
        unirse_ = unirse;
        inicio_ = std::time(nullptr);
        std::thread([this] { Bucle(); }).detach();
    }
    bool Conectado() const { return conectado_; }
    void Poner(const Estado& e) {
        std::lock_guard<std::mutex> g(m_);
        if (e == e_) return;
        e_ = e;
        cambio_ = true;
    }

private:
    std::string id_;
    std::function<void(uint64_t)> unirse_;
    std::mutex m_;
    Estado e_;
    bool cambio_ = true;
    std::atomic<bool> conectado_{false};
    long long inicio_ = 0;
    int nonce_ = 0;
    HANDLE h_ = INVALID_HANDLE_VALUE;

    static std::string Json(const std::string& s) {
        std::string o = "\"";
        for (unsigned char c : s) {
            if (c == '"' || c == '\\') o += '\\';
            if (c >= 32) o += (char)c;
        }
        return o + "\"";
    }
    bool Enviar(uint32_t op, const std::string& j) {
        std::string b(8, '\0');
        uint32_t n = (uint32_t)j.size();
        memcpy(&b[0], &op, 4);
        memcpy(&b[4], &n, 4);
        b += j;
        DWORD w;
        return WriteFile(h_, b.data(), (DWORD)b.size(), &w, nullptr) && w == b.size();
    }
    bool Todo(void* d, DWORD n) {
        for (DWORD r; n; n -= r, d = (char*)d + r)
            if (!ReadFile(h_, d, n, &r, nullptr) || !r) return false;
        return true;
    }
    bool Leer(uint32_t& op, std::string& j) {
        uint32_t c[2];
        if (!Todo(c, 8) || c[1] > 65536) return false;
        op = c[0];
        j.resize(c[1]);
        return !c[1] || Todo(&j[0], c[1]);
    }
    bool Actividad() {
        Estado e;
        {
            std::lock_guard<std::mutex> g(m_);
            e = e_;
            cambio_ = false;
        }
        std::string a = "{\"details\":" + Json(e.linea1) + ",\"state\":" + Json(e.linea2) + ",\"timestamps\":{\"start\":" + std::to_string(inicio_) + "}";
        if (!e.imagen.empty()) a += ",\"assets\":{\"large_image\":" + Json(e.imagen) + ",\"large_text\":" + Json(e.pie) + "}";
        if (e.sala.empty() && !e.enlace.empty()) a += ",\"buttons\":[{\"label\":" + Json(e.boton) + ",\"url\":" + Json(e.enlace) + "}]";
        if (!e.sala.empty())
            a += ",\"party\":{\"id\":\"rdr1coop-" + e.sala + "\",\"size\":[" + std::to_string(e.jugadores) + "," + std::to_string(e.max) +
                 "]},\"secrets\":{\"join\":\"" + e.sala + "\"}";
        return Enviar(1, "{\"cmd\":\"SET_ACTIVITY\",\"nonce\":\"" + std::to_string(++nonce_) + "\",\"args\":{\"pid\":" +
                             std::to_string(GetCurrentProcessId()) + ",\"activity\":" + a + "}}}");
    }
    void Mensaje(const std::string& j) {
        if (j.find("\"READY\"") != std::string::npos && !conectado_) {
            conectado_ = true;
            Log("discord: conectado");
            Enviar(1, "{\"cmd\":\"SUBSCRIBE\",\"evt\":\"ACTIVITY_JOIN\",\"nonce\":\"s1\",\"args\":{}}");
            std::lock_guard<std::mutex> g(m_);
            cambio_ = true;
        } else if (j.find("\"ERROR\"") != std::string::npos) {
            Log("discord: %.200s", j.c_str());
        } else if (j.find("\"ACTIVITY_JOIN\"") != std::string::npos) {
            size_t p = j.find("\"secret\"");
            if (p == std::string::npos) return;  // respuesta a la suscripcion
            p = j.find_first_of("0123456789", p + 8);
            if (p != std::string::npos) unirse_(strtoull(j.c_str() + p, nullptr, 10));
        }
    }
    void Bucle() {
        for (;; Sleep(10000)) {
            for (int i = 0; i < 10 && h_ == INVALID_HANDLE_VALUE; ++i) {
                char otro[64]{};
                GetEnvironmentVariableA("RDR1COOP_PRUEBA_DISCORD", otro, sizeof otro);  // solo para las pruebas
                std::string n = std::string("\\\\.\\pipe\\") + (*otro ? otro : "discord-ipc-") + std::to_string(i);
                h_ = CreateFileA(n.c_str(), GENERIC_READ | GENERIC_WRITE, 0, nullptr, OPEN_EXISTING, 0, nullptr);
            }
            if (h_ == INVALID_HANDLE_VALUE) continue;
            bool ok = Enviar(0, "{\"v\":1,\"client_id\":\"" + id_ + "\"}");
            uint32_t op = 0;
            std::string j;
            ULONGLONG ultima = 0;
            while (ok) {
                DWORD hay = 0;
                if (!PeekNamedPipe(h_, nullptr, 0, nullptr, &hay, nullptr)) break;
                if (hay) {
                    if (!Leer(op, j)) break;
                    if (op == 2) {
                        Log("discord: cierra la conexion: %.200s", j.c_str());
                        break;
                    }
                    if (op == 3) ok = Enviar(4, j);
                    else Mensaje(j);
                    continue;
                }
                bool c;
                {
                    std::lock_guard<std::mutex> g(m_);
                    c = cambio_;
                }
                if (conectado_ && c && GetTickCount64() - ultima > 4000) {  // Discord limita la frecuencia
                    ultima = GetTickCount64();
                    ok = Actividad();
                }
                Sleep(100);
            }
            CloseHandle(h_);
            h_ = INVALID_HANDLE_VALUE;
            conectado_ = false;
        }
    }
};
