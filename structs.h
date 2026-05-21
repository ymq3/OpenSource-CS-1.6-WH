#pragma once
#include <windows.h>
#include <cmath>

namespace CS16 {
    // Offsets for CRACKED CS 1.6 (most common version)
    constexpr DWORD OFFSET_ENTITYLIST   = 0x10DB78;   // client.dll + this
    constexpr DWORD OFFSET_LOCALPLAYER  = 0x10DE08;   // client.dll + this (index)
    constexpr DWORD OFFSET_VIEWMATRIX   = 0x4F9B0C;   // engine.dll + this

    constexpr DWORD ENT_TEAM    = 0x30;
    constexpr DWORD ENT_HEALTH  = 0x98;
    constexpr DWORD ENT_FLAGS   = 0x100;
    constexpr DWORD ENT_ORIGIN_X = 0x34;
    constexpr DWORD ENT_ORIGIN_Y = 0x38;
    constexpr DWORD ENT_ORIGIN_Z = 0x3C;

    constexpr int MAX_PLAYERS = 32;

    struct Vector3 {
        float x, y, z;
        Vector3() : x(0), y(0), z(0) {}
        Vector3(float x, float y, float z) : x(x), y(y), z(z) {}

        float Distance(const Vector3& other) const {
            float dx = x - other.x;
            float dy = y - other.y;
            float dz = z - other.z;
            return sqrtf(dx*dx + dy*dy + dz*dz);
        }
    };

    struct ViewMatrix {
        float m[4][4];

        Vector3 WorldToScreen(const Vector3& world, int sw, int sh) const {
            Vector3 screen;
            float w = m[3][0]*world.x + m[3][1]*world.y + m[3][2]*world.z + m[3][3];
            if (w < 0.001f) return Vector3(-1, -1, -1);
            float invW = 1.0f / w;
            float x = (m[0][0]*world.x + m[0][1]*world.y + m[0][2]*world.z + m[0][3]) * invW;
            float y = (m[1][0]*world.x + m[1][1]*world.y + m[1][2]*world.z + m[1][3]) * invW;
            screen.x = (sw/2.0f) * (x + 1.0f);
            screen.y = (sh/2.0f) * (1.0f - y);
            screen.z = w;
            return screen;
        }
    };

    struct Entity {
        int team;
        int health;
        int flags;
        Vector3 origin;
        bool isValid;

        Entity() : team(0), health(0), flags(0), isValid(false) {}

        Vector3 getHeadPos() const {
            Vector3 head = origin;
            head.z += 36.0f;
            return head;
        }

        Vector3 getFootPos() const {
            return origin;
        }

        bool isAlive() const {
            return (health > 0 && health <= 100 && (flags & 1));
        }

        COLORREF getColor() const {
            return (team == 1) ? RGB(255, 50, 50) : RGB(50, 50, 255);
        }
    };
}