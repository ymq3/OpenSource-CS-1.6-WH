#pragma once
#include <windows.h>
#include "esp.h"

class Overlay {
private:
    HWND hWnd, hTarget;
    ESP* esp;
    MemoryManager* mem;
    bool running;
    int screenW, screenH;

    static LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp);
    void UpdatePosition();

public:
    Overlay(MemoryManager* memory);
    ~Overlay();
    bool Init();
    void Run();
    void Stop() { running = false; }
};