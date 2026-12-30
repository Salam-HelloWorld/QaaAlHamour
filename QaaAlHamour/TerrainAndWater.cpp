#include "TerrainAndWater.h"
#include <cmath>

static const float PI_TW = 3.14159265f;

// دالة حتمية لتوليد تعرجات ثابتة للصخور بدون وميض
static float hashNoise(float x, float z, int seed) {
    float v = sinf(x * 12.9898f + z * 78.233f + seed * 37.719f) * 43758.5453f;
    return v - floorf(v);
}

// دالة موحّدة لحساب ارتفاع قاع البحر عند أي نقطة (x, z) لمنع أي شقوق بين الصفوف
static float getSeafloorY(float x, float z) {
    // إبقاء كامل منطقة المدينة والشوارع مستوية تماماً (Y = 0)
    float ax = fabsf(x);
    float az = fabsf(z);
    float edge = (ax > az) ? ax : az;
    if (edge <= 105.0f) return 0.0f;

    // ارتفاع ناعم وتدريجي فقط عند الأطراف البعيدة جداً خلف الشوارع
    float t = (edge - 105.0f) / 35.0f;
    if (t > 1.0f) t = 1.0f;
    return t * t * (sinf(x * 0.05f) * cosf(z * 0.05f) * 3.0f + 2.5f);
}

TerrainAndWater::TerrainAndWater() {
    texManager = NULL;
    quad = NULL;
    hasSandTex = false;
    hasRoadTex = false;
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
            glTexCoord2f(x * 0.35f, z * 0.35f);
            glVertex3f(x0, y0, z0);

            glNormal3f(0.0f, 1.0f, 0.0f);
            glTexCoord2f(x * 0.35f, (z + 1) * 0.35f);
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

    // 1. طريق دائري/بيضاوي منحني ومغلق بالكامل يحيط بالمدينة (بدون أي نهايات مقطوعة)
    const int segs = 96;
    const float rx = 90.0f;
    const float rz = 86.0f;

    glBegin(GL_QUAD_STRIP);
    for (int i = 0; i <= segs; i++) {
        float a = (float)i / segs * 2.0f * PI_TW;
        float ca = cosf(a);
        float sa = sinf(a);

        glNormal3f(0.0f, 1.0f, 0.0f);
        glTexCoord2f((float)i * 0.5f, 0.0f);
        glVertex3f(ca * (rx - halfW), roadY, sa * (rz - halfW));

        glTexCoord2f((float)i * 0.5f, 2.0f);
        glVertex3f(ca * (rx + halfW), roadY, sa * (rz + halfW));
    }
    glEnd();

    // 2. الشارع الرئيسي الأفقي (يمر أمام البيوت ويتصل مباشرة بالطريق الدائري من اليمين واليسار)
    glBegin(GL_QUADS);
    glNormal3f(0.0f, 1.0f, 0.0f);
    glTexCoord2f(0.0f, 0.0f);  glVertex3f(-89.5f, roadY + 0.01f, -12.0f);
    glTexCoord2f(22.0f, 0.0f); glVertex3f( 89.5f, roadY + 0.01f, -12.0f);
    glTexCoord2f(22.0f, 2.0f); glVertex3f( 89.5f, roadY + 0.01f,  -4.5f);
    glTexCoord2f(0.0f, 2.0f);  glVertex3f(-89.5f, roadY + 0.01f,  -4.5f);
    glEnd();

    // 3. الشارع الرئيسي الطولي في المنتصف (يتصل مباشرة بالطريق الدائري من الشمال والجنوب)
    glBegin(GL_QUADS);
    glNormal3f(0.0f, 1.0f, 0.0f);
    glTexCoord2f(0.0f, 0.0f);  glVertex3f(-3.8f, roadY + 0.015f, -86.0f);
    glTexCoord2f(2.0f, 0.0f);  glVertex3f( 3.8f, roadY + 0.015f, -86.0f);
    glTexCoord2f(2.0f, 22.0f); glVertex3f( 3.8f, roadY + 0.015f,  86.0f);
    glTexCoord2f(0.0f, 22.0f); glVertex3f(-3.8f, roadY + 0.015f,  86.0f);
    glEnd();

    // 4. وصلات قصيرة من الشارع الأفقي إلى مداخل البيوت الثلاثة
    float branchesX[3] = { -22.0f, -42.0f, -62.0f };
    for (int i = 0; i < 3; i++) {
        float bx = branchesX[i];
        glBegin(GL_QUADS);
        glNormal3f(0.0f, 1.0f, 0.0f);
        glTexCoord2f(0.0f, 0.0f); glVertex3f(bx - 3.0f, roadY + 0.02f, -19.5f);
        glTexCoord2f(2.0f, 0.0f); glVertex3f(bx + 3.0f, roadY + 0.02f, -19.5f);
        glTexCoord2f(2.0f, 2.0f); glVertex3f(bx + 3.6f, roadY + 0.02f, -11.5f);
        glTexCoord2f(0.0f, 2.0f); glVertex3f(bx - 3.6f, roadY + 0.02f, -11.5f);
        glEnd();
    }

    glDisable(GL_TEXTURE_2D);
    glPopMatrix();
}

void TerrainAndWater::drawRockCluster(float x, float y, float z, float scaleX, float scaleY, float scaleZ, float rotY, int seed) {
    glPushMatrix();
    glTranslatef(x, y, z);
    glRotatef(rotY, 0.0f, 1.0f, 0.0f);
    glDisable(GL_TEXTURE_2D);

    const int parts = 4;
    const int slices = 12;
    const int stacks = 7;

    for (int p = 0; p < parts; p++) {
        float angle = (seed * 41.0f + p * 92.0f) * PI_TW / 180.0f;
        float ox = cosf(angle) * 2.2f * scaleX;
        float oz = sinf(angle) * 2.0f * scaleZ;
        float rx = 3.0f * scaleX * (0.72f + 0.35f * hashNoise((float)p, 1.0f, seed));
        float ry = 4.4f * scaleY * (0.70f + 0.45f * hashNoise((float)p, 2.0f, seed));
        float rz = 2.8f * scaleZ * (0.72f + 0.35f * hashNoise((float)p, 3.0f, seed));

        for (int j = 0; j < stacks; j++) {
            float v0 = (float)j / stacks;
            float v1 = (float)(j + 1) / stacks;
            float phi0 = v0 * (PI_TW * 0.52f);
            float phi1 = v1 * (PI_TW * 0.52f);

            glBegin(GL_QUADS);
            for (int i = 0; i < slices; i++) {
                float u0 = (float)i / slices * 2.0f * PI_TW;
                float u1 = (float)(i + 1) / slices * 2.0f * PI_TW;

                float jitter00 = 0.78f + 0.42f * hashNoise(u0, phi0, seed + p);
                float jitter10 = 0.78f + 0.42f * hashNoise(u1, phi0, seed + p);
                float jitter11 = 0.78f + 0.42f * hashNoise(u1, phi1, seed + p);
                float jitter01 = 0.78f + 0.42f * hashNoise(u0, phi1, seed + p);

                float leanX = (hashNoise((float)p, 7.0f, seed) - 0.5f) * 2.0f * v1;
                float leanZ = (hashNoise((float)p, 9.0f, seed) - 0.5f) * 2.0f * v1;

                float shade = 0.85f + 0.25f * v0;
                glColor3f(0.24f * shade, 0.24f * shade, 0.36f * shade);

                float x00 = ox + cosf(u0) * cosf(phi0) * rx * jitter00;
                float y00 = y + sinf(phi0) * ry * 0.85f;
                float z00 = oz + sinf(u0) * cosf(phi0) * rz * jitter00;

                float x10 = ox + cosf(u1) * cosf(phi0) * rx * jitter10;
                float y10 = y + sinf(phi0) * ry * 0.85f;
                float z10 = oz + sinf(u1) * cosf(phi0) * rz * jitter10;

                float x11 = ox + leanX + cosf(u1) * cosf(phi1) * rx * jitter11;
                float y11 = y + sinf(phi1) * ry;
                float z11 = oz + leanZ + sinf(u1) * cosf(phi1) * rz * jitter11;

                float x01 = ox + leanX + cosf(u0) * cosf(phi1) * rx * jitter01;
                float y01 = y + sinf(phi1) * ry;
                float z01 = oz + leanZ + sinf(u0) * cosf(phi1) * rz * jitter01;

                glNormal3f(cosf(u0) * cosf(phi0), sinf(phi0) + 0.25f, sinf(u0) * cosf(phi0));
                glVertex3f(x00, y00, z00);
                glVertex3f(x10, y10, z10);
                glVertex3f(x11, y11, z11);
                glVertex3f(x01, y01, z01);
            }
            glEnd();
        }
    }

    glPopMatrix();
}

void TerrainAndWater::drawPerimeterRocks() {
    // صخور متباعدة على الأطراف الخارجية فقط (خارج الطريق الدائري) لإكمال الخلفية
    // وترك الأرباع الأربعة الداخلية فارغة ومفتوحة بالكامل للمناطق الأخرى
    drawRockCluster(-108.0f, -0.3f,  -45.0f, 1.8f, 2.4f, 1.6f,  20.0f, 1);
    drawRockCluster( -65.0f, -0.3f, -104.0f, 2.0f, 2.6f, 1.7f,  75.0f, 2);
    drawRockCluster(  55.0f, -0.3f, -102.0f, 1.9f, 2.3f, 1.6f, 130.0f, 3);
    drawRockCluster( 110.0f, -0.3f,  -30.0f, 2.0f, 2.5f, 1.7f, 185.0f, 4);
    drawRockCluster(  95.0f, -0.3f,   68.0f, 1.8f, 2.2f, 1.5f, 240.0f, 5);
    drawRockCluster( -20.0f, -0.3f,  106.0f, 1.9f, 2.3f, 1.6f, 295.0f, 6);
    drawRockCluster(-106.0f, -0.3f,   52.0f, 1.7f, 2.1f, 1.5f, 340.0f, 7);
}

void TerrainAndWater::drawUnderwaterSkybox() {
    glPushMatrix();
    glDisable(GL_TEXTURE_2D);
    glDisable(GL_FOG);
    glDepthMask(GL_FALSE);

    const float r = 175.0f;
    glBegin(GL_QUADS);
    // أمام (-Z)
    glColor3f(0.05f, 0.25f, 0.39f); glVertex3f(-r,  r, -r); glVertex3f( r,  r, -r);
    glColor3f(0.14f, 0.50f, 0.58f); glVertex3f( r, -r, -r); glVertex3f(-r, -r, -r);
    // خلف (+Z)
    glColor3f(0.05f, 0.25f, 0.39f); glVertex3f( r,  r,  r); glVertex3f(-r,  r,  r);
    glColor3f(0.14f, 0.50f, 0.58f); glVertex3f(-r, -r,  r); glVertex3f( r, -r,  r);
    // يسار (-X)
    glColor3f(0.05f, 0.25f, 0.39f); glVertex3f(-r,  r,  r); glVertex3f(-r,  r, -r);
    glColor3f(0.14f, 0.50f, 0.58f); glVertex3f(-r, -r, -r); glVertex3f(-r, -r,  r);
    // يمين (+X)
    glColor3f(0.05f, 0.25f, 0.39f); glVertex3f( r,  r, -r); glVertex3f( r,  r,  r);
    glColor3f(0.14f, 0.50f, 0.58f); glVertex3f( r, -r,  r); glVertex3f( r, -r, -r);
    // أعلى (+Y)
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