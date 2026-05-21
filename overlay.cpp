#include "overlay.h"
#include <cstdlib>
#include <ctime>

Overlay::Overlay(MemoryManager* memory) {
    mem = memory;
    hWnd = nullptr;
    hTarget = nullptr;
    esp = nullptr;
    running = false;
    screenW = GetSystemMetrics(SM_CXSCREEN);
    screenH = GetSystemMetrics(SM_CYSCREEN);
}

Overlay::~Overlay() {
    delete esp;
    if (hWnd) DestroyWindow(hWnd);
}

void Overlay::UpdatePosition() {
    if (!hTarget) return;
    RECT windowRect, clientRect;
    GetWindowRect(hTarget, &windowRect);
    GetClientRect(hTarget, &clientRect);
    SetWindowPos(hWnd, HWND_TOPMOST,
                 windowRect.left, windowRect.top,
                 clientRect.right, clientRect.bottom,
                 SWP_NOACTIVATE);
    if (esp) {
        // Make screenW/screenH public? Better to add a method, but for now we hack.
        // Since these are private, we can't set them directly. Instead we'll call UpdateScreenSize inside Render.
        // But we also need to update ESP's screen dimensions. Let's just let ESP handle it via its own targetWindow.
        // No need to set here. ESP::Render calls UpdateScreenSize.
    }
}

LRESULT CALLBACK Overlay::WndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    Overlay* self = (Overlay*)GetWindowLongPtr(hwnd, GWLP_USERDATA);
    switch (msg) {
        case WM_CREATE: {
            CREATESTRUCT* cs = (CREATESTRUCT*)lp;
            SetWindowLongPtr(hwnd, GWLP_USERDATA, (LONG_PTR)cs->lpCreateParams);
            return 0;
        }
        case WM_PAINT: {
            PAINTSTRUCT ps;
            HDC hdc = BeginPaint(hwnd, &ps);
            if (self && self->esp) {
                RECT rc;
                GetClientRect(hwnd, &rc);
                FillRect(hdc, &rc, (HBRUSH)GetStockObject(BLACK_BRUSH));
                self->esp->Render(hdc);
            }
            EndPaint(hwnd, &ps);
            return 0;
        }
        case WM_DESTROY:
            PostQuitMessage(0);
            return 0;
        default:
            return DefWindowProcA(hwnd, msg, wp, lp);
    }
}

bool Overlay::Init() {
    hTarget = FindWindowA("Valve001", nullptr);
    if (!hTarget) hTarget = FindWindowA(NULL, "Counter-Strike 1.6");
    if (!hTarget) hTarget = FindWindowA(NULL, "Half-Life");
    if (!hTarget) {
        MessageBoxA(NULL, "CS 1.6 not found! Run the game in windowed mode.", "ESP Error", MB_OK);
        return false;
    }

    RECT rc;
    GetClientRect(hTarget, &rc);
    int gameW = rc.right, gameH = rc.bottom;

    WNDCLASSEXA wc = { sizeof(wc) };
    wc.lpfnWndProc = WndProc;
    wc.hInstance = GetModuleHandleA(nullptr);
    wc.lpszClassName = "CS16ESP_Overlay";
    wc.hbrBackground = (HBRUSH)CreateSolidBrush(RGB(0,0,0));
    RegisterClassExA(&wc);

    hWnd = CreateWindowExA(
        WS_EX_TOPMOST | WS_EX_TRANSPARENT | WS_EX_LAYERED | WS_EX_TOOLWINDOW,
        "CS16ESP_Overlay", "ESP", WS_POPUP,
        0, 0, gameW, gameH,
        nullptr, nullptr, wc.hInstance, this
    );
    if (!hWnd) return false;

    SetLayeredWindowAttributes(hWnd, RGB(0,0,0), 0, LWA_COLORKEY);
    SetWindowLong(hWnd, GWL_EXSTYLE, GetWindowLong(hWnd, GWL_EXSTYLE) | WS_EX_TRANSPARENT);

    esp = new ESP(mem, hTarget);
    ShowWindow(hWnd, SW_SHOW);
    UpdateWindow(hWnd);
    return true;
}

void Overlay::Run() {
    if (!hWnd || !hTarget) return;
    running = true;
    MSG msg;
    srand((unsigned)time(nullptr));

    while (running) {
        UpdatePosition();
        InvalidateRect(hWnd, nullptr, TRUE);
        UpdateWindow(hWnd);

        while (PeekMessage(&msg, nullptr, 0, 0, PM_REMOVE)) {
            if (msg.message == WM_QUIT) { running = false; break; }
            TranslateMessage(&msg);
            DispatchMessage(&msg);
        }
        Sleep(10 + rand() % 15);
    }
}