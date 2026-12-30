#pragma once
#include <windows.h>
#include <gl/GL.h>

class LightingManager {
public:
    void init();
    void update(float dt, const bool keys[256]);
    void applyLights();
};