// Fotos de los personajes: arte/caras.png va dentro del .asi (recurso 1). Casillas de 96x96, 6 por fila, en el orden de PERSONAJES.
// Cada imagen nueva hace esperar a la tarjeta grafica, asi que se sube una por fotograma y solo si se ve.
#pragma once
#include <windows.h>
#include <wincodec.h>
#include <cstdint>
#include <map>
#include <vector>
#include "log.h"
#pragma comment(lib, "ole32.lib")
#pragma comment(lib, "windowscodecs.lib")

class Fotos {
    static constexpr UINT LADO = 96, COLUMNAS = 6;
    int (*crear_)(unsigned, unsigned, const void*) = nullptr;
    void (*pinta_)(float, float, float, float, int, float, int, int, int, int) = nullptr;
    std::vector<uint8_t> px_;
    UINT w_ = 0, h_ = 0;
    std::map<int, int> ids_;  // casilla -> imagen; 0 = vacia
    bool leido_ = false, una_ = false;

    void Leer() {
        leido_ = true;
        HMODULE yo = nullptr;
        GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, (LPCWSTR)&Marca, &yo);
        HRSRC r = FindResourceW(yo, MAKEINTRESOURCEW(1), MAKEINTRESOURCEW(10));
        HGLOBAL g = r ? LoadResource(yo, r) : nullptr;
        if (!g) return;
        HRESULT co = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
        IWICImagingFactory* f = nullptr;
        IWICStream* s = nullptr;
        IWICBitmapDecoder* d = nullptr;
        IWICBitmapFrameDecode* c = nullptr;
        IWICBitmapSource* q = nullptr;
        UINT w = 0, h = 0;
        if (SUCCEEDED(CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&f))) && SUCCEEDED(f->CreateStream(&s)) &&
            SUCCEEDED(s->InitializeFromMemory((BYTE*)LockResource(g), SizeofResource(yo, r))) &&
            SUCCEEDED(f->CreateDecoderFromStream(s, nullptr, WICDecodeMetadataCacheOnLoad, &d)) && SUCCEEDED(d->GetFrame(0, &c)) &&
            SUCCEEDED(WICConvertBitmapSource(GUID_WICPixelFormat32bppRGBA, c, &q)) && SUCCEEDED(q->GetSize(&w, &h)) && w == LADO * COLUMNAS && h < 8192) {
            px_.resize((size_t)w * h * 4);
            if (SUCCEEDED(q->CopyPixels(nullptr, w * 4, (UINT)px_.size(), px_.data()))) w_ = w, h_ = h;
        }
        for (IUnknown* u : {(IUnknown*)q, (IUnknown*)c, (IUnknown*)d, (IUnknown*)s, (IUnknown*)f}) if (u) u->Release();
        if (SUCCEEDED(co)) CoUninitialize();
        if (!h_) Log("fotos: no se pueden leer");
    }
    static void Marca() {}

public:
    void Iniciar(HMODULE sh) {
        crear_ = (decltype(crear_))GetProcAddress(sh, "?registerSprite@@YAHIIPEBX@Z");
        pinta_ = (decltype(pinta_))GetProcAddress(sh, "?drawSprite@@YAXMMMMHMHHHH@Z");
    }
    bool Hay() {
        if (!crear_ || !pinta_) return false;
        if (!leido_) Leer();
        return h_ != 0;
    }
    void NuevoFotograma() { una_ = false; }
    void Olvidar() { ids_.clear(); }
    void Pintar(int casilla, float x, float y, float w, float h) {
        if (!Hay() || casilla < 0 || (casilla / COLUMNAS + 1) * LADO > h_) return;
        auto it = ids_.find(casilla);
        if (it == ids_.end()) {
            if (una_) return;
            una_ = true;
            std::vector<uint8_t> p(LADO * LADO * 4);
            for (UINT i = 0; i < LADO; ++i) memcpy(&p[i * LADO * 4], &px_[((casilla / COLUMNAS * LADO + i) * w_ + casilla % COLUMNAS * LADO) * 4], LADO * 4);
            it = ids_.emplace(casilla, p[3] ? crear_(LADO, LADO, p.data()) : 0).first;
        }
        if (it->second > 0) pinta_(x + w / 2, y + h / 2, w, h, it->second, 0, 255, 255, 255, 255);
    }
};
