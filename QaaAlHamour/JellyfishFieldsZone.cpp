#include "JellyfishFieldsZone.h"
#include <cmath>
#include <vector>

namespace {
    const float BASE_CX = -50.0f;
    const float BASE_CZ = 50.0f;

    // ????? ??????? ??? ??? ????? ?????? ?? ?????? ??????
    const float SHIFT_X = 6.0f;
    const float SHIFT_Z = -4.0f;

    const float CX = BASE_CX + SHIFT_X;
    const float CZ = BASE_CZ + SHIFT_Z;

    const float HALF_W = 5.0f;
    const float WALL_H = 6.0f;
    const float DOOR_HALF_W = 1.5f;
    const float DOOR_H = 4.0f;
    const float PI = 3.14159265f;

    GLuint g_signTex = 0;          // ?????? ???????? (???????)
    bool   g_signTexReady = false;
    bool   g_externalSignLoaded = false;

    GLuint g_signOutTex = 0;       // ?????? ???????? (JELLYFISH FIELDS)
    bool   g_signOutTexReady = false;

    void createProceduralSignTexture() {
        if (g_signTexReady) return;

        const int W = 256;
        const int H = 128;
        std::vector<unsigned char> pixels(W * H * 3);

        for (int y = 0; y < H; ++y) {
            float ny = (float)y / (float)(H - 1);
            for (int x = 0; x < W; ++x) {
                float nx = (float)x / (float)(W - 1);

                // ????? ????? ????? ???? ???? ????? ?????
                float grain = sinf(ny * 30.0f + sinf(nx * 8.0f) * 1.1f) * 0.05f;
                float r = 0.58f + grain;
                float g = 0.42f + grain * 0.8f;
                float b = 0.25f + grain * 0.6f;

                bool inBorder = (x < 6 || x >= W - 6 || y < 6 || y >= H - 6);
                if (inBorder) {
                    r = 0.24f; g = 0.15f; b = 0.08f;
                }

                int idx = (y * W + x) * 3;
                pixels[idx + 0] = (unsigned char)(r * 255.0f);
                pixels[idx + 1] = (unsigned char)(g * 255.0f);
                pixels[idx + 2] = (unsigned char)(b * 255.0f);
            }
        }

        glGenTextures(1, &g_signTex);
        glBindTexture(GL_TEXTURE_2D, g_signTex);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, W, H, 0, GL_RGB, GL_UNSIGNED_BYTE, pixels.data());
        glBindTexture(GL_TEXTURE_2D, 0);
        g_signTexReady = true;
    }

    void drawBox(float minX, float minY, float minZ, float maxX, float maxY, float maxZ) {
        glBegin(GL_QUADS);
        glNormal3f(0.0f, 0.0f, 1.0f);
        glVertex3f(minX, minY, maxZ); glVertex3f(maxX, minY, maxZ);
        glVertex3f(maxX, maxY, maxZ); glVertex3f(minX, maxY, maxZ);

        glNormal3f(0.0f, 0.0f, -1.0f);
        glVertex3f(maxX, minY, minZ); glVertex3f(minX, minY, minZ);
        glVertex3f(minX, maxY, minZ); glVertex3f(maxX, maxY, minZ);

        glNormal3f(1.0f, 0.0f, 0.0f);
        glVertex3f(maxX, minY, maxZ); glVertex3f(maxX, minY, minZ);
        glVertex3f(maxX, maxY, minZ); glVertex3f(maxX, maxY, maxZ);

        glNormal3f(-1.0f, 0.0f, 0.0f);
        glVertex3f(minX, minY, minZ); glVertex3f(minX, minY, maxZ);
        glVertex3f(minX, maxY, maxZ); glVertex3f(minX, maxY, minZ);

        glNormal3f(0.0f, 1.0f, 0.0f);
        glVertex3f(minX, maxY, maxZ); glVertex3f(maxX, maxY, maxZ);
        glVertex3f(maxX, maxY, minZ); glVertex3f(minX, maxY, minZ);

        glNormal3f(0.0f, -1.0f, 0.0f);
        glVertex3f(minX, minY, minZ); glVertex3f(maxX, minY, minZ);
        glVertex3f(maxX, minY, maxZ); glVertex3f(minX, minY, maxZ);
        glEnd();
    }

    void drawTexturedBox(float minX, float minY, float minZ, float maxX, float maxY, float maxZ,
        float tileX = 1.0f, float tileY = 1.0f) {
        glBegin(GL_QUADS);
        // ????? (+Z)
        glNormal3f(0.0f, 0.0f, 1.0f);
        glTexCoord2f(0.0f, 0.0f);   glVertex3f(minX, minY, maxZ);
        glTexCoord2f(tileX, 0.0f);  glVertex3f(maxX, minY, maxZ);
        glTexCoord2f(tileX, tileY); glVertex3f(maxX, maxY, maxZ);
        glTexCoord2f(0.0f, tileY);  glVertex3f(minX, maxY, maxZ);

        // ???? (-Z)
        glNormal3f(0.0f, 0.0f, -1.0f);
        glTexCoord2f(0.0f, 0.0f);   glVertex3f(maxX, minY, minZ);
        glTexCoord2f(tileX, 0.0f);  glVertex3f(minX, minY, minZ);
        glTexCoord2f(tileX, tileY); glVertex3f(minX, maxY, minZ);
        glTexCoord2f(0.0f, tileY);  glVertex3f(maxX, maxY, minZ);

        // ???? (+X)
        glNormal3f(1.0f, 0.0f, 0.0f);
        glTexCoord2f(0.0f, 0.0f);   glVertex3f(maxX, minY, maxZ);
        glTexCoord2f(tileX, 0.0f);  glVertex3f(maxX, minY, minZ);
        glTexCoord2f(tileX, tileY); glVertex3f(maxX, maxY, minZ);
        glTexCoord2f(0.0f, tileY);  glVertex3f(maxX, maxY, maxZ);

        // ???? (-X)
        glNormal3f(-1.0f, 0.0f, 0.0f);
        glTexCoord2f(0.0f, 0.0f);   glVertex3f(minX, minY, minZ);
        glTexCoord2f(tileX, 0.0f);  glVertex3f(minX, minY, maxZ);
        glTexCoord2f(tileX, tileY); glVertex3f(minX, maxY, maxZ);
        glTexCoord2f(0.0f, tileY);  glVertex3f(minX, maxY, minZ);

        // ???? (+Y)
        glNormal3f(0.0f, 1.0f, 0.0f);
        glTexCoord2f(0.0f, 0.0f);   glVertex3f(minX, maxY, maxZ);
        glTexCoord2f(tileX, 0.0f);  glVertex3f(maxX, maxY, maxZ);
        glTexCoord2f(tileX, tileY); glVertex3f(maxX, maxY, minZ);
        glTexCoord2f(0.0f, tileY);  glVertex3f(minX, maxY, minZ);

        // ???? (-Y)
        glNormal3f(0.0f, -1.0f, 0.0f);
        glTexCoord2f(0.0f, 0.0f);   glVertex3f(minX, minY, minZ);
        glTexCoord2f(tileX, 0.0f);  glVertex3f(maxX, minY, minZ);
        glTexCoord2f(tileX, tileY); glVertex3f(maxX, minY, maxZ);
        glTexCoord2f(0.0f, tileY);  glVertex3f(minX, minY, maxZ);
        glEnd();
    }

    void drawRailSegment(float x, float y0, float z0, float y1, float z1, float halfT) {
        glBegin(GL_QUADS);
        glNormal3f(0.0f, 1.0f, 0.0f);
        glTexCoord2f(0.0f, 0.0f); glVertex3f(x - halfT, y0 + halfT, z0);
        glTexCoord2f(1.0f, 0.0f); glVertex3f(x + halfT, y0 + halfT, z0);
        glTexCoord2f(1.0f, 1.0f); glVertex3f(x + halfT, y1 + halfT, z1);
        glTexCoord2f(0.0f, 1.0f); glVertex3f(x - halfT, y1 + halfT, z1);

        glNormal3f(0.0f, -1.0f, 0.0f);
        glTexCoord2f(0.0f, 0.0f); glVertex3f(x - halfT, y0 - halfT, z0);
        glTexCoord2f(0.0f, 1.0f); glVertex3f(x - halfT, y1 - halfT, z1);
        glTexCoord2f(1.0f, 1.0f); glVertex3f(x + halfT, y1 - halfT, z1);
        glTexCoord2f(1.0f, 0.0f); glVertex3f(x + halfT, y0 - halfT, z0);

        glNormal3f(1.0f, 0.0f, 0.0f);
        glTexCoord2f(0.0f, 0.0f); glVertex3f(x + halfT, y0 - halfT, z0);
        glTexCoord2f(1.0f, 0.0f); glVertex3f(x + halfT, y1 - halfT, z1);
        glTexCoord2f(1.0f, 1.0f); glVertex3f(x + halfT, y1 + halfT, z1);
        glTexCoord2f(0.0f, 1.0f); glVertex3f(x + halfT, y0 + halfT, z0);

        glNormal3f(-1.0f, 0.0f, 0.0f);
        glTexCoord2f(0.0f, 0.0f); glVertex3f(x - halfT, y0 - halfT, z0);
        glTexCoord2f(0.0f, 1.0f); glVertex3f(x - halfT, y0 + halfT, z0);
        glTexCoord2f(1.0f, 1.0f); glVertex3f(x - halfT, y1 + halfT, z1);
        glTexCoord2f(1.0f, 0.0f); glVertex3f(x - halfT, y1 - halfT, z1);
        glEnd();
    }

    void drawPorthole(float x, float y, float z, float rotYDeg) {
        GLUquadric* quad = gluNewQuadric();
        gluQuadricNormals(quad, GLU_SMOOTH);

        glPushMatrix();
        glTranslatef(x, y, z);
        glRotatef(rotYDeg, 0.0f, 1.0f, 0.0f);

        glColor3f(0.28f, 0.18f, 0.10f);
        gluDisk(quad, 0.58, 0.76, 20, 1);

        glTranslatef(0.0f, 0.0f, 0.02f);
        glColor3f(0.14f, 0.34f, 0.48f);
        gluDisk(quad, 0.0, 0.58, 20, 1);

        glPopMatrix();
        gluDeleteQuadric(quad);
    }

    void drawPitchedRoof(bool textured) {
        const float overhang = 0.85f;
        const float roofH = 3.0f;
        const float peakY = WALL_H + roofH;
        const float xMin = CX - HALF_W - overhang;
        const float xMax = CX + HALF_W + overhang;
        const float zMin = CZ - HALF_W - overhang;
        const float zMax = CZ + HALF_W + overhang;

        float slope = roofH / (HALF_W + overhang);
        float eaveY = WALL_H - slope * 0.25f;

        if (textured) glColor3f(1.05f, 0.96f, 0.88f);
        else glColor3f(0.55f, 0.34f, 0.24f);

        glBegin(GL_QUADS);
        glNormal3f(-0.56f, 0.82f, 0.0f);
        glTexCoord2f(0.0f, 0.0f); glVertex3f(xMin, eaveY, zMin);
        glTexCoord2f(3.5f, 0.0f); glVertex3f(xMin, eaveY, zMax);
        glTexCoord2f(3.5f, 2.2f); glVertex3f(CX, peakY, zMax);
        glTexCoord2f(0.0f, 2.2f); glVertex3f(CX, peakY, zMin);

        glNormal3f(0.56f, 0.82f, 0.0f);
        glTexCoord2f(0.0f, 2.2f); glVertex3f(CX, peakY, zMin);
        glTexCoord2f(3.5f, 2.2f); glVertex3f(CX, peakY, zMax);
        glTexCoord2f(3.5f, 0.0f); glVertex3f(xMax, eaveY, zMax);
        glTexCoord2f(0.0f, 0.0f); glVertex3f(xMax, eaveY, zMin);
        glEnd();

        if (textured) glColor3f(0.95f, 0.86f, 0.74f);
        else glColor3f(0.58f, 0.42f, 0.25f);

        glBegin(GL_TRIANGLES);
        glNormal3f(0.0f, 0.0f, -1.0f);
        glTexCoord2f(0.0f, 0.0f); glVertex3f(CX - HALF_W, WALL_H, CZ - HALF_W);
        glTexCoord2f(2.0f, 0.0f); glVertex3f(CX + HALF_W, WALL_H, CZ - HALF_W);
        glTexCoord2f(1.0f, 1.5f); glVertex3f(CX, peakY, CZ - HALF_W);

        glNormal3f(0.0f, 0.0f, 1.0f);
        glTexCoord2f(2.0f, 0.0f); glVertex3f(CX + HALF_W, WALL_H, CZ + HALF_W);
        glTexCoord2f(0.0f, 0.0f); glVertex3f(CX - HALF_W, WALL_H, CZ + HALF_W);
        glTexCoord2f(1.0f, 1.5f); glVertex3f(CX, peakY, CZ + HALF_W);
        glEnd();

        glColor3f(0.32f, 0.20f, 0.11f);
        drawBox(CX - 0.22f, peakY - 0.06f, zMin - 0.08f, CX + 0.22f, peakY + 0.28f, zMax + 0.08f);
    }

    void drawInteriorTable(bool textured) {
        if (textured) {
            glColor3f(0.92f, 0.78f, 0.62f);
            drawTexturedBox(CX - 1.6f, 1.2f, CZ + 0.4f, CX + 1.6f, 1.4f, CZ + 2.4f, 1.5f, 1.0f);
            glColor3f(0.65f, 0.48f, 0.32f);
            drawTexturedBox(CX - 1.4f, 0.2f, CZ + 0.6f, CX - 1.1f, 1.2f, CZ + 0.9f, 0.4f, 1.0f);
            drawTexturedBox(CX + 1.1f, 0.2f, CZ + 0.6f, CX + 1.4f, 1.2f, CZ + 0.9f, 0.4f, 1.0f);
            drawTexturedBox(CX - 1.4f, 0.2f, CZ + 1.9f, CX - 1.1f, 1.2f, CZ + 2.2f, 0.4f, 1.0f);
            drawTexturedBox(CX + 1.1f, 0.2f, CZ + 1.9f, CX + 1.4f, 1.2f, CZ + 2.2f, 0.4f, 1.0f);
        }
        else {
            glColor3f(0.56f, 0.38f, 0.22f);
            drawBox(CX - 1.6f, 1.2f, CZ + 0.4f, CX + 1.6f, 1.4f, CZ + 2.4f);
            drawBox(CX - 1.4f, 0.2f, CZ + 0.6f, CX - 1.1f, 1.2f, CZ + 0.9f);
            drawBox(CX + 1.1f, 0.2f, CZ + 0.6f, CX + 1.4f, 1.2f, CZ + 0.9f);
            drawBox(CX - 1.4f, 0.2f, CZ + 1.9f, CX - 1.1f, 1.2f, CZ + 2.2f);
            drawBox(CX + 1.1f, 0.2f, CZ + 1.9f, CX + 1.4f, 1.2f, CZ + 2.2f);
        }
    }

    void drawLampShape() {
        glColor3f(0.22f, 0.20f, 0.18f);
        drawBox(CX - 0.08f, WALL_H - 1.0f, CZ + 1.3f, CX + 0.08f, WALL_H, CZ + 1.5f);
        glColor3f(0.95f, 0.84f, 0.48f);
        drawBox(CX - 0.35f, WALL_H - 1.6f, CZ + 1.05f, CX + 0.35f, WALL_H - 1.0f, CZ + 1.75f);
    }

    void drawFishingNet() {
        // ???? ??? ?????? ??? ?????? ??????? ?????? ?? ??? ????? ?????? ???? ???????
        const float wallX = CX - HALF_W + 0.55f;
        const float yStart = 1.6f;
        const float yEnd = 4.8f;
        const float zStart = CZ - 2.2f;
        const float zEnd = CZ + 2.2f;
        const int   rows = 8;
        const int   cols = 10;
        const float sagMax = 0.45f;

        glPushAttrib(GL_ENABLE_BIT | GL_LINE_BIT | GL_POINT_BIT);
        glDisable(GL_TEXTURE_2D);
        glDisable(GL_LIGHTING);

        // 1) ??? ???? ???? ??????
        glColor3f(0.45f, 0.32f, 0.18f);
        glLineWidth(3.0f);
        glBegin(GL_LINES);
        glVertex3f(wallX, yEnd + 0.12f, zStart);
        glVertex3f(wallX, yEnd + 0.12f, zEnd);
        glEnd();

        // 2) ???? ?????? ??????/????? ???? ??? ??????
        glColor3f(0.82f, 0.74f, 0.55f);
        glLineWidth(1.5f);

        for (int i = 0; i <= rows; ++i) {
            float v = (float)i / (float)rows;
            float y = yStart + (yEnd - yStart) * v;
            float rowSag = sagMax * (1.0f - 0.6f * v);

            glBegin(GL_LINE_STRIP);
            for (int j = 0; j <= cols; ++j) {
                float u = (float)j / (float)cols;
                float z = zStart + (zEnd - zStart) * u;
                float arch = 4.0f * u * (1.0f - u);
                glVertex3f(wallX + rowSag * arch, y, z);
            }
            glEnd();
        }

        for (int j = 0; j <= cols; ++j) {
            float u = (float)j / (float)cols;
            float z = zStart + (zEnd - zStart) * u;
            float arch = 4.0f * u * (1.0f - u);

            glBegin(GL_LINE_STRIP);
            for (int i = 0; i <= rows; ++i) {
                float v = (float)i / (float)rows;
                float y = yStart + (yEnd - yStart) * v;
                float rowSag = sagMax * (1.0f - 0.6f * v);
                glVertex3f(wallX + rowSag * arch, y, z);
            }
            glEnd();
        }

        // 3) ??? ????? ??? ?????????
        glColor3f(0.65f, 0.55f, 0.35f);
        glPointSize(3.5f);
        glBegin(GL_POINTS);
        for (int i = 0; i <= rows; i += 2) {
            float v = (float)i / (float)rows;
            float y = yStart + (yEnd - yStart) * v;
            float rowSag = sagMax * (1.0f - 0.6f * v);
            for (int j = 0; j <= cols; j += 2) {
                float u = (float)j / (float)cols;
                float z = zStart + (zEnd - zStart) * u;
                float arch = 4.0f * u * (1.0f - u);
                glVertex3f(wallX + rowSag * arch, y, z);
            }
        }
        glEnd();

        // 4) ?????? ????? ?????? ??? ?????? ???????
        const int floatCount = 4;
        for (int k = 0; k < floatCount; ++k) {
            float t = (float)(k + 1) / (float)(floatCount + 1);
            float z = zStart + (zEnd - zStart) * t;
            float arch = 4.0f * t * (1.0f - t);
            float x = wallX + sagMax * arch;
            float y = yStart - 0.08f;

            glPushMatrix();
            glTranslatef(x, y, z);
            glColor3f(0.95f, 0.55f, 0.15f);
            GLUquadric* q = gluNewQuadric();
            if (q) {
                gluSphere(q, 0.09f, 10, 10);
                gluDeleteQuadric(q);
            }
            glPopMatrix();
        }

        glPopAttrib();
    }

    void drawSignPlateFrontBack(float minX, float minY, float minZ, float maxX, float maxY, float maxZ,
        GLuint texId, bool hasTex) {
        const float border = 0.14f;
        glDisable(GL_TEXTURE_2D);
        glColor3f(0.26f, 0.16f, 0.08f);
        drawBox(minX - border, maxY, minZ - 0.05f, maxX + border, maxY + border, maxZ + 0.05f);
        drawBox(minX - border, minY - border, minZ - 0.05f, maxX + border, minY, maxZ + 0.05f);
        drawBox(minX - border, minY, minZ - 0.05f, minX, maxY, maxZ + 0.05f);
        drawBox(maxX, minY, minZ - 0.05f, maxX + border, maxY, maxZ + 0.05f);

        if (hasTex && texId != 0) {
            glEnable(GL_TEXTURE_2D);
            glBindTexture(GL_TEXTURE_2D, texId);
            glColor3f(1.0f, 1.0f, 1.0f);

            glBegin(GL_QUADS);
            // ????? (+Z) — ??? ???? ???
            glNormal3f(0.0f, 0.0f, 1.0f);
            glTexCoord2f(1.0f, 1.0f); glVertex3f(minX, minY, maxZ + 0.01f);
            glTexCoord2f(0.0f, 1.0f); glVertex3f(maxX, minY, maxZ + 0.01f);
            glTexCoord2f(0.0f, 0.0f); glVertex3f(maxX, maxY, maxZ + 0.01f);
            glTexCoord2f(1.0f, 0.0f); glVertex3f(minX, maxY, maxZ + 0.01f);


            // ???? (-Z)
            glNormal3f(0.0f, 0.0f, -1.0f);
            glTexCoord2f(0.0f, 1.0f); glVertex3f(maxX, minY, minZ - 0.01f);
            glTexCoord2f(1.0f, 1.0f); glVertex3f(minX, minY, minZ - 0.01f);
            glTexCoord2f(1.0f, 0.0f); glVertex3f(minX, maxY, minZ - 0.01f);
            glTexCoord2f(0.0f, 0.0f); glVertex3f(maxX, maxY, minZ - 0.01f);
            glEnd();


            glBindTexture(GL_TEXTURE_2D, 0);
            glDisable(GL_TEXTURE_2D);
        }
        else {
            glColor3f(0.68f, 0.56f, 0.38f);
            drawBox(minX, minY, minZ, maxX, maxY, maxZ);
        }
    }

    void drawSigns() {
        if (!g_externalSignLoaded) {
            createProceduralSignTexture();
        }

        // ???? ?????? ??? ?????? ?????? (???????)
        drawSignPlateFrontBack(CX - 1.8f, 2.6f, CZ + HALF_W - 0.62f,
            CX + 1.8f, 3.8f, CZ + HALF_W - 0.48f,
            g_signTex, g_signTexReady);

        // ???? ?????? ??? ???? ????? ??????? (JELLYFISH FIELDS)
        float signZ = CZ - HALF_W - 9.4f;
        glDisable(GL_TEXTURE_2D);
        glColor3f(0.30f, 0.19f, 0.10f);
        drawBox(CX - 3.95f, 0.0f, signZ - 0.15f,
            CX - 3.65f, 2.75f, signZ + 0.15f);

        GLuint outTex = g_signOutTexReady ? g_signOutTex : g_signTex;
        bool hasOutTex = g_signOutTexReady ? true : g_signTexReady;

        drawSignPlateFrontBack(CX - 5.0f, 1.75f, signZ - 0.18f,
            CX - 2.6f, 2.75f, signZ + 0.18f,
            outTex, hasOutTex);
    }

    void drawCoralBranchCluster(float x, float y, float z, float upX, float upY, float scale, int seed, GLUquadric* quad) {
        (void)upY;
        glPushMatrix();
        glTranslatef(x, y, z);

        glPushMatrix();
        glScalef(1.2f, 0.65f, 1.1f);
        if (seed % 3 == 0)      glColor3f(0.56f, 0.42f, 0.72f);
        else if (seed % 3 == 1) glColor3f(0.86f, 0.48f, 0.36f);
        else                    glColor3f(0.84f, 0.54f, 0.68f);
        gluSphere(quad, 0.48 * scale, 12, 10);
        glPopMatrix();

        const float branchAngles[4][2] = {
            { -28.0f,  15.0f },
            {  24.0f, -12.0f },
            {   8.0f,  28.0f },
            { -12.0f, -24.0f }
        };
        glColor3f(0.90f, 0.58f, 0.62f);
        for (int i = 0; i < 4; ++i) {
            glPushMatrix();
            glTranslatef(upX * 0.15f, 0.1f, 0.0f);
            glRotatef(branchAngles[i][0], 0.0f, 0.0f, 1.0f);
            glRotatef(branchAngles[i][1], 1.0f, 0.0f, 0.0f);
            glRotatef(-90.0f, 1.0f, 0.0f, 0.0f);
            gluCylinder(quad, 0.11 * scale, 0.03 * scale, 0.85 * scale, 7, 1);
            glPopMatrix();
        }

        glPopMatrix();
    }

    void drawSingleArch(float centerX, float centerZ, float radius, float tubeRadius, float rotYDeg) {
        const int archSegs = 44;
        const int ringSegs = 14;

        GLUquadric* quad = gluNewQuadric();
        gluQuadricNormals(quad, GLU_SMOOTH);

        glPushMatrix();
        glTranslatef(centerX, 0.0f, centerZ);
        glRotatef(rotYDeg, 0.0f, 1.0f, 0.0f);

        for (int i = 0; i < archSegs; ++i) {
            float t0 = (float)i / (float)archSegs;
            float t1 = (float)(i + 1) / (float)archSegs;
            float a0 = PI * t0;
            float a1 = PI * t1;

            float c0x = -cosf(a0) * radius;
            float c0y = sinf(a0) * radius;
            float c1x = -cosf(a1) * radius;
            float c1y = sinf(a1) * radius;

            float nx0 = -cosf(a0), ny0 = sinf(a0);
            float nx1 = -cosf(a1), ny1 = sinf(a1);

            float baseFlare = 1.0f + 0.35f * powf(fabsf(cosf(a0)), 1.6f);
            float coralMix = 0.5f + 0.5f * sinf(a0 * 3.0f);
            glColor3f(0.72f + 0.20f * coralMix,
                0.56f + 0.14f * (1.0f - coralMix),
                0.58f + 0.16f * coralMix);

            glBegin(GL_QUAD_STRIP);
            for (int j = 0; j <= ringSegs; ++j) {
                float phi = 2.0f * PI * (float)j / (float)ringSegs;
                float cp = cosf(phi);
                float sp = sinf(phi);

                float bump0 = 1.0f + 0.18f * sinf(phi * 3.0f + a0 * 7.0f);
                float bump1 = 1.0f + 0.18f * sinf(phi * 3.0f + a1 * 7.0f);
                float r0 = tubeRadius * baseFlare * bump0;
                float r1 = tubeRadius * baseFlare * bump1;

                glNormal3f(nx0 * cp, ny0 * cp, sp);
                glTexCoord2f(t0 * 5.0f, (float)j / (float)ringSegs * 2.0f);
                glVertex3f(c0x + nx0 * cp * r0, c0y + ny0 * cp * r0, sp * r0);

                glNormal3f(nx1 * cp, ny1 * cp, sp);
                glTexCoord2f(t1 * 5.0f, (float)j / (float)ringSegs * 2.0f);
                glVertex3f(c1x + nx1 * cp * r1, c1y + ny1 * cp * r1, sp * r1);
            }
            glEnd();

            if (i % 6 == 2 || i % 9 == 0) {
                float len = sqrtf(nx0 * nx0 + ny0 * ny0);
                float ux = (len > 0.0001f) ? nx0 / len : 0.0f;
                float uy = (len > 0.0001f) ? ny0 / len : 1.0f;
                float rSurf = tubeRadius * baseFlare * 0.95f;

                float px = c0x + ux * rSurf;
                float py = c0y + uy * rSurf;
                float pz = ((i % 2 == 0) ? 0.25f : -0.20f) * tubeRadius;

                drawCoralBranchCluster(px, py, pz, ux, uy, (i % 12 == 0) ? 1.25f : 0.95f, i, quad);
            }
        }

        glPopMatrix();
        gluDeleteQuadric(quad);
    }
}

void JellyfishFieldsZone::drawWoodenBridgeGeometry() {
    const int plankCount = 10;
    const float startZ = CZ - HALF_W - 0.52f;
    const float stepZ = 1.02f;

    float plankZ[plankCount];
    float plankY[plankCount];

    glColor3f(1.05f, 0.94f, 0.82f);
    for (int i = 0; i < plankCount; ++i) {
        plankZ[i] = startZ - i * stepZ;
        plankY[i] = sinf(PI * (float)i / (float)(plankCount - 1)) * 0.55f;

        drawTexturedBox(CX - 2.15f, plankY[i], plankZ[i] - 0.44f,
            CX + 2.15f, plankY[i] + 0.26f, plankZ[i] + 0.44f, 2.0f, 0.5f);

        if (i == 0 || i == 3 || i == 6 || i == 9) {
            drawTexturedBox(CX - 2.28f, plankY[i] - 0.2f, plankZ[i] - 0.14f,
                CX - 2.00f, plankY[i] + 1.28f, plankZ[i] + 0.14f, 0.4f, 1.5f);
            drawTexturedBox(CX + 2.00f, plankY[i] - 0.2f, plankZ[i] - 0.14f,
                CX + 2.28f, plankY[i] + 1.28f, plankZ[i] + 0.14f, 0.4f, 1.5f);
        }
    }

    glColor3f(0.76f, 0.58f, 0.40f);
    for (int i = 0; i < plankCount - 1; ++i) {
        drawRailSegment(CX - 2.14f, plankY[i] + 1.08f, plankZ[i],
            plankY[i + 1] + 1.08f, plankZ[i + 1], 0.10f);
        drawRailSegment(CX + 2.14f, plankY[i] + 1.08f, plankZ[i],
            plankY[i + 1] + 1.08f, plankZ[i + 1], 0.10f);
    }
}

void JellyfishFieldsZone::drawCoralArchesGeometry() {
    // ??? ???? ????? ?????? ????? ?????? ?? ??????
    drawSingleArch(CX - 14.5f, CZ + 0.5f, 5.1f, 0.92f, 5.0f);

    // ??? ???? ????? ??? ????? ?????? ?????? ??????? ?? ??????
    drawSingleArch(CX + 12.2f, CZ + 2.8f, 4.6f, 0.88f, -6.0f);
}

void JellyfishFieldsZone::drawSeaweedAndAnemonesGeometry() {
    // ????? ?????? ?? ????? ????? ??? ?? ???? ??????? ?? ??????
    const float spots[7][2] = {
        { CX - 5.2f,  CZ - 8.2f  },
        { CX + 5.2f,  CZ - 8.6f  },
        { CX + 8.8f,  CZ - 1.5f  },
        { CX - 9.4f,  CZ + 4.2f  },
        { CX - 15.0f, CZ - 5.5f  },
        { CX - 9.6f,  CZ + 11.2f },
        { CX + 7.8f,  CZ + 10.6f }
    };

    GLUquadric* quad = gluNewQuadric();
    gluQuadricNormals(quad, GLU_SMOOTH);

    for (int i = 0; i < 7; ++i) {
        float x = spots[i][0];
        float z = spots[i][1];

        glPushMatrix();
        glTranslatef(x, 0.30f, z);
        glScalef(1.25f, 0.48f, 1.25f);
        glColor3f(0.76f, 0.44f, 0.62f);
        gluSphere(quad, 0.90, 14, 10);
        glPopMatrix();

        const int tentCount = 14;
        for (int k = 0; k < tentCount; ++k) {
            float ang = (2.0f * PI * k) / tentCount + (i * 0.35f);
            float ringR = (k % 2 == 0) ? 0.48f : 0.24f;
            float len = (k % 2 == 0) ? 1.15f : 0.85f;
            float tilt = (k % 2 == 0) ? -34.0f : -16.0f;

            if (k % 3 == 0) glColor3f(0.92f, 0.66f, 0.80f);
            else if (k % 3 == 1) glColor3f(0.96f, 0.56f, 0.52f);
            else glColor3f(0.68f, 0.52f, 0.84f);

            glPushMatrix();
            glTranslatef(x + cosf(ang) * ringR, 0.45f, z + sinf(ang) * ringR);
            glRotatef(tilt, cosf(ang), 0.0f, sinf(ang));
            glRotatef(-90.0f, 1.0f, 0.0f, 0.0f);
            gluCylinder(quad, 0.11, 0.03, len, 7, 1);
            glPopMatrix();
        }

        const float bladeOffsets[5][3] = {
            { -1.25f,  0.65f,  1.9f },
            { -0.95f,  0.85f,  1.4f },
            { -1.35f,  0.35f,  1.6f },
            {  1.10f, -0.55f,  2.1f },
            {  1.30f, -0.25f,  1.5f }
        };
        for (int b = 0; b < 5; ++b) {
            glColor3f(0.14f + 0.04f * b, 0.48f + 0.06f * b, 0.28f + 0.03f * b);
            glPushMatrix();
            glTranslatef(x + bladeOffsets[b][0], 0.0f, z + bladeOffsets[b][1]);
            glRotatef((b % 2 == 0 ? 12.0f : -12.0f), 0.0f, 0.0f, 1.0f);
            glRotatef(-90.0f, 1.0f, 0.0f, 0.0f);
            gluCylinder(quad, 0.09, 0.02, bladeOffsets[b][2], 7, 1);
            glPopMatrix();
        }
    }

    gluDeleteQuadric(quad);
}

void JellyfishFieldsZone::buildDisplayLists() {
    m_bridgeList = glGenLists(1);
    glNewList(m_bridgeList, GL_COMPILE);
    drawWoodenBridgeGeometry();
    glEndList();

    m_archesList = glGenLists(1);
    glNewList(m_archesList, GL_COMPILE);
    drawCoralArchesGeometry();
    glEndList();

    m_floraList = glGenLists(1);
    glNewList(m_floraList, GL_COMPILE);
    drawSeaweedAndAnemonesGeometry();
    glEndList();

    m_listsReady = true;
}

void JellyfishFieldsZone::init(TextureManager& texMgr, CameraCollision& cam) {
    m_listsReady = false;
    g_externalSignLoaded = false;
    g_signOutTexReady = false;

    bool okWood = texMgr.loadBMP("jf_wood", "assets/textures/jf_wood.bmp");
    bool okRoof = texMgr.loadBMP("jf_roof", "assets/textures/jf_roof.bmp");
    bool okRock = texMgr.loadBMP("jf_rock", "assets/textures/jf_rock.bmp");
    bool okCoral = texMgr.loadBMP("jf_coral", "assets/textures/jf_coral.bmp");

    m_texWood = okWood ? texMgr.get("jf_wood") : 0;
    m_texRoof = okRoof ? texMgr.get("jf_roof") : 0;
    m_texRock = okRock ? texMgr.get("jf_rock") : 0;
    m_texCoral = okCoral ? texMgr.get("jf_coral") : 0;

    bool okSign = texMgr.loadBMP("jf_sign", "assets/textures/jf_sign.bmp");
    if (okSign && texMgr.get("jf_sign") != 0) {
        g_signTex = texMgr.get("jf_sign");
        g_signTexReady = true;
        g_externalSignLoaded = true;
    }

    bool okSignOut = texMgr.loadBMP("jf_sign_out", "assets/textures/jf_sign_out.bmp");
    if (okSignOut && texMgr.get("jf_sign_out") != 0) {
        g_signOutTex = texMgr.get("jf_sign_out");
        g_signOutTexReady = true;
    }

    m_texturesReady = (okWood && okRoof && okRock &&
        m_texWood != 0 && m_texRoof != 0 && m_texRock != 0);

    const float t = 0.4f;
    cam.addCollider(CX - HALF_W, 0.0f, CZ + HALF_W - t, CX + HALF_W, WALL_H, CZ + HALF_W);
    cam.addCollider(CX - HALF_W, 0.0f, CZ - HALF_W, CX - HALF_W + t, WALL_H, CZ + HALF_W);
    cam.addCollider(CX + HALF_W - t, 0.0f, CZ - HALF_W, CX + HALF_W, WALL_H, CZ + HALF_W);

    float frontZMin = CZ - HALF_W;
    float frontZMax = frontZMin + t;
    cam.addCollider(CX - HALF_W, 0.0f, frontZMin, CX - DOOR_HALF_W, WALL_H, frontZMax);
    cam.addCollider(CX + DOOR_HALF_W, 0.0f, frontZMin, CX + HALF_W, WALL_H, frontZMax);
    cam.addCollider(CX - DOOR_HALF_W, DOOR_H, frontZMin, CX + DOOR_HALF_W, WALL_H, frontZMax);

    buildDisplayLists();
}

void JellyfishFieldsZone::update(float dt) {
    (void)dt;
}

void JellyfishFieldsZone::draw() {
    glPushMatrix();
    glPushAttrib(GL_ENABLE_BIT | GL_TEXTURE_BIT);
    glDisable(GL_BLEND);

    const float t = 0.4f;
    float frontZ = CZ - HALF_W;
    float backZ = CZ + HALF_W;

    if (m_texturesReady) {
        glEnable(GL_TEXTURE_2D);

        glBindTexture(GL_TEXTURE_2D, m_texRock);
        glColor3f(0.95f, 0.95f, 0.95f);
        drawTexturedBox(CX - HALF_W - 0.12f, 0.0f, frontZ - 0.12f, CX + HALF_W + 0.12f, 0.95f, backZ + 0.12f, 3.0f, 0.8f);

        glBindTexture(GL_TEXTURE_2D, m_texWood);

        glColor3f(0.82f, 0.70f, 0.58f);
        drawTexturedBox(CX - HALF_W, 0.0f, frontZ, CX + HALF_W, 0.2f, backZ, 3.0f, 3.0f);

        glColor3f(1.12f, 1.02f, 0.90f);
        drawTexturedBox(CX - HALF_W, 0.95f, backZ - t, CX + HALF_W, WALL_H, backZ, 3.0f, 1.8f);
        drawTexturedBox(CX - HALF_W, 0.95f, frontZ, CX - HALF_W + t, WALL_H, backZ, 3.0f, 1.8f);
        drawTexturedBox(CX + HALF_W - t, 0.95f, frontZ, CX + HALF_W, WALL_H, backZ, 3.0f, 1.8f);

        drawTexturedBox(CX - HALF_W, 0.95f, frontZ, CX - DOOR_HALF_W, WALL_H, frontZ + t, 1.5f, 1.8f);
        drawTexturedBox(CX + DOOR_HALF_W, 0.95f, frontZ, CX + HALF_W, WALL_H, frontZ + t, 1.5f, 1.8f);
        drawTexturedBox(CX - DOOR_HALF_W, DOOR_H, frontZ, CX + DOOR_HALF_W, WALL_H, frontZ + t, 1.5f, 0.8f);

        glColor3f(0.52f, 0.36f, 0.22f);
        drawTexturedBox(CX - DOOR_HALF_W - 0.22f, 0.0f, frontZ - 0.16f, CX - DOOR_HALF_W, DOOR_H, frontZ + t + 0.16f, 0.5f, 2.0f);
        drawTexturedBox(CX + DOOR_HALF_W, 0.0f, frontZ - 0.16f, CX + DOOR_HALF_W + 0.22f, DOOR_H, frontZ + t + 0.16f, 0.5f, 2.0f);
        drawTexturedBox(CX - DOOR_HALF_W - 0.22f, DOOR_H, frontZ - 0.16f, CX + DOOR_HALF_W + 0.22f, DOOR_H + 0.22f, frontZ + t + 0.16f, 1.5f, 0.3f);
        drawBox(CX - DOOR_HALF_W, 0.0f, frontZ - 0.08f, CX + DOOR_HALF_W, 0.14f, frontZ + t + 0.08f);

        drawInteriorTable(true);

        glBindTexture(GL_TEXTURE_2D, m_texRoof);
        drawPitchedRoof(true);
    }
    else {
        glDisable(GL_TEXTURE_2D);

        glColor3f(0.45f, 0.45f, 0.48f);
        drawBox(CX - HALF_W - 0.12f, 0.0f, frontZ - 0.12f, CX + HALF_W + 0.12f, 0.95f, backZ + 0.12f);

        glColor3f(0.48f, 0.34f, 0.22f);
        drawBox(CX - HALF_W, 0.0f, frontZ, CX + HALF_W, 0.2f, backZ);

        glColor3f(0.72f, 0.56f, 0.38f);
        drawBox(CX - HALF_W, 0.95f, backZ - t, CX + HALF_W, WALL_H, backZ);
        drawBox(CX - HALF_W, 0.95f, frontZ, CX - HALF_W + t, WALL_H, backZ);
        drawBox(CX + HALF_W - t, 0.95f, frontZ, CX + HALF_W, WALL_H, backZ);

        drawBox(CX - HALF_W, 0.95f, frontZ, CX - DOOR_HALF_W, WALL_H, frontZ + t);
        drawBox(CX + DOOR_HALF_W, 0.95f, frontZ, CX + HALF_W, WALL_H, frontZ + t);
        drawBox(CX - DOOR_HALF_W, DOOR_H, frontZ, CX + DOOR_HALF_W, WALL_H, frontZ + t);

        glColor3f(0.35f, 0.22f, 0.12f);
        drawBox(CX - DOOR_HALF_W - 0.22f, 0.0f, frontZ - 0.16f, CX - DOOR_HALF_W, DOOR_H, frontZ + t + 0.16f);
        drawBox(CX + DOOR_HALF_W, 0.0f, frontZ - 0.16f, CX + DOOR_HALF_W + 0.22f, DOOR_H, frontZ + t + 0.16f);

        drawInteriorTable(false);
        drawPitchedRoof(false);
    }

    glDisable(GL_TEXTURE_2D);
    drawPorthole(CX - HALF_W - 0.02f, 3.3f, CZ, -90.0f);
    drawPorthole(CX + HALF_W + 0.02f, 3.3f, CZ, 90.0f);

    drawLampShape();
    drawFishingNet();
    drawSigns();

    if (m_listsReady) {
        if (m_texturesReady) {
            glEnable(GL_TEXTURE_2D);
            glBindTexture(GL_TEXTURE_2D, m_texWood);
        }
        glCallList(m_bridgeList);

        if (m_texturesReady) {
            glBindTexture(GL_TEXTURE_2D, (m_texCoral != 0) ? m_texCoral : m_texRock);
        }
        glCallList(m_archesList);

        glDisable(GL_TEXTURE_2D);
        glCallList(m_floraList);
    }

    glBindTexture(GL_TEXTURE_2D, 0);
    glPopAttrib();
    glPopMatrix();
}