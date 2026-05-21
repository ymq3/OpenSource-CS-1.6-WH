#pragma once
#include "structs.h"
#include "memory.h"
#include <windows.h>

class ESP {
private:
    MemoryManager* mem;
    HWND targetWindow;
    int screenW, screenH;
    DWORD clientBase;
    DWORD engineBase;

    CS16::ViewMatrix GetViewMatrix();
    bool WorldToScreen(const CS16::Vector3& world, CS16::Vector3& screen);
    void DrawBox(HDC hdc, int x, int y, int w, int h, COLORREF color);
    void DrawHealthBar(HDC hdc, int x, int y, int w, int h, int health);
    void DrawString(HDC hdc, int x, int y, const char* text, COLORREF color);
    void UpdateScreenSize();

    CS16::Entity GetEntity(int idx);
    int GetLocalIndex();

public:
    ESP(MemoryManager* memory, HWND target);
    void Render(HDC hdc);
};