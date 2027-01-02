#include "RocketLauncher.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

static const float CENTER_X   = 48.0f;
static const float CENTER_Z   = 48.0f;
static const float BASE_Y     = 6.1f;   // √”›· Ã”„ «·’«—ÊŒ
static const float AMPLITUDE  = 3.0f;   // √ﬁ’Ï  „«Ì· («·„‰ÿﬁ… » ”„Õ ·Õœ 12  ﬁ—Ì»«)
static const float FREQ       = 0.15f;
static const float RAMP       = 8.0f;   // «· „«Ì· »Ìﬂ»—  œ—ÌÃÌ« ·Õ Ï „« Ì÷—» «·»—Ã
static const float MAX_HEIGHT = 60.0f;
static const float ROCKET_ACCEL      = 5.0f;
static const float RAD2DEG    = 57.29578f;

// ’‰œÊﬁ „⁄ ‰Ê«Ÿ„ ··≈÷«¡…
static void box(float x0, float y0, float z0, float x1, float y1, float z1)
{
    glBegin(GL_QUADS);
    glNormal3f(0,0,1);  glVertex3f(x0,y0,z1); glVertex3f(x1,y0,z1); glVertex3f(x1,y1,z1); glVertex3f(x0,y1,z1);
    glNormal3f(0,0,-1); glVertex3f(x1,y0,z0); glVertex3f(x0,y0,z0); glVertex3f(x0,y1,z0); glVertex3f(x1,y1,z0);
    glNormal3f(1,0,0);  glVertex3f(x1,y0,z1); glVertex3f(x1,y0,z0); glVertex3f(x1,y1,z0); glVertex3f(x1,y1,z1);
    glNormal3f(-1,0,0); glVertex3f(x0,y0,z0); glVertex3f(x0,y0,z1); glVertex3f(x0,y1,z1); glVertex3f(x0,y1,z0);
    glNormal3f(0,1,0);  glVertex3f(x0,y1,z1); glVertex3f(x1,y1,z1); glVertex3f(x1,y1,z0); glVertex3f(x0,y1,z0);
    glNormal3f(0,-1,0); glVertex3f(x0,y0,z0); glVertex3f(x1,y0,z0); glVertex3f(x1,y0,z1); glVertex3f(x0,y0,z1);
    glEnd();
}

RocketLauncher::RocketLauncher()
{
    quad = gluNewQuadric();
    gluQuadricNormals(quad, GLU_SMOOTH);
    door = 0.0f;
    nearDoor = false;
    load3DS("assets/models/rocket.3DS");
    reset();
}

RocketLauncher::~RocketLauncher()
{
    gluDeleteQuadric(quad);
}

void RocketLauncher::reset()
{
    flying = false;
    height = speed = offsetX = tilt = time = 0.0f;
}

void RocketLauncher::launch()
{
    if (!flying) flying = true;
}

void RocketLauncher::update(float dt, const bool* keys)
{
    time += dt;
    if (keys[VK_SPACE]) launch();

    // Õ—ﬂ… «·»«»
    door += (nearDoor ? 1.5f : -1.5f) * dt;
    if (door > 1.0f) door = 1.0f;
    if (door < 0.0f) door = 0.0f;
    if (!flying) return;

    speed  += ROCKET_ACCEL * dt;
    height += speed * dt;

    float ramp  = height < RAMP ? height / RAMP : 1.0f;
    float dRamp = height < RAMP ? 1.0f / RAMP : 0.0f;
    float s = sinf(FREQ * height);
    float c = cosf(FREQ * height);

    // «·„”«—: x = A * sin(k * y)
    offsetX = AMPLITUDE * ramp * s;
    // «·„Ì·«‰ Õ”» „„«” «·„”«— («·„‘ ﬁ… dx/dy)
    float slope = AMPLITUDE * (dRamp * s + ramp * FREQ * c);
    tilt = -atanf(slope) * RAD2DEG;

    if (height > MAX_HEIGHT) reset();
}

// √”ÿÊ«‰…/„Œ—Êÿ »« Ã«Â «·„ÕÊ— Y
void RocketLauncher::cylinderY(float y, float r1, float r2, float h)
{
    glPushMatrix();
    glTranslatef(0.0f, y, 0.0f);
    glRotatef(-90.0f, 1.0f, 0.0f, 0.0f);
    gluCylinder(quad, r1, r2, h, 24, 4);
    glPopMatrix();
}

void RocketLauncher::diskY(float y, float r)
{
    glPushMatrix();
    glTranslatef(0.0f, y, 0.0f);
    glRotatef(-90.0f, 1.0f, 0.0f, 0.0f);
    gluDisk(quad, 0.0, r, 32, 1);
    glPopMatrix();
}

// „Êﬁ⁄ «·ﬂ«„Ì—« „‰ „’›Ê›… «·⁄—÷° ·‰⁄—› ≈–« ﬁ—Ì»… „‰ «·»«»
void RocketLauncher::checkDoor()
{
    float m[16];
    glGetFloatv(GL_MODELVIEW_MATRIX, m);
    float x = -(m[0]*m[12] + m[1]*m[13] + m[2]*m[14]);
    float z = -(m[8]*m[12] + m[9]*m[13] + m[10]*m[14]);
    float dx = x - CENTER_X;
    float dz = z - (CENTER_Z - 5.0f);
    nearDoor = dx*dx + dz*dz < 36.0f;
}

void RocketLauncher::drawRoom()
{
    glColor3f(0.35f, 0.35f, 0.4f);                 // «·√—÷
    box(-5.0f, 0.0f, -5.0f, 5.0f, 0.05f, 5.0f);

    glColor3f(0.6f, 0.65f, 0.72f);                 // «·Ãœ—«‰
    box(-5.0f, 0.0f, -5.0f, -1.5f, 5.0f, -4.7f);
    box( 1.5f, 0.0f, -5.0f,  5.0f, 5.0f, -4.7f);
    box(-1.5f, 3.5f, -5.0f,  1.5f, 5.0f, -4.7f);
    box(-5.0f, 0.0f,  4.7f,  5.0f, 5.0f,  5.0f);
    box(-5.0f, 0.0f, -4.7f, -4.7f, 5.0f,  4.7f);
    // «·Ãœ«— «·Ì„Ì‰ ›ÌÂ › Õ… ··‘»«ﬂ
    box(4.7f, 0.0f, -4.7f, 5.0f, 1.5f,  4.7f);
    box(4.7f, 3.5f, -4.7f, 5.0f, 5.0f,  4.7f);
    box(4.7f, 1.5f, -4.7f, 5.0f, 3.5f, -2.0f);
    box(4.7f, 1.5f,  2.0f, 5.0f, 3.5f,  4.7f);

    glColor3f(0.3f, 0.32f, 0.36f);                 // «·”ﬁ›
    box(-5.0f, 5.0f, -5.0f, 5.0f, 5.3f, 5.0f);

    glColor3f(0.95f, 0.7f, 0.1f);                  // «·»«» «·„‰“·ﬁ
    float s = door * 3.0f;
    box(-1.5f + s, 0.05f, -5.15f, 1.5f + s, 3.5f, -5.0f);

    glColor3f(0.2f, 0.22f, 0.28f);                 // ÿ«Ê·… «· Õﬂ„
    box(-3.0f, 0.0f, 3.2f, 3.0f, 1.5f, 4.7f);

    glColor3f(0.9f, 0.75f, 0.1f);                  // Œ“«‰«  «·ÊﬁÊœ
    for (int i = 0; i < 2; ++i) {
        glPushMatrix();
        glTranslatef(-3.8f, 0.0f, -2.0f + i * 2.2f);
        cylinderY(0.0f, 0.7f, 0.7f, 2.8f);
        diskY(2.8f, 0.7f);
        glPopMatrix();
    }

    glColor3f(0.15f, 0.25f, 0.5f);                 // «·ﬂ—”Ì
    box(-0.5f, 0.7f, 1.8f, 0.5f, 0.9f, 2.7f);
    box(-0.5f, 0.9f, 1.8f, 0.5f, 2.0f, 2.0f);
    box(-0.1f, 0.0f, 2.1f, 0.1f, 0.7f, 2.3f);

    glColor3f(0.85f, 0.85f, 0.9f);                 // „Ã”„ ’«—ÊŒ „‰ „·› 3ds
    glPushMatrix();
    glTranslatef(-2.4f, 1.5f, 3.9f);
    drawModel(1.2f);
    glPopMatrix();

    glDisable(GL_LIGHTING);                        // «·‘«‘«  Ê«·√“—«— „÷ÊÌ…
    for (int i = 0; i < 3; ++i) {
        float x = -2.6f + i * 1.9f;
        float g = 0.6f + 0.3f * sinf(time * 3.0f + i);
        glColor3f(0.05f, g, 0.8f);
        box(x, 2.0f, 4.55f, x + 1.4f, 3.1f, 4.7f);
    }
    for (int i = 0; i < 8; ++i) {
        bool on = ((int)(time * 2.0f) + i) % 3 == 0;
        glColor3f(on ? 1.0f : 0.3f, on ? 0.9f : 0.3f, 0.1f);
        float x = -2.6f + i * 0.5f;
        box(x, 1.5f, 3.5f, x + 0.2f, 1.6f, 3.7f);
    }
    glColor3f(1.0f, 0.05f, 0.05f);                 // “— «·≈ÿ·«ﬁ
    box(1.9f, 1.5f, 3.4f, 2.5f, 1.7f, 4.0f);
    glEnable(GL_LIGHTING);
}

// ﬁ«—∆ 3ds »”Ìÿ: —ƒÊ” Ê√ÊÃÂ ›ﬁÿ
void RocketLauncher::load3DS(const char* path)
{
    FILE* f = fopen(path, "rb");
    if (!f) return;

    std::vector<float> verts;
    unsigned short id;
    unsigned int len;

    while (fread(&id, 2, 1, f) == 1 && fread(&len, 4, 1, f) == 1) {
        if (id == 0x4D4D || id == 0x3D3D || id == 0x4100) continue;  // Õ«ÊÌ« 
        if (id == 0x4000) {                                          // «”„ «·Ã”„
            while (fgetc(f) > 0) {}
            continue;
        }
        if (id == 0x4110) {                                          // «·—ƒÊ”
            unsigned short n = 0;
            fread(&n, 2, 1, f);
            verts.assign(n * 3, 0.0f);
            if (n) fread(&verts[0], 4, n * 3, f);
        } else if (id == 0x4120) {                                   // «·√ÊÃÂ
            long end = ftell(f) - 6 + (long)len;
            unsigned short n = 0;
            fread(&n, 2, 1, f);
            for (int i = 0; i < n; ++i) {
                unsigned short v[4];
                if (fread(v, 2, 4, f) != 4) break;
                for (int k = 0; k < 3; ++k) {
                    if (v[k] * 3u + 2 >= verts.size()) continue;
                    for (int a = 0; a < 3; ++a) tris.push_back(verts[v[k] * 3 + a]);
                }
            }
            fseek(f, end, SEEK_SET);
        } else {
            if (len < 6) break;
            fseek(f, len - 6, SEEK_CUR);
        }
    }
    fclose(f);
}

// Ì—”„ «·„ÊœÌ· Ê«ﬁ›« ⁄·Ï «·√’· »«·«— ›«⁄ «·„ÿ·Ê»
void RocketLauncher::drawModel(float size)
{
    if (tris.size() < 9) return;
    float lo[3], hi[3];
    for (int a = 0; a < 3; ++a) lo[a] = hi[a] = tris[a];
    for (size_t i = 0; i < tris.size(); ++i) {
        int a = (int)(i % 3);
        if (tris[i] < lo[a]) lo[a] = tris[i];
        if (tris[i] > hi[a]) hi[a] = tris[i];
    }
    float big = hi[0] - lo[0];
    for (int a = 1; a < 3; ++a) if (hi[a] - lo[a] > big) big = hi[a] - lo[a];
    if (big <= 0.0f) return;

    glPushMatrix();
    glPushAttrib(GL_ENABLE_BIT);
    glEnable(GL_NORMALIZE);
    float s = size / big;
    glScalef(s, s, s);
    glRotatef(-90.0f, 1.0f, 0.0f, 0.0f);   // Z ··√⁄·Ï »„·›«  3ds
    glTranslatef(-(lo[0] + hi[0]) * 0.5f, -(lo[1] + hi[1]) * 0.5f, -lo[2]);
    glBegin(GL_TRIANGLES);
    for (size_t i = 0; i + 8 < tris.size(); i += 9) {
        const float* p = &tris[i];
        float ux = p[3]-p[0], uy = p[4]-p[1], uz = p[5]-p[2];
        float vx = p[6]-p[0], vy = p[7]-p[1], vz = p[8]-p[2];
        glNormal3f(uy*vz - uz*vy, uz*vx - ux*vz, ux*vy - uy*vx);
        glVertex3fv(p);
        glVertex3fv(p + 3);
        glVertex3fv(p + 6);
    }
    glEnd();
    glPopAttrib();
    glPopMatrix();
}

void RocketLauncher::drawBubbles()
{
    glPushAttrib(GL_ENABLE_BIT | GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE);
    glDisable(GL_LIGHTING);

    for (int i = 0; i < 40; ++i) {
        float p = fmodf(time * 1.2f + i / 40.0f, 1.0f);
        float r = 0.3f + p * 1.5f;
        float y = BASE_Y + height - 1.0f - p * 4.0f;
        if (y < 5.5f) y = 5.5f;
        glPushMatrix();
        glTranslatef(offsetX + r * cosf(i * 2.4f), y, r * sinf(i * 2.4f));
        glColor4f(0.9f, 1.0f, 1.0f, 0.9f * (1.0f - p));
        gluSphere(quad, 0.25f + 0.35f * p, 10, 10);
        glPopMatrix();
    }

    glDisable(GL_BLEND);
    glPopAttrib();
}


void RocketLauncher::drawGlass()
{
    glPushAttrib(GL_ENABLE_BIT | GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE);
    glColor4f(0.5f, 0.85f, 1.0f, 0.3f);
    box(4.8f, 1.5f, -2.0f, 4.9f, 3.5f, 2.0f);
    glDisable(GL_BLEND);
    glPopAttrib();

}

void RocketLauncher::drawTower()
{
    glPushMatrix();
    glTranslatef(-4.0f, 5.3f, 0.0f);
    glColor3f(0.8f, 0.35f, 0.1f);
    cylinderY(0.0f, 0.25f, 0.25f, 8.0f);
    diskY(8.0f, 0.25f);
    // «·–—«⁄ »Ì‰”Õ» Êﬁ  «·≈ÿ·«ﬁ
    if (!flying) {
        glTranslatef(0.0f, 5.0f, 0.0f);
        glRotatef(90.0f, 0.0f, 1.0f, 0.0f);
        gluCylinder(quad, 0.12, 0.12, 3.0, 12, 1);
    }
    glPopMatrix();
}

void RocketLauncher::drawRocket()
{
    glColor3f(0.25f, 0.25f, 0.28f);     // «·›ÊÂ…
    cylinderY(-0.8f, 0.9f, 0.5f, 0.8f);

    glColor3f(0.92f, 0.92f, 0.95f);     // «·Ã”„
    cylinderY(0.0f, 1.0f, 1.0f, 6.0f);
    diskY(0.0f, 1.0f);

    glColor3f(0.85f, 0.1f, 0.1f);       // «·—√”
    cylinderY(6.0f, 1.0f, 0.0f, 2.2f);

    glColor3f(0.4f, 0.75f, 1.0f);       // «·‘»«ﬂ
    glPushMatrix();
    glTranslatef(0.0f, 4.2f, 0.9f);
    gluSphere(quad, 0.35, 16, 16);
    glPopMatrix();

    glColor3f(0.85f, 0.1f, 0.1f);       // 4 “⁄«‰›
    for (int i = 0; i < 4; ++i) {
        glPushMatrix();
        glRotatef(i * 90.0f, 0.0f, 1.0f, 0.0f);
        glBegin(GL_TRIANGLES);
        glNormal3f(0.0f, 0.0f, 1.0f);
        glVertex3f(1.0f, 2.2f, 0.0f);
        glVertex3f(1.0f, 0.0f, 0.0f);
        glVertex3f(2.2f, -0.6f, 0.0f);
        glEnd();
        glPopMatrix();
    }
}

void RocketLauncher::drawFlame()
{
    float flicker = 1.0f + 0.2f * sinf(time * 35.0f);

    glPushAttrib(GL_ENABLE_BIT | GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glDisable(GL_LIGHTING);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE);
    glDepthMask(GL_FALSE);

    glPushMatrix();
    glTranslatef(0.0f, -0.8f, 0.0f);
    glRotatef(90.0f, 1.0f, 0.0f, 0.0f);   // · Õ 
    glColor4f(1.0f, 0.45f, 0.05f, 0.6f);
    gluCylinder(quad, 0.8, 0.0, 3.0 * flicker, 20, 1);
    glColor4f(1.0f, 0.95f, 0.4f, 0.8f);
    gluCylinder(quad, 0.4, 0.0, 1.8 * flicker, 20, 1);
    glPopMatrix();

    glDisable(GL_BLEND);
    glPopAttrib();
}

void RocketLauncher::draw()
{
    checkDoor();

    glPushMatrix();
    glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT | GL_LIGHTING_BIT);
    glDisable(GL_TEXTURE_2D);
    glEnable(GL_COLOR_MATERIAL);

    glTranslatef(CENTER_X, 0.0f, CENTER_Z);
    drawRoom();
    drawTower();

    glPushMatrix();
    glTranslatef(offsetX, BASE_Y + height, 0.0f);
    glRotatef(tilt, 0.0f, 0.0f, 1.0f);
    drawRocket();
    if (flying) drawFlame();
    glPopMatrix();

    if (flying) drawBubbles();   // ÂÊ‰ „ﬂ«‰Â«
    drawGlass();

    glPopAttrib();
    glPopMatrix();
}