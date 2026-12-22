// xinput1_4.dll FALSO: los botones los pone guion.txt a traves del ScriptHookRDR falso.
#include <windows.h>
extern "C" __declspec(dllexport) DWORD WINAPI XInputGetState(DWORD i, BYTE* o) {
    static auto* b = (WORD*)GetProcAddress(GetModuleHandleA("ScriptHookRDR.dll"), "FakeMando");
    if (i || !b) return 1167;
    ZeroMemory(o, 16);
    *(WORD*)(o + 4) = *b;
    return 0;
}
