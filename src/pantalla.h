// Dibujo y teclado de ScriptHookRDR 1.5.2. Leido en la DLL: posiciones de 0 a 1, rectangulos por su centro,
// tamanyo de letra en fraccion de la altura, alineacion 0 izquierda, 1 centro, 2 derecha.
#pragma once
#include <windows.h>
#include <algorithm>
#include <cstdint>
#include <mutex>
#include <string>
#include <vector>
#include "log.h"

struct Color { int r, g, b, a; };
struct Tecla { int vk; std::string texto; };

class Pantalla {
    void (*rect_)(float, float, float, float, int, int, int, int, float) = nullptr;
    void (*texto_)(float, float, const char*, int, int, int, int, int, float, int) = nullptr;
    const volatile uint8_t* listo_ = nullptr;
    static inline std::mutex m_;
    static inline std::vector<Tecla> teclas_;
    static inline int abrir_ = VK_F7;

    static void AlTeclear(DWORD vk, WORD, BYTE scan, BOOL, BOOL alt, BOOL, BOOL suelta) {
        if (suelta || alt) return;
        conMando_ = false;
        BYTE est[256];
        wchar_t w[8];
        char u[24]{};
        if (GetKeyboardState(est)) {
            int n = ToUnicode(vk, scan, est, w, 8, 4);  // 4: no altera las teclas muertas del juego
            if (n > 0 && w[0] >= 32 && w[0] != 127) WideCharToMultiByte(CP_UTF8, 0, w, n, u, sizeof u - 1, nullptr, nullptr);
        }
        std::lock_guard<std::mutex> g(m_);
        if (teclas_.size() < 64) teclas_.push_back({(int)vk, u});
    }

    // XInput sin enlazar: si no esta, no hay mando y ya
    struct Mando_ { DWORD paquete; WORD botones; BYTE lt, rt; SHORT lx, ly, rx, ry; };
    DWORD (WINAPI* estado_)(DWORD, Mando_*) = nullptr;
    WORD antes_ = 0;
    uint32_t repite_ = 0, mira_ = 0;
    static inline bool conMando_ = false;

public:
    bool ConMando() const { return conMando_; }
    void IniciarMando() {
        HMODULE x = LoadLibraryW(L"xinput1_4.dll");
        if (x) estado_ = (decltype(estado_))GetProcAddress(x, "XInputGetState");
    }
    // L3 + R3 abre el menu; dentro, cruceta, A y B
    void Mando(bool abierto) {
        uint32_t ahora = GetTickCount();
        if (!estado_ || ahora < mira_) return;
        Mando_ m{};
        if (estado_(0, &m)) {
            mira_ = ahora + 2000;  // preguntar por un mando ausente es lento
            antes_ = 0;
            return;
        }
        constexpr WORD ARR = 1, ABA = 2, IZQ = 4, DER = 8, LOS3 = 0x40 | 0x80, A = 0x1000, B = 0x2000;
        WORD b = m.botones, nuevo = b & ~antes_;
        auto pon = [this](int vk) {
            conMando_ = true;
            std::lock_guard<std::mutex> g(m_);
            if (teclas_.size() < 64) teclas_.push_back({vk, ""});
        };
        if ((b & LOS3) == LOS3 && (antes_ & LOS3) != LOS3) pon(abrir_);
        if (abierto) {
            WORD c = b & 15;
            if (nuevo & 15) repite_ = ahora + 400;
            else if (c && ahora >= repite_) nuevo |= c, repite_ = ahora + 110;
            if (nuevo & ARR) pon(VK_UP);
            if (nuevo & ABA) pon(VK_DOWN);
            if (nuevo & IZQ) pon(VK_LEFT);
            if (nuevo & DER) pon(VK_RIGHT);
            if (nuevo & A) pon(VK_RETURN);
            if (nuevo & B) pon(VK_ESCAPE);
        }
        antes_ = b;
    }
    bool Iniciar(HMODULE sh, int teclaAbrir) {
        abrir_ = teclaAbrir;
        rect_ = (decltype(rect_))GetProcAddress(sh, "?drawRect@@YAXMMMMHHHHM@Z");
        texto_ = (decltype(texto_))GetProcAddress(sh, "?drawText@@YAXMMPEBDHHHHHMH@Z");
        auto reg = (void (*)(void (*)(DWORD, WORD, BYTE, BOOL, BOOL, BOOL, BOOL)))GetProcAddress(sh, "?keyboardHandlerRegister@@YAXP6AXKGEHHHH@Z@Z");
        if (!rect_ || !texto_ || !reg) {
            Log("menu: este ScriptHookRDR no permite dibujar");
            return false;
        }
        // Hasta que su dibujo esta listo, drawRect espera en bucle y congelaria el juego. Se lee el mismo
        // indicador que mira ella: la primera instruccion "cmp byte ptr [rip+x], 0".
        auto* c = (const uint8_t*)rect_;
        for (int i = 0; i < 0x100 && !listo_; ++i)
            if (c[i] == 0x80 && c[i + 1] == 0x3D && c[i + 6] == 0) {
                int32_t d;
                memcpy(&d, c + i + 2, 4);
                auto* p = c + i + 7 + d;
                HMODULE de = nullptr;
                if (GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, (LPCWSTR)p, &de) && de == sh) listo_ = p;
                break;
            }
        if (!listo_) {
            Log("menu: no se reconoce ScriptHookRDR; sin menu para no arriesgar un bloqueo");
            return false;
        }
        reg(AlTeclear);
        return true;
    }
    bool Lista() const { return listo_ && *listo_; }
    int Abrir() const { return abrir_; }
    static std::vector<Tecla> Teclas() {
        std::lock_guard<std::mutex> g(m_);
        std::vector<Tecla> t;
        t.swap(teclas_);
        return t;
    }
    void Rect(float x, float y, float w, float h, Color c) const { rect_(x + w / 2, y + h / 2, w, h, c.r, c.g, c.b, c.a, 0); }
    void Texto(float x, float y, const std::string& t, Color c, float tam, int alin = 0) const {
        if (!t.empty()) texto_(x, y, t.c_str(), c.r, c.g, c.b, c.a, 0, tam, alin);
    }
};
