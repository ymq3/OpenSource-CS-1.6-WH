#include "esp.h"
#include <cstdio>
#include <algorithm>

ESP::ESP(MemoryManager* memory, HWND target) {
    mem = memory;
    targetWindow = target;
    clientBase = mem->GetModuleBase(L"client.dll");
    engineBase = mem->GetModuleBase(L"engine.dll");
    UpdateScreenSize();
}

void ESP::UpdateScreenSize() {
    if (targetWindow) {
        RECT rc;
        GetClientRect(targetWindow, &rc);
        screenW = rc.right;
        screenH = rc.bottom;
    }
}

CS16::ViewMatrix ESP::GetViewMatrix() {
    CS16::ViewMatrix vm{};
    if (engineBase) {
        vm = mem->Read<CS16::ViewMatrix>(engineBase + CS16::OFFSET_VIEWMATRIX);
    }
    return vm;
}

bool ESP::WorldToScreen(const CS16::Vector3& world, CS16::Vector3& screen) {
    auto vm = GetViewMatrix();
    auto s = vm.WorldToScreen(world, screenW, screenH);
    if (s.x < 0 || s.x > screenW || s.y < 0 || s.y > screenH || s.z < 0.001f)
        return false;
    screen = s;
    return true;
}

int ESP::GetLocalIndex() {
    if (!clientBase) return -1;
    return mem->Read<int>(clientBase + CS16::OFFSET_LOCALPLAYER);
}

CS16::Entity ESP::GetEntity(int idx) {
    CS16::Entity ent;
    if (!clientBase) return ent;
    DWORD entityListPtr = mem->Read<DWORD>(clientBase + CS16::OFFSET_ENTITYLIST);
    if (!entityListPtr || !mem->IsAddressValid(entityListPtr)) return ent;
    DWORD entityAddr = mem->Read<DWORD>(entityListPtr + idx * 0x20);
    if (!entityAddr || !mem->IsAddressValid(entityAddr)) return ent;
    ent.team = mem->Read<int>(entityAddr + CS16::ENT_TEAM);
    ent.health = mem->Read<int>(entityAddr + CS16::ENT_HEALTH);
    ent.flags = mem->Read<int>(entityAddr + CS16::ENT_FLAGS);
    ent.origin.x = mem->Read<float>(entityAddr + CS16::ENT_ORIGIN_X);
    ent.origin.y = mem->Read<float>(entityAddr + CS16::ENT_ORIGIN_Y);
    ent.origin.z = mem->Read<float>(entityAddr + CS16::ENT_ORIGIN_Z);
    ent.isValid = ent.isAlive();
    return ent;
}

void ESP::DrawBox(HDC hdc, int x, int y, int w, int h, COLORREF color) {
    if (w <= 0 || h <= 0) return;
    HPEN pen = CreatePen(PS_SOLID, 2, color);
    HPEN oldPen = (HPEN)SelectObject(hdc, pen);
    HBRUSH oldBrush = (HBRUSH)SelectObject(hdc, GetStockObject(NULL_BRUSH));
    Rectangle(hdc, x, y, x + w, y + h);
    SelectObject(hdc, oldPen);
    SelectObject(hdc, oldBrush);
    DeleteObject(pen);
}

void ESP::DrawHealthBar(HDC hdc, int x, int y, int w, int h, int health) {
    if (health <= 0) return;
    int barHeight = (int)(h * (health / 100.0f));
    int barY = y + (h - barHeight);
    RECT rc = { x - 6, barY, x - 2, barY + barHeight };
    HBRUSH brush = CreateSolidBrush(RGB(0, 255, 0));
    FillRect(hdc, &rc, brush);
    DeleteObject(brush);
    // outline
    HPEN pen = CreatePen(PS_SOLID, 1, RGB(0,0,0));
    HPEN oldPen = (HPEN)SelectObject(hdc, pen);
    HBRUSH oldBrush = (HBRUSH)SelectObject(hdc, GetStockObject(NULL_BRUSH));
    Rectangle(hdc, x - 7, y - 1, x - 1, y + h + 1);
    SelectObject(hdc, oldPen);
    SelectObject(hdc, oldBrush);
    DeleteObject(pen);
}

void ESP::DrawString(HDC hdc, int x, int y, const char* text, COLORREF color) {
    SetTextColor(hdc, color);
    SetBkMode(hdc, TRANSPARENT);
    HFONT font = CreateFontA(12, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
                             ANSI_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                             DEFAULT_QUALITY, DEFAULT_PITCH | FF_DONTCARE, "Tahoma");
    HFONT oldFont = (HFONT)SelectObject(hdc, font);
    TextOutA(hdc, x, y, text, (int)strlen(text));
    SelectObject(hdc, oldFont);
    DeleteObject(font);
}

void ESP::Render(HDC hdc) {
    if (!mem || !targetWindow) return;
    UpdateScreenSize();
    if (screenW <= 0 || screenH <= 0) return;

    int localIdx = GetLocalIndex();
    if (localIdx < 0 || localIdx > CS16::MAX_PLAYERS) return;

    auto local = GetEntity(localIdx);
    if (!local.isValid) return;

    for (int i = 0; i <= CS16::MAX_PLAYERS; i++) {
        if (i == localIdx) continue;
        auto ent = GetEntity(i);
        if (!ent.isValid) continue;
        if (ent.team == local.team) continue;

        CS16::Vector3 headScreen, footScreen;
        if (!WorldToScreen(ent.getHeadPos(), headScreen)) continue;
        if (!WorldToScreen(ent.getFootPos(), footScreen)) continue;

        float top = std::min(headScreen.y, footScreen.y);
        float bottom = std::max(headScreen.y, footScreen.y);
        float height = bottom - top;
        float width = height * 0.45f;
        float left = headScreen.x - width / 2.0f;

        int x = (int)left, y = (int)top, w = (int)width, h = (int)height;
        if (w <= 0 || h <= 0) continue;

        DrawBox(hdc, x, y, w, h, ent.getColor());
        DrawHealthBar(hdc, x, y, w, h, ent.health);

        float dist = local.origin.Distance(ent.origin) / 36.0f;
        char distText[32];
        sprintf(distText, "%.0fm", dist);
        DrawString(hdc, x + w/2 - 15, y + h + 3, distText, RGB(200,200,200));

        char hpText[16];
        sprintf(hpText, "%d HP", ent.health);
        DrawString(hdc, x, y - 15, hpText, RGB(255,255,255));

        DrawString(hdc, x + w - 18, y - 15, (ent.team == 1) ? "T" : "CT", ent.getColor());
    }
}