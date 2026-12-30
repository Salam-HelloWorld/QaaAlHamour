#pragma once
#include "TextureManager.h"

class MarineActors {
public:
    void init(TextureManager& texMgr);
    void update(float dt);
    void draw();
};