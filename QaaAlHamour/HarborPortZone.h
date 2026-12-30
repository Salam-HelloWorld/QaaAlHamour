#pragma once
#include "TextureManager.h"
#include "CameraCollision.h"

class HarborPortZone {
public:
    void init(TextureManager& texMgr, CameraCollision& cam);
    void update(float dt);
    void draw();
};