#pragma once
#include "TextureManager.h"
#include "CameraCollision.h"

class JellyfishFieldsZone {
public:
    void init(TextureManager& texMgr, CameraCollision& cam);
    void update(float dt);
    void draw();

private:
    GLuint m_bridgeList = 0;
    GLuint m_archesList = 0;
    GLuint m_floraList = 0;
    bool   m_listsReady = false;

    GLuint m_texWood = 0;
    GLuint m_texRoof = 0;
    GLuint m_texRock = 0;
    GLuint m_texCoral = 0;
    bool   m_texturesReady = false;

    void buildDisplayLists();
    void drawWoodenBridgeGeometry();
    void drawCoralArchesGeometry();
    void drawSeaweedAndAnemonesGeometry();
};