#pragma once
#include <windows.h>
#include <gl/GL.h>
#include <gl/GLU.h>
#include "TextureManager.h"

class TerrainAndWater {
private:
    TextureManager* texManager;
    GLUquadric* quad;
    bool hasSandTex;
    bool hasRoadTex;
    bool hasRockTex;
    bool hasSkyTex;

    void drawSeafloor();
    void drawSeaRoads();
    void drawRockCluster(float x, float y, float z, float scaleX, float scaleY, float scaleZ, float rotY);
    void drawPerimeterRocks();
    void drawUnderwaterSkybox();
    void setupFog();

public:
    TerrainAndWater();
    ~TerrainAndWater();

    void init(TextureManager& texMgr);
    void draw(float camX, float camY, float camZ);
};