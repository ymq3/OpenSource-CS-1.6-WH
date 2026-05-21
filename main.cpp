#include <windows.h>
#include "memory.h"
#include "overlay.h"

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow) {
    MemoryManager mem;
    if (!mem.Attach(L"hl.exe")) {
        MessageBoxA(NULL, "Could not attach to hl.exe. Make sure CS 1.6 is running.", "ESP Error", MB_OK);
        return 1;
    }

    Overlay overlay(&mem);
    if (!overlay.Init()) {
        MessageBoxA(NULL, "Overlay initialization failed.", "ESP Error", MB_OK);
        return 1;
    }

    overlay.Run();
    return 0;
}