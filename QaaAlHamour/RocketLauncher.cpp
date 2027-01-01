#include "RocketLauncher.h"
#include <math.h>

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
    checkDoor();   // ·«“„ ﬁ»· √Ì translate

    glPushMatrix();
    glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT | GL_LIGHTING_BIT);
    glDisable(GL_TEXTURE_2D);
    glEnable(GL_COLOR_MATERIAL);

    glTranslatef(CENTER_X, 0.0f, CENTER_Z);
    drawRoom();
    drawTower();

    glTranslatef(offsetX, BASE_Y + height, 0.0f);
    glRotatef(tilt, 0.0f, 0.0f, 1.0f);
    drawRocket();
    if (flying) drawFlame();

    // «·“Ã«Ã ¬Œ— ‘Ì° »„ﬂ«‰ «·€—›… „Ê «·’«—ÊŒ
    glRotatef(-tilt, 0.0f, 0.0f, 1.0f);
    glTranslatef(-offsetX, -(BASE_Y + height), 0.0f);
    drawGlass();

    glPopAttrib();
    glPopMatrix();
}