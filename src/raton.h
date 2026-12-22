// Raton para el menu. Mira los mensajes de la ventana del juego (WM_INPUT o WM_MOUSEMOVE) y, con el menu abierto,
// no se los deja al juego. Si el juego no recibe mensajes de raton, el cursor simplemente no aparece.
#pragma once
#include <windows.h>
#include <windowsx.h>
#include <atomic>
#include <mutex>
#include "log.h"

class Raton {
    static inline WNDPROC antes_ = nullptr;
    static inline HWND v_ = nullptr;
    static inline std::mutex m_;
    static inline std::atomic<bool> abierto_{false};
    static inline float x_ = 0.5f, y_ = 0.5f;
    static inline int clics_ = 0, atras_ = 0, rueda_ = 0;
    static inline bool movido_ = false;
    static inline DWORD crudo_ = 0;  // ultima vez que hubo WM_INPUT con movimiento

    static void Mover(float x, float y) {
        x_ = x < 0 ? 0 : x > 1 ? 1 : x;
        y_ = y < 0 ? 0 : y > 1 ? 1 : y;
        movido_ = true;
    }
    static bool Usar(UINT m, WPARAM w, LPARAM l) {  // true: era para el menu
        std::lock_guard<std::mutex> g(m_);
        RECT r;
        if (!GetClientRect(v_, &r) || r.right < 1 || r.bottom < 1) return false;
        switch (m) {
            case WM_INPUT: {
                RAWINPUT i;
                UINT n = sizeof i;
                if (GetRawInputData((HRAWINPUT)l, RID_INPUT, &i, &n, sizeof(RAWINPUTHEADER)) == (UINT)-1 || i.header.dwType != RIM_TYPEMOUSE) return false;
                auto& q = i.data.mouse;
                if (!(q.usFlags & MOUSE_MOVE_ABSOLUTE) && (q.lLastX || q.lLastY)) {
                    static bool dicho = false;
                    if (!dicho) dicho = true, Log("raton: por WM_INPUT");
                    float k = (r.bottom > 1080 ? r.bottom / 1080.f : 1.f);
                    Mover(x_ + q.lLastX * k / r.right, y_ + q.lLastY * k / r.bottom);
                    crudo_ = GetTickCount();
                }
                return true;  // los botones llegan tambien como WM_LBUTTONDOWN salvo con RIDEV_NOLEGACY: ver abajo
            }
            case WM_MOUSEMOVE:
                if (GetTickCount() - crudo_ > 300) {
                    static bool dicho = false;
                    if (!dicho) dicho = true, Log("raton: por WM_MOUSEMOVE");
                    float x = (float)GET_X_LPARAM(l) / r.right, y = (float)GET_Y_LPARAM(l) / r.bottom;
                    if (x != x_ || y != y_) Mover(x, y);
                }
                return true;
            case WM_LBUTTONDOWN: case WM_LBUTTONDBLCLK: ++clics_; return true;
            case WM_RBUTTONDOWN: case WM_RBUTTONDBLCLK: ++atras_; return true;
            case WM_MOUSEWHEEL: rueda_ += GET_WHEEL_DELTA_WPARAM(w) > 0 ? 1 : -1; return true;
        }
        return false;
    }
    static bool SinLegado() {  // el juego pidio que no haya WM_LBUTTONDOWN: los botones solo van en WM_INPUT
        static int si = -1;
        if (si < 0) {
            RAWINPUTDEVICE d[16];
            UINT n = 16;
            UINT k = GetRegisteredRawInputDevices(d, &n, sizeof *d);
            si = 0;
            for (UINT i = 0; k != (UINT)-1 && i < k; ++i)
                if (d[i].usUsagePage == 1 && d[i].usUsage == 2 && (d[i].dwFlags & RIDEV_NOLEGACY) == RIDEV_NOLEGACY) si = 1;
        }
        return si == 1;
    }
    static void BotonesCrudos(LPARAM l) {
        RAWINPUT i;
        UINT n = sizeof i;
        if (GetRawInputData((HRAWINPUT)l, RID_INPUT, &i, &n, sizeof(RAWINPUTHEADER)) == (UINT)-1 || i.header.dwType != RIM_TYPEMOUSE) return;
        USHORT b = i.data.mouse.usButtonFlags;
        std::lock_guard<std::mutex> g(m_);
        if (b & RI_MOUSE_LEFT_BUTTON_DOWN) ++clics_;
        if (b & RI_MOUSE_RIGHT_BUTTON_DOWN) ++atras_;
        if (b & RI_MOUSE_WHEEL) rueda_ += (SHORT)i.data.mouse.usButtonData > 0 ? 1 : -1;
    }
    static LRESULT CALLBACK Proc(HWND h, UINT m, WPARAM w, LPARAM l) {
        if (abierto_ && (m == WM_INPUT || (m >= WM_MOUSEFIRST && m <= WM_MOUSELAST))) {
            if (m == WM_INPUT && SinLegado()) BotonesCrudos(l);
            if (Usar(m, w, l)) return DefWindowProcW(h, m, w, l);
        }
        return CallWindowProcW(antes_, h, m, w, l);
    }

public:
    struct Suceso { float x, y; int clics, atras, rueda; bool movido; };
    static void Tick(bool abierto) {
        static uint32_t mira = 0;
        if (!v_ && abierto && GetTickCount() - mira > 1000) {
            mira = GetTickCount();
            HWND h = nullptr;
            while ((h = FindWindowExW(nullptr, h, nullptr, L"Red Dead Redemption")) != nullptr) {
                DWORD pid = 0;
                GetWindowThreadProcessId(h, &pid);
                if (pid == GetCurrentProcessId()) break;
            }
            if (h) {
                v_ = h;
                antes_ = (WNDPROC)GetWindowLongPtrW(h, GWLP_WNDPROC);
                if (!SetWindowLongPtrW(h, GWLP_WNDPROC, (LONG_PTR)Proc)) v_ = nullptr;
            }
        }
        abierto_ = abierto;
    }
    static Suceso Leer() {
        std::lock_guard<std::mutex> g(m_);
        Suceso s{x_, y_, clics_, atras_, rueda_, movido_};
        clics_ = atras_ = rueda_ = 0;
        movido_ = false;
        return s;
    }
    static float Aspecto() {
        RECT r;
        return v_ && GetClientRect(v_, &r) && r.bottom > 0 && r.right > 0 ? (float)r.right / r.bottom : 16.f / 9;
    }
    static float Alto() {
        RECT r;
        return v_ && GetClientRect(v_, &r) && r.bottom > 0 ? (float)r.bottom : 1080.f;
    }
};
