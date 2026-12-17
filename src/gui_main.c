#include "gui.h"
#include "ortak.h"
#include "sistem.h"

#define WIN32_LEAN_AND_MEAN
#include <windows.h>

int WINAPI WinMain(HINSTANCE hInstance,
                   HINSTANCE hPrevInstance,
                   LPSTR lpCmdLine,
                   int nCmdShow) {
    KargoSistemi *sistem;
    int cikis_kodu;

    (void)hInstance;
    (void)hPrevInstance;
    (void)lpCmdLine;
    (void)nCmdShow;

    konsol_utf8_ayarla();
    sistem = sistem_olustur(NULL, NULL);
    if (sistem == NULL) {
        MessageBoxW(NULL,
                    L"Kargo sistemi baslatilamadi (bellek yetersiz).",
                    L"BLG203 Sistem Hatasi",
                    MB_OK | MB_ICONERROR);
        return 1;
    }

    cikis_kodu = gui_baslat(sistem);
    sistem_yok_et(sistem);
    return cikis_kodu;
}
