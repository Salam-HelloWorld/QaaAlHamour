#include "KrustyKrabZone.h"
#include <windows.h>
#include <gl/GL.h>
#include <cmath>

namespace {
    const float PI = 3.14159265f;

    // „Êﬁ⁄ Ê√»⁄«œ «·„ÿ⁄„ ›Ì «·—»⁄ «·À«‰Ì (X > 0, Z < 0)
    const float CX = 24.0f;
    const float CZ = -25.0f;
    const float W  = 18.0f;
    const float D  = 16.0f;
    const float H  = 5.2f;
    const float R  = D * 0.5f;

    // › Õ… «·»«» «·—∆Ì”Ì «·⁄—Ì÷ (‰’› «·⁄—÷ = 1.9m => «·⁄—÷ «·ﬂ·Ì 3.8m)
    const float DOOR_HALF_W = 1.9f;

    //  Õﬂ„ „” ﬁ· ·»«» «·„ÿ⁄„ (K) Ê»«» «·„ÿ»Œ (M)
    float mainDoorAngle    = 0.0f;
    bool  mainDoorOpen     = false;
    bool  kWasDown         = false;

    float kitchenDoorAngle = 0.0f;
    bool  kitchenDoorOpen  = false;
    bool  mWasDown         = false;

    TextureManager* gTexMgr    = nullptr;
    bool            hasWoodTex = false;
    bool            hasSandTex = false;
	float gAlpha = 1.0f;
    void setMaterial(float r, float g, float b, float spec = 0.15f, float shine = 16.0f, float alpha = 1.0f) {
		alpha *= gAlpha;
        GLfloat amb[4]  = { r * 0.45f, g * 0.45f, b * 0.45f, alpha };
        GLfloat diff[4] = { r, g, b, alpha };
        GLfloat spc[4]  = { spec, spec, spec, alpha };
        glMaterialfv(GL_FRONT_AND_BACK, GL_AMBIENT, amb);
        glMaterialfv(GL_FRONT_AND_BACK, GL_DIFFUSE, diff);
        glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, spc);
        glMaterialf(GL_FRONT_AND_BACK, GL_SHININESS, shine);
        glColor4f(r, g, b, alpha);
    }

    void bindWoodFloorTexture(bool enable) {
        if (enable && hasWoodTex && gTexMgr != nullptr) {
            glEnable(GL_TEXTURE_2D);
            gTexMgr->bind("wood_floor");
            glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);
        } else {
            glDisable(GL_TEXTURE_2D);
        }
    }

    void drawBox(float sx, float sy, float sz, float uTile = 1.0f, float vTile = 1.0f) {
        float hx = sx * 0.5f, hy = sy * 0.5f, hz = sz * 0.5f;
        glBegin(GL_QUADS);
            glNormal3f(0, 0, 1);
            glTexCoord2f(0, 0);         glVertex3f(-hx, -hy,  hz);
            glTexCoord2f(uTile, 0);     glVertex3f( hx, -hy,  hz);
            glTexCoord2f(uTile, vTile); glVertex3f( hx,  hy,  hz);
            glTexCoord2f(0, vTile);     glVertex3f(-hx,  hy,  hz);

            glNormal3f(0, 0, -1);
            glTexCoord2f(0, 0);         glVertex3f( hx, -hy, -hz);
            glTexCoord2f(uTile, 0);     glVertex3f(-hx, -hy, -hz);
            glTexCoord2f(uTile, vTile); glVertex3f(-hx,  hy, -hz);
            glTexCoord2f(0, vTile);     glVertex3f( hx,  hy, -hz);

            glNormal3f(1, 0, 0);
            glTexCoord2f(0, 0);         glVertex3f( hx, -hy,  hz);
            glTexCoord2f(uTile, 0);     glVertex3f( hx, -hy, -hz);
            glTexCoord2f(uTile, vTile); glVertex3f( hx,  hy, -hz);
            glTexCoord2f(0, vTile);     glVertex3f( hx,  hy,  hz);

            glNormal3f(-1, 0, 0);
            glTexCoord2f(0, 0);         glVertex3f(-hx, -hy, -hz);
            glTexCoord2f(uTile, 0);     glVertex3f(-hx, -hy,  hz);
            glTexCoord2f(uTile, vTile); glVertex3f(-hx,  hy,  hz);
            glTexCoord2f(0, vTile);     glVertex3f(-hx,  hy, -hz);

            glNormal3f(0, 1, 0);
            glTexCoord2f(0, 0);         glVertex3f(-hx,  hy,  hz);
            glTexCoord2f(uTile, 0);     glVertex3f( hx,  hy,  hz);
            glTexCoord2f(uTile, vTile); glVertex3f( hx,  hy, -hz);
            glTexCoord2f(0, vTile);     glVertex3f(-hx,  hy, -hz);

            glNormal3f(0, -1, 0);
            glTexCoord2f(0, 0);         glVertex3f(-hx, -hy, -hz);
            glTexCoord2f(uTile, 0);     glVertex3f( hx, -hy, -hz);
            glTexCoord2f(uTile, vTile); glVertex3f( hx, -hy,  hz);
            glTexCoord2f(0, vTile);     glVertex3f(-hx, -hy,  hz);
        glEnd();
    }

    void drawCylinder(float rBottom, float rTop, float height, int segs = 16) {
        glBegin(GL_QUAD_STRIP);
        for (int i = 0; i <= segs; ++i) {
            float a = (float)i / (float)segs * 2.0f * PI;
            float nx = cosf(a), nz = sinf(a);
            glNormal3f(nx, 0.1f, nz);
            glVertex3f(nx * rBottom, 0.0f, nz * rBottom);
            glVertex3f(nx * rTop, height, nz * rTop);
        }
        glEnd();

        glBegin(GL_TRIANGLE_FAN);
        glNormal3f(0.0f, 1.0f, 0.0f);
        glVertex3f(0.0f, height, 0.0f);
        for (int i = 0; i <= segs; ++i) {
            float a = (float)i / (float)segs * 2.0f * PI;
            glVertex3f(cosf(a) * rTop, height, sinf(a) * rTop);
        }
        glEnd();
    }

    void drawShipWheel(float radius) {
        const int segs = 20;
        float rIn = radius * 0.72f;
        float rOut = radius * 0.92f;

        glBegin(GL_QUAD_STRIP);
        glNormal3f(0.0f, 0.0f, 1.0f);
        for (int i = 0; i <= segs; ++i) {
            float a = (float)i / segs * 2.0f * PI;
            glVertex3f(cosf(a) * rIn,  sinf(a) * rIn,  0.03f);
            glVertex3f(cosf(a) * rOut, sinf(a) * rOut, 0.03f);
        }
        glEnd();

        glPushMatrix();
            glRotatef(90.0f, 1.0f, 0.0f, 0.0f);
            drawCylinder(radius * 0.22f, radius * 0.22f, 0.06f, 12);
        glPopMatrix();

        for (int k = 0; k < 8; ++k) {
            glPushMatrix();
                glRotatef(k * 45.0f, 0.0f, 0.0f, 1.0f);
                glTranslatef(0.0f, radius * 0.55f, 0.03f);
                drawBox(radius * 0.11f, radius * 1.1f, 0.05f);
            glPopMatrix();
        }
    }

    void drawWoodPlankFloor(float xMin, float xMax, float zMin, float zMax, float y,
                            float rBase, float gBase, float bBase, int plankCount) {
        float totalW = xMax - xMin;
        float plankW = totalW / (float)plankCount;
        float gap    = plankW * 0.06f;

        bool useTex = (hasWoodTex && gTexMgr != nullptr);
        bindWoodFloorTexture(useTex);

        for (int i = 0; i < plankCount; ++i) {
            float x0 = xMin + i * plankW + gap * 0.5f;
            float x1 = xMin + (i + 1) * plankW - gap * 0.5f;
            float shade = (i % 3 == 0) ? 1.04f : ((i % 3 == 1) ? 0.96f : 0.90f);

            setMaterial(rBase * shade, gBase * shade, bBase * shade, 0.18f, 18.0f);
            glBegin(GL_QUADS);
                glNormal3f(0.0f, 1.0f, 0.0f);
                glTexCoord2f(0.0f, 0.0f); glVertex3f(x0, y, zMin);
                glTexCoord2f(1.0f, 0.0f); glVertex3f(x1, y, zMin);
                glTexCoord2f(1.0f, 4.0f); glVertex3f(x1, y, zMax);
                glTexCoord2f(0.0f, 4.0f); glVertex3f(x0, y, zMax);
            glEnd();

            if (useTex) glDisable(GL_TEXTURE_2D);
            setMaterial(rBase * 0.45f, gBase * 0.45f, bBase * 0.45f);
            glBegin(GL_QUADS);
                glNormal3f(0.0f, 1.0f, 0.0f);
                glVertex3f(xMin + (i + 1) * plankW - gap * 0.5f, y + 0.005f, zMin);
                glVertex3f(xMin + (i + 1) * plankW + gap * 0.5f, y + 0.005f, zMin);
                glVertex3f(xMin + (i + 1) * plankW + gap * 0.5f, y + 0.005f, zMax);
                glVertex3f(xMin + (i + 1) * plankW - gap * 0.5f, y + 0.005f, zMax);
            glEnd();
            if (useTex) bindWoodFloorTexture(true);
        }

        glDisable(GL_TEXTURE_2D);
    }

    void drawSideWallsWithDiamondNet() {
        float xSides[2] = { -W * 0.5f, W * 0.5f };

        for (int s = 0; s < 2; ++s) {
            float xWall = xSides[s];
            float xNet  = xWall + (s == 0 ? 0.16f : -0.16f);
            float xPost = xWall + (s == 0 ? 0.38f : -0.38f);

            bindWoodFloorTexture(true);
            setMaterial(0.42f, 0.26f, 0.13f);
            glPushMatrix(); glTranslatef(xWall, 0.85f, 0.0f); drawBox(0.55f, 1.1f, D, 6.0f, 1.0f); glPopMatrix();
            glPushMatrix(); glTranslatef(xWall, H - 0.35f, 0.0f); drawBox(0.55f, 0.7f, D, 6.0f, 0.8f); glPopMatrix();
            glDisable(GL_TEXTURE_2D);

            float zPosts[3] = { -4.2f, 0.2f, 4.6f };
            for (int p = 0; p < 3; ++p) {
                setMaterial(0.44f, 0.28f, 0.14f);
                glPushMatrix();
                    glTranslatef(xPost, H * 0.5f, zPosts[p]);
                    drawCylinder(0.24f, 0.22f, H - 0.4f, 12);
                glPopMatrix();

                setMaterial(0.32f, 0.45f, 0.58f);
                glPushMatrix();
                    glTranslatef(xPost, 3.6f, zPosts[p]);
                    drawCylinder(0.27f, 0.27f, 0.32f, 12);
                glPopMatrix();
            }

            setMaterial(0.78f, 0.72f, 0.58f, 0.1f, 8.0f);
            glLineWidth(2.6f);

            float zMin = -D * 0.5f + 0.4f;
            float zMax =  D * 0.5f - 0.4f;
            float yMin = 1.35f;
            float yMax = H - 0.65f;
            float stepZ = 1.25f;

            glBegin(GL_LINES);
            for (float z = zMin - (yMax - yMin); z <= zMax + (yMax - yMin); z += stepZ) {
                float zA0 = z, yA0 = yMin;
                float zA1 = z + (yMax - yMin), yA1 = yMax;
                if (zA0 < zMin) { yA0 += (zMin - zA0); zA0 = zMin; }
                if (zA1 > zMax) { yA1 -= (zA1 - zMax); zA1 = zMax; }
                if (zA0 < zA1 && yA0 < yA1) {
                    glVertex3f(xNet, yA0, zA0);
                    glVertex3f(xNet, yA1, zA1);
                }

                float zB0 = z, yB0 = yMin;
                float zB1 = z - (yMax - yMin), yB1 = yMax;
                if (zB0 > zMax) { yB0 += (zB0 - zMax); zB0 = zMax; }
                if (zB1 < zMin) { yB1 -= (zMin - zB1); zB1 = zMin; }
                if (zB1 < zB0 && yB0 < yB1) {
                    glVertex3f(xNet, yB0, zB0);
                    glVertex3f(xNet, yB1, zB1);
                }
            }
            glEnd();
            glLineWidth(1.0f);

            glEnable(GL_BLEND);
            glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
            setMaterial(0.45f, 0.82f, 0.96f, 0.6f, 48.0f, 0.28f);
            glPushMatrix();
                glTranslatef(xWall, (yMin + yMax) * 0.5f, 0.0f);
                drawBox(0.08f, yMax - yMin, D - 0.6f);
            glPopMatrix();
            glDisable(GL_BLEND);
        }
    }

    void drawSideArchCaps(float archH) {
        const int segs = 24;
        float xSides[2] = { -W * 0.5f, W * 0.5f };
        bindWoodFloorTexture(true);
        setMaterial(0.42f, 0.26f, 0.12f);
        for (int s = 0; s < 2; ++s) {
            float nx = (s == 0) ? -1.0f : 1.0f;
            float xPos = xSides[s];
            glBegin(GL_TRIANGLE_FAN);
                glNormal3f(nx, 0.0f, 0.0f);
                glTexCoord2f(0.5f, 0.5f); glVertex3f(xPos, H + archH * 0.35f, 0.0f);
                for (int i = 0; i <= segs; ++i) {
                    float ang = (float)i / (float)segs * PI;
                    float zPt = cosf(ang) * R;
                    float yPt = H + sinf(ang) * archH;
                    glTexCoord2f(0.5f + zPt / D * 2.0f, (yPt - H) / archH * 2.0f);
                    glVertex3f(xPos, yPt, zPt);
                }
            glEnd();
        }
        glDisable(GL_TEXTURE_2D);
    }

    void drawShipCounter() {
        glPushMatrix();
        glTranslatef(-0.2f, 0.64f, -0.4f);

        const int slices = 12;
        float zStart = -1.25f, zEnd = 1.95f;
        float hBoat = 1.25f;

        for (int i = 0; i < slices; ++i) {
            float t0 = (float)i / slices;
            float t1 = (float)(i + 1) / slices;
            float z0 = zStart + (zEnd - zStart) * t0;
            float z1 = zStart + (zEnd - zStart) * t1;

            float wTop0 = 1.45f * cosf(t0 * PI * 0.46f);
            float wTop1 = 1.45f * cosf(t1 * PI * 0.46f);
            float wBot0 = wTop0 * 0.65f;
            float wBot1 = wTop1 * 0.65f;

            float yTop0 = hBoat + t0 * 0.24f;
            float yTop1 = hBoat + t1 * 0.24f;

            setMaterial(0.96f, 0.96f, 0.98f, 0.3f, 24.0f);
            glBegin(GL_QUADS);
                glNormal3f(0.9f, -0.3f, 0.2f);
                glVertex3f(wBot0, 0.0f,  z0); glVertex3f(wBot1, 0.0f,  z1);
                glVertex3f(wTop1, yTop1, z1); glVertex3f(wTop0, yTop0, z0);

                glNormal3f(-0.9f, -0.3f, 0.2f);
                glVertex3f(-wBot1, 0.0f,  z1); glVertex3f(-wBot0, 0.0f,  z0);
                glVertex3f(-wTop0, yTop0, z0); glVertex3f(-wTop1, yTop1, z1);
            glEnd();

            setMaterial(0.18f, 0.48f, 0.82f, 0.25f, 20.0f);
            glBegin(GL_QUADS);
                glNormal3f(0.0f, 1.0f, 0.0f);
                glVertex3f(-wTop0 - 0.12f, yTop0 + 0.02f, z0); glVertex3f( wTop0 + 0.12f, yTop0 + 0.02f, z0);
                glVertex3f( wTop1 + 0.12f, yTop1 + 0.02f, z1); glVertex3f(-wTop1 - 0.12f, yTop1 + 0.02f, z1);
            glEnd();
        }

        {
            float wTopEnd = 1.45f * cosf(PI * 0.46f);
            float wBotEnd = wTopEnd * 0.65f;
            float yTopEnd = hBoat + 0.24f;
            setMaterial(0.96f, 0.96f, 0.98f, 0.3f, 24.0f);
            glBegin(GL_QUADS);
                glNormal3f(0.0f, 0.0f, 1.0f);
                glVertex3f(-wBotEnd, 0.0f,    zEnd);
                glVertex3f( wBotEnd, 0.0f,    zEnd);
                glVertex3f( wTopEnd, yTopEnd, zEnd);
                glVertex3f(-wTopEnd, yTopEnd, zEnd);
            glEnd();

            glPushMatrix();
                glTranslatef(0.0f, 0.62f, zEnd - 0.15f);
                drawBox(wTopEnd * 1.95f, 1.25f, 0.35f);
            glPopMatrix();
        }

        setMaterial(0.92f, 0.92f, 0.94f);
        glBegin(GL_QUADS);
            glNormal3f(0.0f, 0.0f, -1.0f);
            glVertex3f(-1.45f * 0.65f, 0.0f,  zStart); glVertex3f( 1.45f * 0.65f, 0.0f,  zStart);
            glVertex3f( 1.45f,         hBoat, zStart); glVertex3f(-1.45f,         hBoat, zStart);
        glEnd();

        setMaterial(0.18f, 0.48f, 0.82f);
        glPushMatrix();
            glTranslatef(0.0f, 1.45f, 1.55f);
            drawCylinder(0.08f, 0.07f, 1.35f, 10);
            glTranslatef(0.0f, 0.55f, 0.12f);
            drawShipWheel(0.36f);
        glPopMatrix();

        setMaterial(0.76f, 0.80f, 0.84f, 0.5f, 40.0f);
        glPushMatrix();
            glTranslatef(-0.55f, 1.52f, -0.35f);
            drawBox(0.75f, 0.52f, 0.50f);
        glPopMatrix();

        glPopMatrix();
    }

    void drawDiningTableSet(float tx, float tz, int chairCount, float yawDeg) {
        glPushMatrix();
        glTranslatef(tx, 0.64f, tz);
        glRotatef(yawDeg, 0.0f, 1.0f, 0.0f);

        setMaterial(0.36f, 0.22f, 0.11f);
        drawCylinder(0.28f, 0.22f, 0.85f, 12);

        setMaterial(0.66f, 0.20f, 0.16f, 0.2f, 18.0f);
        glPushMatrix(); glTranslatef(0.0f, 0.85f, 0.0f); drawCylinder(1.02f, 1.02f, 0.14f, 16); glPopMatrix();

        setMaterial(0.92f, 0.78f, 0.22f);
        glPushMatrix(); glTranslatef(0.0f, 0.99f, 0.0f); drawCylinder(0.42f, 0.42f, 0.03f, 12); glPopMatrix();

        float angles[3] = { 0.0f, 125.0f, 240.0f };
        int n = (chairCount < 2) ? 2 : (chairCount > 3 ? 3 : chairCount);
        for (int i = 0; i < n; ++i) {
            float rad = angles[i] * PI / 180.0f;
            glPushMatrix();
                glTranslatef(cosf(rad) * 1.42f, 0.0f, sinf(rad) * 1.42f);
                setMaterial(0.45f, 0.28f, 0.14f);
                drawCylinder(0.32f, 0.36f, 0.54f, 12);
                setMaterial(0.58f, 0.38f, 0.19f);
                glPushMatrix(); glTranslatef(0.0f, 0.54f, 0.0f); drawCylinder(0.38f, 0.38f, 0.06f, 12); glPopMatrix();
            glPopMatrix();
        }
        glPopMatrix();
    }


    void drawKitchenWallAndDoor() {
        float zWall = -3.2f;

        const float kDoorX = -3.80f;
        const float kDoorW = 1.30f;
        const float kDoorRectH = 1.75f;
        const float kArchR = kDoorW * 0.5f;
        const float kDoorY = 0.64f;

        const float winX = -0.20f;
        const float winW = 1.65f;
        const float winH = 0.95f;
        const float winY = 2.85f;
        const float winBottom = winY - winH * 0.5f;
        const float winTop    = winY + winH * 0.5f;

        setMaterial(0.74f, 0.80f, 0.84f);

        glPushMatrix(); glTranslatef(-6.30f, 2.5f, zWall); drawBox(5.0f, 3.8f, 0.35f); glPopMatrix();
        glPushMatrix(); glTranslatef(kDoorX + kDoorW * 0.5f, 3.65f, zWall); drawBox(kDoorW + 0.1f, 1.5f, 0.35f); glPopMatrix();

        {
            const int segs = 16;
            float cxArch = kDoorX + kArchR;
            float cyArch = kDoorY + kDoorRectH;
            glBegin(GL_QUAD_STRIP);
            glNormal3f(0.0f, 0.0f, 1.0f);
            for (int i = 0; i <= segs; ++i) {
                float a = (float)i / segs * PI;
                float x = cxArch - cosf(a) * kArchR;
                float y = cyArch + sinf(a) * kArchR;
                glVertex3f(x, y, zWall + 0.17f);
                glVertex3f(x, cyArch + kArchR + 0.15f, zWall + 0.17f);
            }
            glEnd();
        }

        {
            float x0 = kDoorX + kDoorW;
            float x1 = winX - winW * 0.5f;
            glPushMatrix(); glTranslatef((x0 + x1) * 0.5f, 2.5f, zWall); drawBox(x1 - x0, 3.8f, 0.35f); glPopMatrix();
        }

        glPushMatrix(); glTranslatef(winX, (0.64f + winBottom) * 0.5f, zWall); drawBox(winW, winBottom - 0.64f, 0.35f); glPopMatrix();
        glPushMatrix(); glTranslatef(winX, (winTop + 4.4f) * 0.5f, zWall); drawBox(winW, 4.4f - winTop, 0.35f); glPopMatrix();

        {
            float x0 = winX + winW * 0.5f;
            float x1 = 8.8f;
            glPushMatrix(); glTranslatef((x0 + x1) * 0.5f, 2.5f, zWall); drawBox(x1 - x0, 3.8f, 0.35f); glPopMatrix();
        }

        for (int d = 0; d < 2; ++d) {
            float dx = 3.2f + d * 2.1f;
            setMaterial(0.56f, 0.72f, 0.86f);
            glPushMatrix(); glTranslatef(dx, 1.55f, zWall + 0.19f); drawBox(1.1f, 1.8f, 0.04f); glPopMatrix();
            glBegin(GL_TRIANGLE_FAN);
                glNormal3f(0, 0, 1);
                glVertex3f(dx, 2.45f, zWall + 0.21f);
                for (int i = 0; i <= 14; ++i) {
                    float a = (float)i / 14.0f * PI;
                    glVertex3f(dx + cosf(a) * 0.55f, 2.45f + sinf(a) * 0.55f, zWall + 0.21f);
                }
            glEnd();
        }

        setMaterial(0.18f, 0.48f, 0.82f);
        glPushMatrix(); glTranslatef(winX - winW * 0.5f, winY, zWall + 0.22f); drawBox(0.14f, winH + 0.14f, 0.16f); glPopMatrix();
        glPushMatrix(); glTranslatef(winX + winW * 0.5f, winY, zWall + 0.22f); drawBox(0.14f, winH + 0.14f, 0.16f); glPopMatrix();
        glPushMatrix(); glTranslatef(winX, winTop, zWall + 0.22f); drawBox(winW + 0.24f, 0.14f, 0.16f); glPopMatrix();
        glPushMatrix(); glTranslatef(winX, winBottom, zWall + 0.22f); drawBox(winW + 0.24f, 0.14f, 0.16f); glPopMatrix();

        setMaterial(0.90f, 0.76f, 0.40f);
        glPushMatrix(); glTranslatef(-2.7f, 3.35f, zWall + 0.22f); drawBox(0.85f, 1.05f, 0.08f); glPopMatrix();
        glPushMatrix(); glTranslatef(-1.7f, 3.35f, zWall + 0.22f); drawBox(0.85f, 1.05f, 0.08f); glPopMatrix();

        glPushMatrix();
            glTranslatef(kDoorX, kDoorY, zWall);
            glRotatef(-kitchenDoorAngle, 0.0f, 1.0f, 0.0f);

            setMaterial(0.45f, 0.58f, 0.70f, 0.35f, 28.0f);
            glPushMatrix();
                glTranslatef(kArchR, kDoorRectH * 0.5f, 0.0f);
                drawBox(kDoorW, kDoorRectH, 0.18f);
            glPopMatrix();

            glBegin(GL_TRIANGLE_FAN);
                glNormal3f(0.0f, 0.0f, 1.0f);
                glVertex3f(kArchR, kDoorRectH, 0.09f);
                for (int i = 0; i <= 18; ++i) {
                    float a = (float)i / 18.0f * PI;
                    glVertex3f(kArchR + cosf(a) * kArchR, kDoorRectH + sinf(a) * kArchR, 0.09f);
                }
            glEnd();
            glBegin(GL_TRIANGLE_FAN);
                glNormal3f(0.0f, 0.0f, -1.0f);
                glVertex3f(kArchR, kDoorRectH, -0.09f);
                for (int i = 0; i <= 18; ++i) {
                    float a = (float)i / 18.0f * PI;
                    glVertex3f(kArchR - cosf(a) * kArchR, kDoorRectH + sinf(a) * kArchR, -0.09f);
                }
            glEnd();

            setMaterial(0.24f, 0.44f, 0.68f, 0.25f, 20.0f);
            glPushMatrix();
                glTranslatef(kArchR, kDoorRectH * 0.5f, 0.02f);
                drawBox(kDoorW * 0.78f, kDoorRectH * 0.85f, 0.17f);
            glPopMatrix();

            setMaterial(0.75f, 0.82f, 0.88f, 0.5f, 40.0f);
            glPushMatrix();
                glTranslatef(kArchR, 1.15f, 0.11f);
                drawShipWheel(0.38f);
            glPopMatrix();
        glPopMatrix();

        // --- √—÷Ì… «·„ÿ»Œ «·Œ‘»Ì… «·»‰Ì… «·Ê«”⁄… +  ›«’Ì· «·„ÿ»Œ („⁄ ﬁ·» «·€«“ ··Ì„Ì‰ Ê«·Œ“«‰… ··Ì”«—) ---
        drawWoodPlankFloor(-8.4f, 8.4f, -7.6f, -3.35f, 0.65f, 0.56f, 0.36f, 0.19f, 24);

        glPushMatrix();
        glTranslatef(0.0f, 0.65f, -5.5f);

        // 1. «·€«“ / «·‘Ê«Ì… Ê„ﬂ«‰ «·ÿ»Œ ⁄·Ï «·Ì„Ì‰ (· ﬂÊ‰ „ﬁ«»·… ·„‰ Ì·› Ì„Ì‰ »⁄œ «·»«»)
        setMaterial(0.24f, 0.27f, 0.30f, 0.45f, 32.0f);
        glPushMatrix(); glTranslatef(3.2f, 0.65f, -1.35f); drawBox(3.6f, 1.1f, 1.1f); glPopMatrix();
        setMaterial(0.55f, 0.22f, 0.12f);
        for (int i = 0; i < 3; ++i) {
            glPushMatrix();
                glTranslatef(2.3f + i * 0.9f, 1.26f, -1.35f);
                drawCylinder(0.26f, 0.26f, 0.12f, 10);
            glPopMatrix();
        }

        // 2. ÕÊ÷/≈‰«¡ ›Ì «·„‰ ’› «·Œ·›Ì
        setMaterial(0.32f, 0.34f, 0.36f);
        glPushMatrix(); glTranslatef(0.2f, 0.75f, -1.30f); drawCylinder(0.68f, 0.80f, 0.85f, 14); glPopMatrix();

        // 3. «·Œ“«‰… «·“—ﬁ«¡ «·„ÿÊ¯—… ⁄·Ï «·Ì”«— („ﬁ«»· „ﬂ«‰ «·ÿ»Œ)
        setMaterial(0.18f, 0.38f, 0.66f);
        glPushMatrix(); glTranslatef(-3.4f, 1.25f, -1.45f); drawBox(2.4f, 2.3f, 0.85f); glPopMatrix();

        setMaterial(0.13f, 0.28f, 0.50f);
        glPushMatrix(); glTranslatef(-3.4f, 0.14f, -1.42f); drawBox(2.50f, 0.16f, 0.90f); glPopMatrix();
        glPushMatrix(); glTranslatef(-3.4f, 2.38f, -1.42f); drawBox(2.52f, 0.14f, 0.92f); glPopMatrix();

        setMaterial(0.25f, 0.50f, 0.80f);
        glPushMatrix(); glTranslatef(-3.97f, 1.25f, -1.00f); drawBox(1.10f, 1.92f, 0.08f); glPopMatrix();
        glPushMatrix(); glTranslatef(-2.83f, 1.25f, -1.00f); drawBox(1.10f, 1.92f, 0.08f); glPopMatrix();

        setMaterial(0.11f, 0.23f, 0.42f);
        glPushMatrix(); glTranslatef(-3.40f, 1.25f, -0.95f); drawBox(0.07f, 1.98f, 0.06f); glPopMatrix();

        setMaterial(0.86f, 0.88f, 0.92f, 0.65f, 48.0f);
        glPushMatrix(); glTranslatef(-3.56f, 1.25f, -0.92f); drawBox(0.06f, 0.30f, 0.08f); glPopMatrix();
        glPushMatrix(); glTranslatef(-3.24f, 1.25f, -0.92f); drawBox(0.06f, 0.30f, 0.08f); glPopMatrix();

        // 4. ÿ«Ê·… «·“Ã«Ã«  ⁄·Ï «·Ì„Ì‰ «·Ã«‰»Ì
        setMaterial(0.28f, 0.32f, 0.36f);
        glPushMatrix(); glTranslatef(6.5f, 0.55f, -0.5f); drawBox(1.1f, 0.9f, 2.6f); glPopMatrix();
        const float bottleCols[4][3] = {
            {0.95f, 0.82f, 0.15f}, {0.25f, 0.55f, 0.88f},
            {0.88f, 0.22f, 0.22f}, {0.22f, 0.72f, 0.36f}
        };
        for (int b = 0; b < 4; ++b) {
            setMaterial(bottleCols[b][0], bottleCols[b][1], bottleCols[b][2]);
            glPushMatrix();
                glTranslatef(6.5f, 1.0f, -1.3f + b * 0.52f);
                drawCylinder(0.14f, 0.14f, 0.45f, 10);
            glPopMatrix();
        }

        // 5. «·»—„Ì·«‰ «·Œ‘»Ì«‰ ⁄·Ï Ì”«— «·„ÿ»Œ
        setMaterial(0.48f, 0.30f, 0.15f);
        glPushMatrix(); glTranslatef(-7.2f, 0.0f, -1.35f); drawCylinder(0.48f, 0.50f, 1.1f, 12); glPopMatrix();
        glPushMatrix(); glTranslatef(-6.1f, 0.0f, -1.35f); drawCylinder(0.48f, 0.50f, 1.1f, 12); glPopMatrix();

        glPopMatrix();
    }

    void drawPatioUmbrellaSet(float px, float pz, bool redStripe) {
        glPushMatrix();
        glTranslatef(px, 0.0f, pz);
        setMaterial(0.52f, 0.34f, 0.17f);
        drawCylinder(0.62f, 0.65f, 1.15f, 14);
        setMaterial(0.65f, 0.45f, 0.24f);
        glPushMatrix(); glTranslatef(0.0f, 1.15f, 0.0f); drawCylinder(1.25f, 1.25f, 0.14f, 16); glPopMatrix();
        setMaterial(0.85f, 0.85f, 0.88f, 0.4f, 32.0f);
        drawCylinder(0.07f, 0.07f, 3.4f, 10);

        const int segs = 12;
        for (int i = 0; i < segs; ++i) {
            float a0 = (float)i / segs * 2.0f * PI;
            float a1 = (float)(i + 1) / segs * 2.0f * PI;
            if (i % 2 == 0) setMaterial(redStripe ? 0.85f : 0.18f, redStripe ? 0.18f : 0.45f, redStripe ? 0.18f : 0.85f);
            else            setMaterial(0.95f, 0.92f, 0.82f);
            glBegin(GL_TRIANGLES);
                glNormal3f(cosf((a0 + a1) * 0.5f), 0.7f, sinf((a0 + a1) * 0.5f));
                glVertex3f(0.0f, 3.45f, 0.0f);
                glVertex3f(cosf(a0) * 1.95f, 2.75f, sinf(a0) * 1.95f);
                glVertex3f(cosf(a1) * 1.95f, 2.75f, sinf(a1) * 1.95f);
            glEnd();
        }
        glPopMatrix();
    }

    void drawRopeFence() {
        glDisable(GL_TEXTURE_2D);
        float posts[6][2] = {
            {-12.5f, 12.0f}, {-8.5f, 12.0f}, {-4.5f, 12.0f},
            {  4.5f, 12.0f}, { 8.5f, 12.0f}, {12.5f, 12.0f}
        };
        setMaterial(0.42f, 0.27f, 0.13f);
        for (int i = 0; i < 6; ++i) {
            glPushMatrix(); glTranslatef(posts[i][0], 0.0f, posts[i][1]); drawCylinder(0.22f, 0.24f, 1.35f, 10); glPopMatrix();
        }
        setMaterial(0.76f, 0.68f, 0.48f);
        glLineWidth(3.0f);
        for (int side = 0; side < 2; ++side) {
            int base = side * 3;
            for (int p = 0; p < 2; ++p) {
                float x0 = posts[base + p][0], z0 = posts[base + p][1];
                float x1 = posts[base + p + 1][0];
                glBegin(GL_LINE_STRIP);
                for (int s = 0; s <= 10; ++s) {
                    float t = (float)s / 10.0f;
                    glVertex3f(x0 + (x1 - x0) * t, 1.05f - sinf(t * PI) * 0.22f, z0);
                }
                glEnd();
            }
        }
        glLineWidth(1.0f);
    }

    void drawBuntingFlags() {
        glDisable(GL_TEXTURE_2D);
        float zFront = D * 0.5f + 0.42f;
        float xSpan  = 7.4f;

        setMaterial(0.32f, 0.24f, 0.14f);
        glLineWidth(3.0f);
        glBegin(GL_LINE_STRIP);
        for (int s = 0; s <= 24; ++s) {
            float t = (float)s / 24.0f;
            float x = -xSpan + t * (2.0f * xSpan);
            float y = H + 1.55f - sinf(t * PI) * 0.72f;
            glVertex3f(x, y, zFront);
        }
        glEnd();
        glLineWidth(1.0f);

        const float flagT[5]    = { 0.14f, 0.32f, 0.50f, 0.68f, 0.86f };
        const float flagTilt[5] = { -11.0f, -5.0f, 0.0f, 5.0f, 11.0f };
        const float fw = 1.48f;
        const float fh = 1.18f;

        for (int i = 0; i < 5; ++i) {
            float t = flagT[i];
            float x = -xSpan + t * (2.0f * xSpan);
            float yTop = H + 1.55f - sinf(t * PI) * 0.72f;

            glPushMatrix();
            glTranslatef(x, yTop - fh * 0.5f, zFront + 0.03f);
            glRotatef(flagTilt[i], 0.0f, 0.0f, 1.0f);

            if (i == 0) {
                setMaterial(0.95f, 0.80f, 0.14f);
                drawBox(fw, fh, 0.05f);
                setMaterial(0.84f, 0.16f, 0.16f);
                glPushMatrix(); glTranslatef(0.0f, 0.0f, 0.035f); drawBox(fw * 0.24f, fh * 0.88f, 0.02f); glPopMatrix();
                glPushMatrix(); glTranslatef(0.0f, 0.0f, 0.035f); drawBox(fw * 0.88f, fh * 0.28f, 0.02f); glPopMatrix();
            }
            else if (i == 1) {
                setMaterial(0.95f, 0.80f, 0.14f);
                drawBox(fw, fh, 0.05f);
                setMaterial(0.12f, 0.13f, 0.15f);
                glPushMatrix();
                    glTranslatef(0.0f, 0.0f, 0.032f);
                    glRotatef(90.0f, 1.0f, 0.0f, 0.0f);
                    drawCylinder(0.32f, 0.32f, 0.03f, 18);
                glPopMatrix();
            }
            else if (i == 2) {
                float hx = fw * 0.5f, hy = fh * 0.5f;
                setMaterial(0.95f, 0.96f, 0.97f);
                glBegin(GL_TRIANGLES);
                    glNormal3f(0, 0, 1);
                    glVertex3f(-hx,  hy, 0.03f);
                    glVertex3f( hx,  hy, 0.03f);
                    glVertex3f( hx, -hy, 0.03f);
                glEnd();
                setMaterial(0.16f, 0.34f, 0.66f);
                glBegin(GL_TRIANGLES);
                    glNormal3f(0, 0, 1);
                    glVertex3f(-hx,  hy, 0.03f);
                    glVertex3f( hx, -hy, 0.03f);
                    glVertex3f(-hx, -hy, 0.03f);
                glEnd();
            }
            else if (i == 3) {
                float qw = fw * 0.5f, qh = fh * 0.5f;
                setMaterial(0.84f, 0.18f, 0.18f);
                glPushMatrix(); glTranslatef(-qw * 0.5f,  qh * 0.5f, 0.0f); drawBox(qw, qh, 0.05f); glPopMatrix();
                glPushMatrix(); glTranslatef( qw * 0.5f, -qh * 0.5f, 0.0f); drawBox(qw, qh, 0.05f); glPopMatrix();
                setMaterial(0.95f, 0.96f, 0.97f);
                glPushMatrix(); glTranslatef( qw * 0.5f,  qh * 0.5f, 0.0f); drawBox(qw, qh, 0.05f); glPopMatrix();
                glPushMatrix(); glTranslatef(-qw * 0.5f, -qh * 0.5f, 0.0f); drawBox(qw, qh, 0.05f); glPopMatrix();
            }
            else {
                float hw = fw * 0.5f;
                setMaterial(0.95f, 0.80f, 0.14f);
                glPushMatrix(); glTranslatef(-hw * 0.5f, 0.0f, 0.0f); drawBox(hw, fh, 0.05f); glPopMatrix();
                setMaterial(0.16f, 0.34f, 0.66f);
                glPushMatrix(); glTranslatef( hw * 0.5f, 0.0f, 0.0f); drawBox(hw, fh, 0.05f); glPopMatrix();
            }

            glPopMatrix();
        }
    }

    void drawEnterSign() {
        glDisable(GL_TEXTURE_2D);
        glPushMatrix();
            glTranslatef(3.6f, 0.0f, D * 0.5f + 7.2f);
            glRotatef(-28.0f, 0.0f, 1.0f, 0.0f);

            setMaterial(0.38f, 0.42f, 0.46f, 0.5f, 36.0f);
            drawCylinder(0.10f, 0.10f, 1.95f, 12);

            glPushMatrix();
                glTranslatef(0.0f, 1.72f, 0.0f);

                setMaterial(0.95f, 0.78f, 0.16f, 0.25f, 20.0f);
                glPushMatrix();
                    glTranslatef(0.15f, 0.0f, 0.0f);
                    drawBox(1.55f, 0.68f, 0.12f);
                glPopMatrix();

                glBegin(GL_TRIANGLES);
                    glNormal3f(0, 0, 1);
                    glVertex3f(-0.62f,  0.46f,  0.065f);
                    glVertex3f(-0.62f, -0.46f,  0.065f);
                    glVertex3f(-1.12f,  0.0f,   0.065f);

                    glNormal3f(0, 0, -1);
                    glVertex3f(-0.62f,  0.46f, -0.065f);
                    glVertex3f(-1.12f,  0.0f,  -0.065f);
                    glVertex3f(-0.62f, -0.46f, -0.065f);
                glEnd();

                setMaterial(0.45f, 0.28f, 0.10f);
                glPushMatrix(); glTranslatef(0.15f,  0.34f, 0.0f); drawBox(1.56f, 0.06f, 0.14f); glPopMatrix();
                glPushMatrix(); glTranslatef(0.15f, -0.34f, 0.0f); drawBox(1.56f, 0.06f, 0.14f); glPopMatrix();
                glPushMatrix(); glTranslatef(0.92f,  0.0f,  0.0f); drawBox(0.06f, 0.74f, 0.14f); glPopMatrix();

                setMaterial(0.42f, 0.24f, 0.08f);
                for (int face = -1; face <= 1; face += 2) {
                    float zTxt = face * 0.072f;
                    float lh = 0.34f;
                    float t  = 0.045f;

                    glPushMatrix(); glTranslatef(-0.48f, 0.0f, zTxt); drawBox(t, lh, 0.02f); glPopMatrix();
                    glPushMatrix(); glTranslatef(-0.40f,  0.14f, zTxt); drawBox(0.16f, t, 0.02f); glPopMatrix();
                    glPushMatrix(); glTranslatef(-0.41f,  0.00f, zTxt); drawBox(0.14f, t, 0.02f); glPopMatrix();
                    glPushMatrix(); glTranslatef(-0.40f, -0.14f, zTxt); drawBox(0.16f, t, 0.02f); glPopMatrix();

                    glPushMatrix(); glTranslatef(-0.23f, 0.0f, zTxt); drawBox(t, lh, 0.02f); glPopMatrix();
                    glPushMatrix(); glTranslatef(-0.09f, 0.0f, zTxt); drawBox(t, lh, 0.02f); glPopMatrix();
                    glPushMatrix(); glTranslatef(-0.16f, 0.0f, zTxt); glRotatef(-24.0f, 0, 0, 1); drawBox(t, lh * 1.05f, 0.02f); glPopMatrix();

                    glPushMatrix(); glTranslatef(0.10f, 0.0f, zTxt); drawBox(t, lh, 0.02f); glPopMatrix();
                    glPushMatrix(); glTranslatef(0.10f, 0.14f, zTxt); drawBox(0.20f, t, 0.02f); glPopMatrix();

                    glPushMatrix(); glTranslatef(0.28f, 0.0f, zTxt); drawBox(t, lh, 0.02f); glPopMatrix();
                    glPushMatrix(); glTranslatef(0.36f,  0.14f, zTxt); drawBox(0.16f, t, 0.02f); glPopMatrix();
                    glPushMatrix(); glTranslatef(0.35f,  0.00f, zTxt); drawBox(0.14f, t, 0.02f); glPopMatrix();
                    glPushMatrix(); glTranslatef(0.36f, -0.14f, zTxt); drawBox(0.16f, t, 0.02f); glPopMatrix();

                    glPushMatrix(); glTranslatef(0.54f, 0.0f, zTxt); drawBox(t, lh, 0.02f); glPopMatrix();
                    glPushMatrix(); glTranslatef(0.62f, 0.14f, zTxt); drawBox(0.16f, t, 0.02f); glPopMatrix();
                    glPushMatrix(); glTranslatef(0.62f, 0.01f, zTxt); drawBox(0.16f, t, 0.02f); glPopMatrix();
                    glPushMatrix(); glTranslatef(0.69f, 0.075f, zTxt); drawBox(t, 0.15f, 0.02f); glPopMatrix();
                    glPushMatrix(); glTranslatef(0.63f, -0.08f, zTxt); glRotatef(-32.0f, 0, 0, 1); drawBox(t, 0.20f, 0.02f); glPopMatrix();
                }
            glPopMatrix();
        glPopMatrix();
    }
}

#include <mmsystem.h>
#pragma comment(lib, "winmm.lib")

namespace {
    CameraCollision* gCam = nullptr;
    bool  restPlaying = false;

    float chairPull   = 0.0f;    // „”«›… ”Õ» «·ﬂ—”Ì
    bool  chairsOut   = false;
    bool  cWasDown    = false;

    // ÿ«Ê·… „⁄ ﬂ—«”Ì „ Õ—ﬂ…
    void drawMovingTableSet(float tx, float tz, int chairCount, float yawDeg) {
        glPushMatrix();
        glTranslatef(tx, 0.64f, tz);
        glRotatef(yawDeg, 0.0f, 1.0f, 0.0f);

        setMaterial(0.36f, 0.22f, 0.11f);
        drawCylinder(0.28f, 0.22f, 0.85f, 12);
        setMaterial(0.66f, 0.20f, 0.16f, 0.6f, 60.0f);
        glPushMatrix(); glTranslatef(0.0f, 0.85f, 0.0f); drawCylinder(1.02f, 1.02f, 0.14f, 16); glPopMatrix();
        setMaterial(0.92f, 0.78f, 0.22f);
        glPushMatrix(); glTranslatef(0.0f, 0.99f, 0.0f); drawCylinder(0.42f, 0.42f, 0.03f, 12); glPopMatrix();

        float angles[3] = { 0.0f, 125.0f, 240.0f };
        float dist = 1.42f + chairPull;
        for (int i = 0; i < chairCount; ++i) {
            float rad = angles[i] * PI / 180.0f;
            glPushMatrix();
                glTranslatef(cosf(rad) * dist, 0.0f, sinf(rad) * dist);
                setMaterial(0.45f, 0.28f, 0.14f);
                drawCylinder(0.32f, 0.36f, 0.54f, 12);
                setMaterial(0.58f, 0.38f, 0.19f);
                glPushMatrix(); glTranslatef(0.0f, 0.54f, 0.0f); drawCylinder(0.38f, 0.38f, 0.06f, 12); glPopMatrix();
            glPopMatrix();
        }
        glPopMatrix();
    }

    // ·„⁄… Œ›Ì›…: »ﬁ⁄ ÷Ê¡ ‰«⁄„… ›Êﬁ «·√—÷Ì…
    void drawFloorShine() {
        const float spots[5][2] = {
            {-4.5f, 5.5f}, {4.5f, 5.5f}, {0.0f, 3.5f}, {-3.0f, -1.5f}, {3.0f, -1.5f}
        };

        glPushAttrib(GL_ENABLE_BIT | GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_CURRENT_BIT);
        glDisable(GL_LIGHTING);
        glDisable(GL_TEXTURE_2D);
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE);
        glDepthMask(GL_FALSE);

        for (int s = 0; s < 5; ++s) {
            glBegin(GL_TRIANGLE_FAN);
            glColor4f(1.0f, 1.0f, 0.95f, 0.18f);   // ﬁÊ… «··„⁄…
            glVertex3f(spots[s][0], 0.66f, spots[s][1]);
            glColor4f(1.0f, 1.0f, 0.95f, 0.0f);
            for (int i = 0; i <= 24; ++i) {
                float a = i / 24.0f * 2.0f * PI;
                glVertex3f(spots[s][0] + cosf(a) * 1.7f, 0.66f, spots[s][1] + sinf(a) * 1.7f);
            }
            glEnd();
        }

        glDisable(GL_BLEND);
        glPopAttrib();
    }
}

void KrustyKrabZone::init(TextureManager& texMgr, CameraCollision& cam) {
    gTexMgr = &texMgr;
    gCam = &cam;
    hasWoodTex = (texMgr.get("wood_floor") != 0) ? true : texMgr.loadBMP("wood_floor", "assets/textures/wood_floor.bmp");
    hasSandTex = texMgr.loadBMP("krusty_sand", "assets/textures/krusty_sand.bmp");

    mciSendStringA("open assets/audio/resturant.wav type mpegvideo alias restSnd", NULL, 0, NULL);

    float hx = W * 0.5f;
    float hz = D * 0.5f;
    cam.addCollider(CX - hx, 0.0f, CZ - hz, CX + hx, H + 2.0f, CZ - hz + 0.6f);
    cam.addCollider(CX - hx, 0.0f, CZ - hz, CX - hx + 0.6f, H + 2.0f, CZ + hz);
    cam.addCollider(CX + hx - 0.6f, 0.0f, CZ - hz, CX + hx, H + 2.0f, CZ + hz);
    cam.addCollider(CX - hx, 0.0f, CZ + hz - 0.6f, CX - DOOR_HALF_W, H + 2.0f, CZ + hz);
    cam.addCollider(CX + DOOR_HALF_W, 0.0f, CZ + hz - 0.6f, CX + hx, H + 2.0f, CZ + hz);
}

void KrustyKrabZone::update(float dt, const bool keys[256]) {
    bool kDown = keys['K'];
    if (kDown && !kWasDown) mainDoorOpen = !mainDoorOpen;
    kWasDown = kDown;

    bool mDown = keys['P'];          // »«» «·„ÿ»Œ
    if (mDown && !mWasDown) kitchenDoorOpen = !kitchenDoorOpen;
    mWasDown = mDown;

    bool cDown = keys['C'];          // «·ﬂ—«”Ì
    if (cDown && !cWasDown) chairsOut = !chairsOut;
    cWasDown = cDown;

    chairPull += (chairsOut ? 0.8f : -0.8f) * dt;
    if (chairPull > 0.5f) chairPull = 0.5f;
    if (chairPull < 0.0f) chairPull = 0.0f;

    // ’Ê  «·„ÿ⁄„: »Ì‘ €· ·„« «·ﬂ«„Ì—«  ﬂÊ‰ ÃÊ«
    bool inside = gCam->getX() > CX - W * 0.5f && gCam->getX() < CX + W * 0.5f &&
                  gCam->getZ() > CZ - D * 0.5f && gCam->getZ() < CZ + D * 0.5f;
    if (inside != restPlaying) {
        restPlaying = inside;
        mciSendStringA(inside ? "play restSnd from 0 repeat" : "stop restSnd", NULL, 0, NULL);
    }

    float speed = 150.0f * dt;

    float targetMain = mainDoorOpen ? 92.0f : 0.0f;
    if (mainDoorAngle < targetMain) mainDoorAngle = (mainDoorAngle + speed > targetMain) ? targetMain : mainDoorAngle + speed;
    if (mainDoorAngle > targetMain) mainDoorAngle = (mainDoorAngle - speed < targetMain) ? targetMain : mainDoorAngle - speed;

    float targetKit = kitchenDoorOpen ? 90.0f : 0.0f;
    if (kitchenDoorAngle < targetKit) kitchenDoorAngle = (kitchenDoorAngle + speed > targetKit) ? targetKit : kitchenDoorAngle + speed;
    if (kitchenDoorAngle > targetKit) kitchenDoorAngle = (kitchenDoorAngle - speed < targetKit) ? targetKit : kitchenDoorAngle - speed;
}

void KrustyKrabZone::draw() {
    glPushMatrix();
    glTranslatef(CX, 0.0f, CZ);

    glDisable(GL_TEXTURE_2D);
    glDisable(GL_BLEND);
    setMaterial(0.80f, 0.72f, 0.50f);
    glBegin(GL_QUADS);
        glNormal3f(0, 1, 0);
        glVertex3f(-14.5f, 0.02f,  15.0f); glVertex3f( 14.5f, 0.02f,  15.0f);
        glVertex3f( 14.5f, 0.02f, -15.0f); glVertex3f(-14.5f, 0.02f, -15.0f);
    glEnd();

    setMaterial(0.45f, 0.48f, 0.50f);
    glBegin(GL_QUADS);
        glNormal3f(0, 1, 0);
        glVertex3f(-2.3f, 0.035f, 15.0f); glVertex3f( 2.3f, 0.035f, 15.0f);
        glVertex3f( 2.3f, 0.035f, D * 0.5f); glVertex3f(-2.3f, 0.035f, D * 0.5f);
    glEnd();

    bindWoodFloorTexture(true);
    setMaterial(0.36f, 0.21f, 0.10f);
    glPushMatrix(); glTranslatef(0.0f, 0.28f, 0.0f); drawBox(W + 1.6f, 0.56f, D + 1.6f, 8.0f, 6.0f); glPopMatrix();
    glDisable(GL_TEXTURE_2D);

    drawWoodPlankFloor(-8.4f, 8.4f, -3.35f, 7.6f, 0.65f, 0.22f, 0.54f, 0.30f, 28);
    drawFloorShine();

    drawMovingTableSet(-5.6f,  3.8f, 3,  15.0f);
    drawMovingTableSet( 5.6f,  3.8f, 3, -20.0f);
    drawMovingTableSet(-5.4f,  0.2f, 2,  40.0f);
    drawMovingTableSet( 5.4f,  0.2f, 2, -35.0f);

    drawShipCounter();
    drawKitchenWallAndDoor();

    bindWoodFloorTexture(true);
    setMaterial(0.60f, 0.41f, 0.22f);
    glPushMatrix(); glTranslatef(0.0f, H * 0.5f, -D * 0.5f); drawBox(W, H, 0.65f, 7.0f, 2.5f); glPopMatrix();

    drawSideWallsWithDiamondNet();

    bindWoodFloorTexture(true);
    setMaterial(0.38f, 0.23f, 0.11f);
    float cxOff = W * 0.5f + 0.15f, czOff = D * 0.5f + 0.15f;
    glPushMatrix(); glTranslatef(-cxOff, H * 0.5f,  czOff); drawBox(0.95f, H + 0.4f, 0.95f, 1.0f, 3.0f); glPopMatrix();
    glPushMatrix(); glTranslatef( cxOff, H * 0.5f,  czOff); drawBox(0.95f, H + 0.4f, 0.95f, 1.0f, 3.0f); glPopMatrix();
    glPushMatrix(); glTranslatef(-cxOff, H * 0.5f, -czOff); drawBox(0.95f, H + 0.4f, 0.95f, 1.0f, 3.0f); glPopMatrix();
    glPushMatrix(); glTranslatef( cxOff, H * 0.5f, -czOff); drawBox(0.95f, H + 0.4f, 0.95f, 1.0f, 3.0f); glPopMatrix();

    float zFront = D * 0.5f;
    setMaterial(0.42f, 0.26f, 0.13f);
    glPushMatrix(); glTranslatef(-2.35f, H * 0.5f, zFront); drawBox(0.95f, H, 0.75f, 1.0f, 3.0f); glPopMatrix();
    glPushMatrix(); glTranslatef( 2.35f, H * 0.5f, zFront); drawBox(0.95f, H, 0.75f, 1.0f, 3.0f); glPopMatrix();
    glPushMatrix(); glTranslatef(0.0f, H - 0.45f, zFront + 0.1f); drawBox(W + 0.8f, 0.95f, 0.95f, 8.0f, 1.0f); glPopMatrix();
    glPushMatrix(); glTranslatef(-5.8f, 0.85f, zFront); drawBox(5.8f, 1.3f, 0.72f, 3.0f, 1.0f); glPopMatrix();
    glPushMatrix(); glTranslatef( 5.8f, 0.85f, zFront); drawBox(5.8f, 1.3f, 0.72f, 3.0f, 1.0f); glPopMatrix();

    float leafW = DOOR_HALF_W;
    float doorH = H - 1.1f;
    for (int side = -1; side <= 1; side += 2) {
        glPushMatrix();
            glTranslatef(side * DOOR_HALF_W, 0.2f, zFront);
            glRotatef(side * mainDoorAngle, 0.0f, 1.0f, 0.0f);
            glTranslatef(-side * leafW * 0.5f, doorH * 0.5f, 0.0f);
            bindWoodFloorTexture(true);
            setMaterial(0.48f, 0.31f, 0.16f);
            drawBox(leafW, doorH, 0.18f, 1.5f, 2.5f);
            glDisable(GL_TEXTURE_2D);

            setMaterial(0.84f, 0.86f, 0.90f, 0.7f, 56.0f);
            float hxOffsets[2] = { -leafW * 0.34f, leafW * 0.34f };
            for (int h = 0; h < 2; ++h) {
                glPushMatrix();
                    glTranslatef(hxOffsets[h], -0.15f, 0.12f);
                    glRotatef(90.0f, 1.0f, 0.0f, 0.0f);
                    drawCylinder(0.05f, 0.05f, 0.12f, 10);
                    glTranslatef(0.0f, 0.12f, 0.0f);
                    drawCylinder(0.11f, 0.11f, 0.11f, 14);
                glPopMatrix();
            }
        glPopMatrix();
    }
    glDisable(GL_TEXTURE_2D);

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    setMaterial(0.55f, 0.85f, 0.96f, 0.7f, 64.0f, 0.30f);
    glPushMatrix(); glTranslatef(-5.8f, 3.05f, zFront); drawBox(5.6f, 2.9f, 0.08f); glPopMatrix();
    glPushMatrix(); glTranslatef( 5.8f, 3.05f, zFront); drawBox(5.6f, 2.9f, 0.08f); glPopMatrix();
    glDisable(GL_BLEND);

    const float archH = R * 0.68f;
    drawSideArchCaps(archH);

    bindWoodFloorTexture(true);
    for (int i = 0; i < 20; ++i) {
        float tm = ((float)i + 0.5f) / 20.0f;
        float ang = tm * PI;
        float z = cosf(ang) * (R - 0.12f);
        float y = H + sinf(ang) * archH;
        float tiltDeg = -(ang * 180.0f / PI - 90.0f);
        float shade = (i % 2 == 0) ? 1.0f : 0.88f;
        setMaterial(0.58f * shade, 0.37f * shade, 0.18f * shade);
        glPushMatrix(); glTranslatef(0.0f, y, z); glRotatef(tiltDeg, 1, 0, 0); drawBox(W - 0.4f, 0.38f, 0.92f, 8.0f, 1.0f); glPopMatrix();
    }

    setMaterial(0.36f, 0.21f, 0.10f);
    float sides[2] = { -W * 0.5f, W * 0.5f };
    for (int s = 0; s < 2; ++s) {
        for (int i = 0; i < 24; ++i) {
            float tm = ((float)i + 0.5f) / 24.0f;
            float ang = tm * PI;
            float tiltDeg = -(ang * 180.0f / PI - 90.0f);
            glPushMatrix();
                glTranslatef(sides[s], H + sinf(ang) * (archH + 0.12f), cosf(ang) * (R + 0.12f));
                glRotatef(tiltDeg, 1, 0, 0);
                drawBox(0.95f, 0.72f, 0.85f, 1.0f, 1.0f);
            glPopMatrix();
        }
    }
    glDisable(GL_TEXTURE_2D);

    setMaterial(0.45f, 0.48f, 0.52f);
    glPushMatrix(); glTranslatef(-2.8f, H + archH * 0.92f, -1.2f); drawCylinder(0.75f, 0.75f, 2.6f, 16); glPopMatrix();

    drawBuntingFlags();
    drawEnterSign();
    drawPatioUmbrellaSet(-9.2f, 8.8f, true);
    drawPatioUmbrellaSet( 9.2f, 8.8f, false);
    drawRopeFence();

    glDisable(GL_TEXTURE_2D);
    glDisable(GL_BLEND);
    glPopMatrix();
}