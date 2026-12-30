#pragma once
#include "TextureManager.h"
#include "CameraCollision.h"

class JellyfishFieldsZone {
public:
    void init(TextureManager& texMgr, CameraCollision& cam);
    void update(float dt);
    void draw();
};