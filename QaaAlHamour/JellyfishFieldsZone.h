#pragma once
#include "TextureManager.h"
#include "CameraCollision.h"

class JellyfishFieldsZone {
public:
    void init(TextureManager& texMgr, CameraCollision& cam);
    void update(float dt);
    void draw();

private:
    GLuint m_bridgeList ;
    GLuint m_archesList ;
    GLuint m_floraList ;
    bool   m_listsReady ;

    GLuint m_texWood ;
    GLuint m_texRoof ;
    GLuint m_texRock ;
    GLuint m_texCoral ;
    bool   m_texturesReady ;

    void buildDisplayLists();
    void drawWoodenBridgeGeometry();
    void drawCoralArchesGeometry();
    void drawSeaweedAndAnemonesGeometry();
};