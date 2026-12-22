// Menu del cooperativo. Se reconstruye en cada fotograma a partir del estado; no guarda copias.
#pragma once
#include <functional>
#include "pantalla.h"
#include "textos.h"
#include "raton.h"
#include "cursores.h"
#include "fotos.h"

class Menu {
public:
    struct Fila {
        std::string izq, der;
        std::function<void()> elegir;
        std::function<void(int)> cambiar;  // flechas izquierda y derecha
        bool activa = true;
        int foto = -1;  // casilla de arte/caras.png
    };
    using Pagina = std::function<void(Menu&)>;
    std::string titulo, nota;
    std::vector<Fila> filas;

    bool Abierto() const { return !pila_.empty(); }
    void Abrir(Pagina p) {
        pila_.assign(1, {p, 0});
        texto_ = nullptr;
    }
    void Ir(Pagina p) { pila_.push_back({p, 0}); }
    void Volver() {
        if (texto_) texto_ = nullptr;
        else if (!pila_.empty()) pila_.pop_back();
    }
    void Cerrar() {
        pila_.clear();
        texto_ = nullptr;
    }
    void Pedir(const std::string& que, const std::string& inicial, size_t max, bool oculto, std::function<void(std::string)> fin) {
        pregunta_ = que;
        valor_ = inicial;
        max_ = max;
        oculto_ = oculto;
        texto_ = fin;
    }
    void Aviso(const std::string& t) {
        avisos_.push_back({t, GetTickCount()});
        if (avisos_.size() > 4) avisos_.erase(avisos_.begin());
    }

    static void Cartel(const Pantalla& p, const std::string& t) {  // una linea abajo, en el centro
        float w = (std::min)(0.9f, 0.04f + 0.0062f * (float)t.size());
        p.Rect(0.5f - w / 2, 0.862f, w, 0.05f, NEGRO);
        p.Rect(0.5f - w / 2, 0.862f, w, 0.003f, ROJO);
        p.Texto(0.5f, 0.8755f, t, HUESO, 0.024f, 1);
    }

    static void Nombre(const Pantalla& p, float x, float y, const std::string& t, bool caido) {
        p.Texto(x + 0.001f, y - 0.0285f, t, {0, 0, 0, 200}, 0.021f, 1);
        p.Texto(x, y - 0.03f, t, caido ? Color{226, 70, 58, 255} : HUESO, 0.021f, 1);
    }

    Fotos fotos;
    bool undead = false, raton = true;  // cambia el cursor; apaga el raton

    void Tick(const Pantalla& p, Pagina principal) {
        Construir();
        for (auto& t : Pantalla::Teclas()) {
            conRaton_ = false;
            if (t.vk == VK_ESCAPE) {  // boton B del mando
                Volver();
                Construir();
                continue;
            }
            if (t.vk == p.Abrir()) {
                if (Abierto()) Cerrar();
                else Abrir(principal);
            } else if (texto_) Escribir(t);
            else if (Abierto()) Navegar(t.vk);
            Construir();
        }
        if (raton) Raton::Tick(Abierto());
        if (raton && Abierto()) ConRaton();
        if (Abierto()) Pintar(p);
        if (Abierto() && conRaton_) Cursor(p);
        PintarAvisos(p);
    }

private:
    struct Nivel {
        Pagina pagina;
        int sel, desde = 0;
    };
    struct Nota {
        std::string t;
        uint32_t ms;
    };
    std::vector<Nivel> pila_;
    std::vector<Nota> avisos_;
    std::function<void(std::string)> texto_;
    std::string pregunta_, valor_;
    size_t max_ = 40;
    bool oculto_ = false, conRaton_ = false;
    float rx_ = 0.5f, ry_ = 0.5f;
    bool fotos_ = false;

    int FilaEn(float x, float y) const {
        int i = (int)floorf((y - (Y + 0.085f)) / Alto()) + pila_.back().desde;
        bool dentro = x >= X && x <= X + W && y >= Y + 0.085f && i < pila_.back().desde + Vis();
        return !texto_ && dentro && i >= 0 && i < (int)filas.size() && filas[i].activa ? i : -1;
    }
    void ConRaton() {
        auto s = Raton::Leer();
        rx_ = s.x, ry_ = s.y;
        if (s.movido || s.clics || s.atras || s.rueda) conRaton_ = true;
        if (!conRaton_) return;
        for (; s.rueda && !texto_; s.rueda += s.rueda > 0 ? -1 : 1) Navegar(s.rueda > 0 ? VK_UP : VK_DOWN);
        int i = FilaEn(s.x, s.y);
        if (s.movido && i >= 0) pila_.back().sel = i;
        if (s.clics && i >= 0) {
            pila_.back().sel = i;
            Navegar(VK_RETURN);
        } else if (s.atras) Volver();
        Construir();
    }
    void Cursor(const Pantalla& p) const {
        float alto = Raton::Alto(), px = (std::max)(1.f, floorf(alto / 1080 * 1.5f + 0.5f)) / alto, pxx = px / Raton::Aspecto();
        auto pinta = [&](const TrozoCursor* t, size_t n, int puntaX, int puntaY) {
            float x = rx_ - puntaX * pxx, y = ry_ - puntaY * px;
            for (size_t i = 0; i < n; ++i) p.Rect(x + t[i].x * pxx, y + t[i].y * px, t[i].w * pxx, t[i].h * px, {t[i].r, t[i].g, t[i].b, 255});
        };
        if (undead) pinta(CURSOR_UNDEAD, std::size(CURSOR_UNDEAD), 6, 0);
        else pinta(CURSOR_NORMAL, std::size(CURSOR_NORMAL), 1, 0);
    }

    void Construir() {
        filas.clear();
        titulo.clear();
        nota.clear();
        if (!Abierto()) return;
        Pagina g = pila_.back().pagina;  // la pagina puede cambiar la pila
        g(*this);
        if (!Abierto()) return;
        int& s = pila_.back().sel;
        int n = (int)filas.size();
        s = n ? std::clamp(s, 0, n - 1) : 0;
        for (int i = 0; i < n && !filas[s].activa; ++i) s = (s + 1) % n;
        fotos_ = std::any_of(filas.begin(), filas.end(), [](const Fila& f) { return f.foto >= 0; });
        int& d = pila_.back().desde;  // la lista solo se mueve si la fila elegida se sale
        d = std::clamp(d, (std::max)(0, s - Vis() + 1), s);
        d = std::clamp(d, 0, (std::max)(0, n - Vis()));
    }
    void Navegar(int vk) {
        int n = (int)filas.size();
        int& s = pila_.back().sel;
        if (vk == VK_BACK) return Volver();
        if (!n) return;
        if (vk == VK_UP || vk == VK_DOWN) {
            int d = vk == VK_UP ? n - 1 : 1;
            for (int i = 0; i < n; ++i)
                if (filas[s = (s + d) % n].activa) break;
            return;
        }
        Fila f = filas[s];
        if (!f.activa) return;
        if (vk == VK_RETURN && f.elegir) f.elegir();
        else if (vk == VK_RETURN && f.cambiar) f.cambiar(1);
        else if ((vk == VK_LEFT || vk == VK_RIGHT) && f.cambiar) f.cambiar(vk == VK_LEFT ? -1 : 1);
    }
    void Escribir(const Tecla& t) {
        if (t.vk == VK_RETURN) {
            auto fin = texto_;
            std::string v = valor_;
            texto_ = nullptr;
            valor_.clear();
            fin(v);
        } else if (t.vk == VK_BACK) {
            while (!valor_.empty() && ((unsigned char)valor_.back() & 0xC0) == 0x80) valor_.pop_back();
            if (!valor_.empty()) valor_.pop_back();
        } else if (!t.texto.empty() && t.texto != "<" && t.texto != ">" && valor_.size() + t.texto.size() <= max_) valor_ += t.texto;
    }

    static constexpr Color HUESO{236, 224, 200, 255}, GRIS{150, 138, 120, 255}, ROJO{158, 24, 20, 255}, NEGRO{14, 10, 8, 232}, SUAVE{236, 224, 200, 28};
    static constexpr float X = 0.055f, Y = 0.14f, W = 0.40f, ALTO = 0.042f, MARGEN = 0.014f;
    int Vis() const { return fotos_ ? 8 : 11; }
    float Alto() const { return fotos_ ? 0.06f : ALTO; }

    void Pintar(const Pantalla& p) {
        int n = (int)filas.size(), s = pila_.back().sel;
        int desde = pila_.back().desde, hasta = (std::min)(n, desde + Vis());
        int alto = texto_ ? 2 : (std::max)(1, hasta - desde);
        float h = 0.085f + alto * (texto_ ? ALTO : Alto()) + 0.085f;
        p.Rect(X, Y, W, h, NEGRO);
        p.Rect(X, Y, W, 0.006f, ROJO);
        p.Texto(X + MARGEN, Y + 0.022f, titulo, HUESO, 0.036f);
        float y = Y + 0.085f;
        if (texto_) {
            p.Texto(X + MARGEN, y, pregunta_, GRIS, 0.022f);
            std::string v = valor_;
            if (oculto_) v = std::string(valor_.size(), '*');
            p.Rect(X + MARGEN, y + ALTO * 0.8f, W - 2 * MARGEN, ALTO, SUAVE);
            p.Texto(X + 2 * MARGEN, y + ALTO * 0.8f + 0.009f, v + (GetTickCount() / 500 % 2 ? "_" : ""), HUESO, 0.024f);
            Pie(p, Y + h, p.ConMando() ? T("A: aceptar     B: cancelar     Escribe con el teclado") : T("Intro: aceptar     F7: cancelar"));
            return;
        }
        float al = Alto(), ty = (al - 0.023f) / 2, foto = al - 0.006f, sangria = fotos_ ? foto / Raton::Aspecto() + 0.012f : 0;
        fotos.NuevoFotograma();
        for (int i = desde; i < hasta; ++i, y += al) {
            const Fila& f = filas[i];
            if (i == s && f.activa) p.Rect(X, y, W, al, ROJO);
            if (f.foto >= 0) fotos.Pintar(f.foto, X + MARGEN, y + 0.003f, foto / Raton::Aspecto(), foto);
            Color c = f.activa ? HUESO : GRIS;
            p.Texto(X + MARGEN + sangria, y + ty, f.izq, c, 0.023f);
            std::string d = f.cambiar && i == s ? "\xC2\xAB " + f.der + " \xC2\xBB" : f.der;
            p.Texto(X + W - MARGEN, y + ty, d, i == s ? HUESO : GRIS, 0.023f, 2);
        }
        if (!nota.empty()) p.Texto(X + MARGEN, y + 0.012f, nota, GRIS, 0.019f);
        if (conRaton_) return Pie(p, Y + h, T("Clic: elegir     Clic derecho: volver     Rueda: mover"));
        if (p.ConMando()) return Pie(p, Y + h, T("Cruceta: mover     A: elegir     B: volver"));
        Pie(p, Y + h, T("Flechas: mover     Intro: elegir     Retroceso: volver") + (n > Vis() ? "     " + std::to_string(s + 1) + "/" + std::to_string(n) : std::string()));
    }
    static void Pie(const Pantalla& p, float abajo, const std::string& t) {
        p.Rect(X, abajo - 0.04f, W, 0.001f, SUAVE);
        p.Texto(X + MARGEN, abajo - 0.03f, t, GRIS, 0.018f);
    }
    void PintarAvisos(const Pantalla& p) {
        uint32_t ahora = GetTickCount();
        while (!avisos_.empty() && ahora - avisos_.front().ms > 6000) avisos_.erase(avisos_.begin());
        float y = 0.055f;
        for (auto& a : avisos_) {
            p.Rect(0.66f, y, 0.30f, 0.045f, NEGRO);
            p.Rect(0.66f, y, 0.003f, 0.045f, ROJO);
            p.Texto(0.675f, y + 0.012f, a.t, HUESO, 0.021f);
            y += 0.052f;
        }
    }
};
