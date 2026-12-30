#pragma once
#include "TextureManager.h"
#include "CameraCollision.h"

class KrustyKrabZone {
public:
    void init(TextureManager& texMgr, CameraCollision& cam);
    void update(float dt, const bool keys[256]);
    void draw();
};