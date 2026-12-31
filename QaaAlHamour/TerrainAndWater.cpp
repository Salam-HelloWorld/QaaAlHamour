#include "TerrainAndWater.h"
#include <cmath>

static const float PI_TW = 3.14159265f;

static float getSeafloorY(float x, float z) {
    float ax = fabsf(x);
    float az = fabsf(z);
    float edge = (ax > az) ? ax : az;
    if (edge <= 105.0f) return 0.0f;

    float t = (edge - 105.0f) / 35.0f;
    if (t > 1.0f) t = 1.0f;
    return t * t * (sinf(x * 0.05f) * cosf(z * 0.05f) * 3.0f + 2.5f);
}

TerrainAndWater::TerrainAndWater() {
    texManager = NULL;
    quad = NULL;
    hasSandTex = false;
    hasRoadTex = false;
    hasRockTex = false;
}

TerrainAndWater::~TerrainAndWater() {
    if (quad != NULL) {
        gluDeleteQuadric(quad);
        quad = NULL;
    }
}

void TerrainAndWater::init(TextureManager& texMgr) {
    texManager = &texMgr;
    quad = gluNewQuadric();
    gluQuadricNormals(quad, GLU_SMOOTH);
    gluQuadricTexture(quad, GL_TRUE);

    hasSandTex = texManager->loadBMP("sand", "assets/textures/sand.bmp");
    hasRoadTex = texManager->loadBMP("road", "assets/textures/road.bmp");
    hasRockTex = texManager->loadBMP("rock", "assets/textures/rock.bmp");
}

void TerrainAndWater::setupFog() {
    GLfloat fogColor[4] = { 0.08f, 0.36f, 0.48f, 1.0f };
    glEnable(GL_FOG);
    glFogi(GL_FOG_MODE, GL_EXP2);
    glFogfv(GL_FOG_COLOR, fogColor);
    glFogf(GL_FOG_DENSITY, 0.0075f);
    glHint(GL_FOG_HINT, GL_NICEST);
}

void TerrainAndWater::drawSeafloor() {
    glPushMatrix();

    if (hasSandTex && texManager != NULL) {
        glEnable(GL_TEXTURE_2D);
        texManager->bind("sand");
        glColor3f(0.95f, 0.90f, 0.74f);
    } else {
        glDisable(GL_TEXTURE_2D);
        glColor3f(0.84f, 0.77f, 0.56f);
    }

    const int grid = 64;
    const float size = 280.0f;
    const float step = size / grid;

    for (int z = 0; z < grid; z++) {
        float z0 = -size * 0.5f + z * step;
        float z1 = z0 + step;

        glBegin(GL_QUAD_STRIP);
        for (int x = 0; x <= grid; x++) {
            float x0 = -size * 0.5f + x * step;
            float y0 = getSeafloorY(x0, z0);
            float y1 = getSeafloorY(x0, z1);

            glNormal3f(0.0f, 1.0f, 0.0f);
            glTexCoord2f(x * 0.15f, z * 0.15f);
            glVertex3f(x0, y0, z0);

            glNormal3f(0.0f, 1.0f, 0.0f);
            glTexCoord2f(x * 0.15f, (z + 1) * 0.15f);
            glVertex3f(x0, y1, z1);
        }
        glEnd();
    }

    glDisable(GL_TEXTURE_2D);
    glPopMatrix();
}

void TerrainAndWater::drawSeaRoads() {
    glPushMatrix();

    if (hasRoadTex && texManager != NULL) {
        glEnable(GL_TEXTURE_2D);
        texManager->bind("road");
        glColor3f(0.88f, 0.90f, 0.88f);
    } else {
        glDisable(GL_TEXTURE_2D);
        glColor3f(0.42f, 0.50f, 0.52f);
    }

    const float roadY = 0.08f;
    const float halfW = 3.8f;

    // 1. Outer ring road
    const int segs = 96;
    const float rx = 90.0f;
    const float rz = 86.0f;

    glBegin(GL_QUAD_STRIP);
    for (int i = 0; i <= segs; i++) {
        float a = (float)i / segs * 2.0f * PI_TW;
        float ca = cosf(a);
        float sa = sinf(a);
        float u = (float)i / segs * 74.0f;

        glNormal3f(0.0f, 1.0f, 0.0f);
        glTexCoord2f(u, 0.0f);
        glVertex3f(ca * (rx - halfW), roadY, sa * (rz - halfW));

        glTexCoord2f(u, 1.0f);
        glVertex3f(ca * (rx + halfW), roadY, sa * (rz + halfW));
    }
    glEnd();

    // 2. Horizontal road (segmented for uniform fog and lighting)
    const int roadSegs = 32;
    glBegin(GL_QUAD_STRIP);
    for (int i = 0; i <= roadSegs; i++) {
        float t = (float)i / roadSegs;
        float x = -89.5f + t * 179.0f;
        float u = t * 24.0f;

        glNormal3f(0.0f, 1.0f, 0.0f);
        glTexCoord2f(u, 0.0f);
        glVertex3f(x, roadY + 0.01f, -12.0f);

        glTexCoord2f(u, 1.0f);
        glVertex3f(x, roadY + 0.01f, -4.5f);
    }
    glEnd();

    // 3. Vertical road (segmented with matching texture orientation)
    glBegin(GL_QUAD_STRIP);
    for (int i = 0; i <= roadSegs; i++) {
        float t = (float)i / roadSegs;
        float z = -86.0f + t * 172.0f;
        float u = t * 23.0f;

        glNormal3f(0.0f, 1.0f, 0.0f);
        glTexCoord2f(u, 0.0f);
        glVertex3f(-3.8f, roadY + 0.015f, z);

        glTexCoord2f(u, 1.0f);
        glVertex3f( 3.8f, roadY + 0.015f, z);
    }
    glEnd();

    // 4. Branches to the three houses
    float branchesX[3] = { -22.0f, -42.0f, -62.0f };
    for (int i = 0; i < 3; i++) {
        float bx = branchesX[i];
        glBegin(GL_QUADS);
        glNormal3f(0.0f, 1.0f, 0.0f);
        glTexCoord2f(0.0f, 0.0f); glVertex3f(bx - 3.0f, roadY + 0.02f, -19.5f);
        glTexCoord2f(0.0f, 1.0f); glVertex3f(bx + 3.0f, roadY + 0.02f, -19.5f);
        glTexCoord2f(1.1f, 1.0f); glVertex3f(bx + 3.6f, roadY + 0.02f, -11.5f);
        glTexCoord2f(1.1f, 0.0f); glVertex3f(bx - 3.6f, roadY + 0.02f, -11.5f);
        glEnd();
    }

    glDisable(GL_TEXTURE_2D);
    glPopMatrix();
}

void TerrainAndWater::drawRockCluster(float x, float y, float z, float scaleX, float scaleY, float scaleZ, float rotY) {
    glPushMatrix();
    glTranslatef(x, y, z);
    glRotatef(rotY, 0.0f, 1.0f, 0.0f);

    if (hasRockTex && texManager != NULL) {
        glEnable(GL_TEXTURE_2D);
        texManager->bind("rock");
        glColor3f(0.85f, 0.88f, 0.92f);
    } else {
        glDisable(GL_TEXTURE_2D);
        glColor3f(0.28f, 0.30f, 0.42f);
    }

    // Main center rock
    glPushMatrix();
    glScalef(3.2f * scaleX, 4.5f * scaleY, 2.8f * scaleZ);
    gluSphere(quad, 1.0, 12, 10);
    glPopMatrix();

    // Secondary side rock
    glPushMatrix();
    glTranslatef(2.6f * scaleX, 0.0f, 1.2f * scaleZ);
    glScalef(2.4f * scaleX, 3.0f * scaleY, 2.2f * scaleZ);
    gluSphere(quad, 1.0, 10, 8);
    glPopMatrix();

    // Smaller front rock
    glPushMatrix();
    glTranslatef(-2.2f * scaleX, 0.0f, 1.8f * scaleZ);
    glScalef(1.9f * scaleX, 2.2f * scaleY, 2.0f * scaleZ);
    gluSphere(quad, 1.0, 10, 8);
    glPopMatrix();

    glDisable(GL_TEXTURE_2D);
    glPopMatrix();
}

void TerrainAndWater::drawPerimeterRocks() {
    drawRockCluster(-108.0f, -0.5f,  -45.0f, 1.8f, 2.4f, 1.6f,  20.0f);
    drawRockCluster( -65.0f, -0.5f, -104.0f, 2.0f, 2.6f, 1.7f,  75.0f);
    drawRockCluster(  55.0f, -0.5f, -102.0f, 1.9f, 2.3f, 1.6f, 130.0f);
    drawRockCluster( 110.0f, -0.5f,  -30.0f, 2.0f, 2.5f, 1.7f, 185.0f);
    drawRockCluster(  95.0f, -0.5f,   68.0f, 1.8f, 2.2f, 1.5f, 240.0f);
    drawRockCluster( -20.0f, -0.5f,  106.0f, 1.9f, 2.3f, 1.6f, 295.0f);
    drawRockCluster(-106.0f, -0.5f,   52.0f, 1.7f, 2.1f, 1.5f, 340.0f);
}

void TerrainAndWater::drawUnderwaterSkybox() {
    glPushMatrix();
    glDisable(GL_TEXTURE_2D);
    glDisable(GL_FOG);
    glDepthMask(GL_FALSE);

    const float r = 175.0f;
    glBegin(GL_QUADS);
    // Back
    glColor3f(0.05f, 0.25f, 0.39f); glVertex3f(-r,  r, -r); glVertex3f( r,  r, -r);
    glColor3f(0.14f, 0.50f, 0.58f); glVertex3f( r, -r, -r); glVertex3f(-r, -r, -r);
    // Front
    glColor3f(0.05f, 0.25f, 0.39f); glVertex3f( r,  r,  r); glVertex3f(-r,  r,  r);
    glColor3f(0.14f, 0.50f, 0.58f); glVertex3f(-r, -r,  r); glVertex3f( r, -r,  r);
    // Left
    glColor3f(0.05f, 0.25f, 0.39f); glVertex3f(-r,  r,  r); glVertex3f(-r,  r, -r);
    glColor3f(0.14f, 0.50f, 0.58f); glVertex3f(-r, -r, -r); glVertex3f(-r, -r,  r);
    // Right
    glColor3f(0.05f, 0.25f, 0.39f); glVertex3f( r,  r, -r); glVertex3f( r,  r,  r);
    glColor3f(0.14f, 0.50f, 0.58f); glVertex3f( r, -r,  r); glVertex3f( r, -r, -r);
    // Top
    glColor3f(0.04f, 0.20f, 0.34f); glVertex3f(-r,  r,  r); glVertex3f( r,  r,  r);
    glVertex3f( r,  r, -r); glVertex3f(-r,  r, -r);
    glEnd();

    glDepthMask(GL_TRUE);
    setupFog();
    glPopMatrix();
}

void TerrainAndWater::draw(float camX, float camY, float camZ) {
    glPushMatrix();
    glTranslatef(camX * 0.15f, 0.0f, camZ * 0.15f);
    drawUnderwaterSkybox();
    glPopMatrix();

    setupFog();
    drawSeafloor();
    drawSeaRoads();
    drawPerimeterRocks();
}