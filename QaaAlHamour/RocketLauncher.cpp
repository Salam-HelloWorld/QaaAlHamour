#include "RocketLauncher.h"
#include <windows.h>
#include <GL/gl.h>
#include <cmath>
#include "TextureManager.h"
#include "CameraCollision.h" // <--- √÷› Â–« «·”ÿ—
// „·«ÕŸ…: «—»ÿÌ Â–Ì‰ «· —ÊÌ”Ì‰ Õ”» √”„«¡ „·›«  «·„‘—Ê⁄ «·›⁄·Ì…
// #include "TextureManager.h"
// #include "CameraCollision.h"

namespace {
    void drawBox(float w, float h, float d) {
        float hx = w * 0.5f;
        float hy = h * 0.5f;
        float hz = d * 0.5f;

        glBegin(GL_QUADS);
        // Front
        glNormal3f(0.0f, 0.0f, 1.0f);
        glTexCoord2f(0.0f, 0.0f); glVertex3f(-hx, -hy, hz);
        glTexCoord2f(1.0f, 0.0f); glVertex3f( hx, -hy, hz);
        glTexCoord2f(1.0f, 1.0f); glVertex3f( hx,  hy, hz);
        glTexCoord2f(0.0f, 1.0f); glVertex3f(-hx,  hy, hz);

        // Back
        glNormal3f(0.0f, 0.0f, -1.0f);
        glTexCoord2f(0.0f, 0.0f); glVertex3f( hx, -hy, -hz);
        glTexCoord2f(1.0f, 0.0f); glVertex3f(-hx, -hy, -hz);
        glTexCoord2f(1.0f, 1.0f); glVertex3f(-hx,  hy, -hz);
        glTexCoord2f(0.0f, 1.0f); glVertex3f( hx,  hy, -hz);

        // Left
        glNormal3f(-1.0f, 0.0f, 0.0f);
        glTexCoord2f(0.0f, 0.0f); glVertex3f(-hx, -hy, -hz);
        glTexCoord2f(1.0f, 0.0f); glVertex3f(-hx, -hy,  hz);
        glTexCoord2f(1.0f, 1.0f); glVertex3f(-hx,  hy,  hz);
        glTexCoord2f(0.0f, 1.0f); glVertex3f(-hx,  hy, -hz);

        // Right
        glNormal3f(1.0f, 0.0f, 0.0f);
        glTexCoord2f(0.0f, 0.0f); glVertex3f( hx, -hy,  hz);
        glTexCoord2f(1.0f, 0.0f); glVertex3f( hx, -hy, -hz);
        glTexCoord2f(1.0f, 1.0f); glVertex3f( hx,  hy, -hz);
        glTexCoord2f(0.0f, 1.0f); glVertex3f( hx,  hy,  hz);

        // Top
        glNormal3f(0.0f, 1.0f, 0.0f);
        glTexCoord2f(0.0f, 0.0f); glVertex3f(-hx,  hy,  hz);
        glTexCoord2f(1.0f, 0.0f); glVertex3f( hx,  hy,  hz);
        glTexCoord2f(1.0f, 1.0f); glVertex3f( hx,  hy, -hz);
        glTexCoord2f(0.0f, 1.0f); glVertex3f(-hx,  hy, -hz);

        // Bottom
        glNormal3f(0.0f, -1.0f, 0.0f);
        glTexCoord2f(0.0f, 0.0f); glVertex3f(-hx, -hy, -hz);
        glTexCoord2f(1.0f, 0.0f); glVertex3f( hx, -hy, -hz);
        glTexCoord2f(1.0f, 1.0f); glVertex3f( hx, -hy,  hz);
        glTexCoord2f(0.0f, 1.0f); glVertex3f(-hx, -hy,  hz);
        glEnd();
    }
}

RocketLauncher::RocketLauncher()
    : m_posX(45.0f),
      m_posY(0.0f),
      m_posZ(45.0f),
      m_btnLocalX(0.0f),
      m_btnLocalY(1.35f),
      m_btnLocalZ(5.2f),
      m_state(STATE_IDLE),
      m_timer(0.0f),
      m_rocketY(2.2f),
      m_rocketVelY(0.0f),
      m_shakeOffset(0.0f),
      m_flamePhase(0.0f),
      m_prevSpace(false),
      m_prevE(false),
      m_prevR(false),
      m_hasPadTexture(false),
      m_hasMetalTexture(false) {}

void RocketLauncher::init(TextureManager& texMgr, CameraCollision& cam) {
    //  Õ„Ì· «·Œ«„«  »’Ì€… 24-bit BMP ≈‰ ÊıÃœ  ›Ì «·„‘—Ê⁄
    // texMgr.loadBMP("rocket_pad", "assets/textures/rocket_pad.bmp");
    // texMgr.loadBMP("rocket_metal", "assets/textures/rocket_metal.bmp");
    (void)texMgr;

    //  ”ÃÌ· Ãœ—«‰ «·ﬁ«⁄œ… „⁄  —ﬂ › Õ… œŒÊ· √„«„Ì… ÃÂ… +Z
    // cam.addCollider(m_posX - 9.0f, 0.0f, m_posZ - 9.0f, m_posX - 7.8f, 4.0f, m_posZ + 9.0f); // Ì”«—
    // cam.addCollider(m_posX + 7.8f, 0.0f, m_posZ - 9.0f, m_posX + 9.0f, 4.0f, m_posZ + 9.0f); // Ì„Ì‰
    // cam.addCollider(m_posX - 9.0f, 0.0f, m_posZ - 9.0f, m_posX + 9.0f, 4.0f, m_posZ - 7.8f); // Œ·›
    (void)cam;
}

bool RocketLauncher::isNearLaunchButton(float px, float py, float pz, float radius) const {
    float bx = m_posX + m_btnLocalX;
    float by = m_posY + m_btnLocalY;
    float bz = m_posZ + m_btnLocalZ;

    float dx = px - bx;
    float dy = py - by;
    float dz = pz - bz;
    return (dx * dx + dy * dy + dz * dz) <= (radius * radius);
}

void RocketLauncher::triggerLaunch() {
    if (m_state == STATE_IDLE) {
        m_state = STATE_COUNTDOWN;
        m_timer = 2.0f; // ⁄œ  ‰«“·Ì ”—Ì⁄ 2 À«‰Ì…
    }
}

void RocketLauncher::resetRocket() {
    m_state = STATE_IDLE;
    m_timer = 0.0f;
    m_rocketY = 2.2f;
    m_rocketVelY = 0.0f;
    m_shakeOffset = 0.0f;
}

void RocketLauncher::update(float dt, const bool keys[256]) {
    if (dt > 0.1f) dt = 0.1f;

    bool spaceDown = keys[' '];
    bool eDown     = keys['e'] || keys['E'];
    bool rDown     = keys['r'] || keys['R'];

    // Space ··≈ÿ·«ﬁ «·”—Ì⁄° Ê R ·≈⁄«œ… «·÷»ÿ (ÊÌ„ﬂ‰ «” œ⁄«¡ triggerLaunch() „‰ raycast/ﬂ»” «·“— œ«Œ· «·ﬂ«»Ì‰…)
    if (spaceDown && !m_prevSpace) {
        triggerLaunch();
    }
    if (eDown && !m_prevE) {
        // Ì„ﬂ‰ —»ÿÂ« »„Êﬁ⁄ «·ﬂ«„Ì—« ›Ì main/zone ⁄‰œ «·Õ«Ã…
        if (m_state == STATE_IDLE) {
            triggerLaunch();
        }
    }
    if (rDown && !m_prevR) {
        resetRocket();
    }

    m_prevSpace = spaceDown;
    m_prevE = eDown;
    m_prevR = rDown;

    m_flamePhase += dt * 28.0f;

    if (m_state == STATE_COUNTDOWN) {
        m_timer -= dt;
        m_shakeOffset = std::sin(m_flamePhase * 1.7f) * 0.08f;
        if (m_timer <= 0.0f) {
            m_state = STATE_LAUNCHING;
            m_rocketVelY = 1.5f;
        }
    } else if (m_state == STATE_LAUNCHING) {
        m_rocketVelY += 14.0f * dt; //  ”«—⁄  ’«⁄œÌ »”Ìÿ
        m_rocketY += m_rocketVelY * dt;
        m_shakeOffset = std::sin(m_flamePhase * 2.3f) * 0.18f;

        if (m_rocketY > 95.0f) {
            m_state = STATE_FLIGHT_DONE;
            m_shakeOffset = 0.0f;
        }
    } else {
        m_shakeOffset = 0.0f;
    }
}

void RocketLauncher::drawPadBase() {
    glPushMatrix();
    // √—÷Ì… «·„‰’… «·œ«∆—Ì…/«·„—»⁄… (ﬁ«»·… ··„‘Ì Ê«·œŒÊ· ⁄·ÌÂ«)
    glColor3f(0.28f, 0.32f, 0.38f);
    glTranslatef(0.0f, 0.4f, 0.0f);
    drawBox(18.0f, 0.8f, 18.0f);

    // Õ·ﬁ… ≈—‘«œÌ… ’›—«¡ ÕÊ· ›ÊÂ… «·’«—ÊŒ
    glColor3f(0.95f, 0.78f, 0.12f);
    glTranslatef(0.0f, 0.45f, 0.0f);
    drawBox(8.5f, 0.15f, 8.5f);

    glColor3f(0.14f, 0.16f, 0.20f);
    glTranslatef(0.0f, 0.05f, 0.0f);
    drawBox(6.2f, 0.16f, 6.2f);
    glPopMatrix();
}

void RocketLauncher::drawControlCabinAndButton() {
    // €—›…/ﬂ«»Ì‰…  Õﬂ„ „› ÊÕ… «·Ê«ÃÂ… · ﬁœ—  œŒ· Ê ‘Ê› «·“— »Ê÷ÊÕ
    glPushMatrix();
    glTranslatef(0.0f, 0.8f, 5.5f);

    // Ãœ«— Œ·›Ì
    glColor3f(0.22f, 0.27f, 0.35f);
    glPushMatrix();
    glTranslatef(0.0f, 2.0f, 3.0f);
    drawBox(8.0f, 4.0f, 0.4f);
    glPopMatrix();

    // Ãœ«—«‰ Ã«‰»Ì«‰
    glPushMatrix();
    glTranslatef(-4.0f, 2.0f, 0.0f);
    drawBox(0.4f, 4.0f, 6.0f);
    glPopMatrix();

    glPushMatrix();
    glTranslatef(4.0f, 2.0f, 0.0f);
    drawBox(0.4f, 4.0f, 6.0f);
    glPopMatrix();

    // ”ﬁ› Ã“∆Ì
    glColor3f(0.35f, 0.40f, 0.48f);
    glPushMatrix();
    glTranslatef(0.0f, 4.1f, 0.0f);
    drawBox(8.4f, 0.3f, 6.4f);
    glPopMatrix();

    // ÿ«Ê·… «·ﬂÊ‰”Ê·
    glColor3f(0.15f, 0.18f, 0.22f);
    glPushMatrix();
    glTranslatef(0.0f, 1.0f, -0.3f);
    drawBox(3.4f, 0.25f, 1.1f);
    glPopMatrix();

    // “— «·≈ÿ·«ﬁ «·ﬂ»Ì— (Ì €Ì— ·Ê‰Â Õ”» «·Õ«·…)
    glPushMatrix();
    glTranslatef(0.0f, 1.25f, -0.3f);
    if (m_state == STATE_IDLE) {
        glColor3f(0.95f, 0.15f, 0.15f); // √Õ„— Ã«Â“ ··ﬂ»”
    } else if (m_state == STATE_COUNTDOWN) {
        glColor3f(1.0f, 0.75f, 0.0f);  // »— ﬁ«·Ì ⁄œ  ‰«“·Ì
    } else {
        glColor3f(0.15f, 0.9f, 0.35f);  // √Œ÷— √À‰«¡/»⁄œ «·≈ÿ·«ﬁ
    }
    drawBox(0.8f, 0.35f, 0.8f);
    glPopMatrix();

    // ·ÊÕ… “Ã«ÃÌ… ‘›«›… √„«„ «·ﬂÊ‰”Ê· („À«· ‘›«›Ì… GL_BLEND)
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE);
    glColor4f(0.55f, 0.85f, 1.0f, 0.25f);
    glPushMatrix();
    glTranslatef(0.0f, 2.1f, -2.6f);
    drawBox(5.2f, 2.2f, 0.1f);
    glPopMatrix();
    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);

    glPopMatrix();
}

void RocketLauncher::drawLaunchTowers() {
    float offsets[4][2] = {
        {-4.2f, -4.2f}, { 4.2f, -4.2f},
        {-4.2f,  4.2f}, { 4.2f,  4.2f}
    };

    glColor3f(0.65f, 0.22f, 0.22f);
    for (int i = 0; i < 4; ++i) {
        glPushMatrix();
        glTranslatef(offsets[i][0], 7.0f, offsets[i][1]);
        drawBox(0.9f, 12.5f, 0.9f);
        glPopMatrix();
    }
}

void RocketLauncher::drawExhaustFlame() {
    if (m_state != STATE_COUNTDOWN && m_state != STATE_LAUNCHING) return;

    float len = (m_state == STATE_LAUNCHING)
        ? (6.5f + std::sin(m_flamePhase) * 1.6f)
        : (2.2f + std::sin(m_flamePhase) * 0.5f);

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE);
    glDisable(GL_LIGHTING);

    glBegin(GL_TRIANGLES);
    glColor4f(1.0f, 0.92f, 0.3f, 0.9f);
    glVertex3f(-1.2f, 0.0f, 0.0f);
    glVertex3f( 1.2f, 0.0f, 0.0f);
    glColor4f(1.0f, 0.25f, 0.05f, 0.0f);
    glVertex3f( 0.0f, -len, 0.0f);

    glColor4f(1.0f, 0.92f, 0.3f, 0.9f);
    glVertex3f(0.0f, 0.0f, -1.2f);
    glVertex3f(0.0f, 0.0f,  1.2f);
    glColor4f(1.0f, 0.25f, 0.05f, 0.0f);
    glVertex3f(0.0f, -len, 0.0f);
    glEnd();

    glEnable(GL_LIGHTING);
    glDisable(GL_BLEND);
}

void RocketLauncher::drawRocketPlaceholderOrModel() {
    glPushMatrix();
    glTranslatef(m_shakeOffset, m_rocketY, 0.0f);

    // Â‰«  —»ÿÌ „ÊœÌ· «·’«—ÊŒ «·Ã«Â“ «·Œ«’ ›Ìﬂˆ („À·« ObjMesh/Model_3DS)
    // Ã”„ »œÌ· „ƒﬁ  ·ÕÌ‰ —»ÿ «·„ÊœÌ·:
    glColor3f(0.92f, 0.92f, 0.96f);
    glPushMatrix();
    glTranslatef(0.0f, 4.5f, 0.0f);
    drawBox(2.4f, 9.0f, 2.4f);
    glPopMatrix();

    // „ﬁœ„… «·’«—ÊŒ
    glColor3f(0.9f, 0.2f, 0.2f);
    glPushMatrix();
    glTranslatef(0.0f, 10.2f, 0.0f);
    drawBox(1.5f, 2.5f, 1.5f);
    glPopMatrix();

    drawExhaustFlame();
    glPopMatrix();
}

void RocketLauncher::draw() {
    glPushMatrix();
    glTranslatef(m_posX, m_posY, m_posZ);

    drawPadBase();
    drawControlCabinAndButton();
    drawLaunchTowers();
    drawRocketPlaceholderOrModel();

    glPopMatrix();

    // ÷„«‰ ≈⁄«œ… ÷»ÿ «·Õ«·«  «·„‘ —ﬂ…
    glDisable(GL_TEXTURE_2D);
    glDisable(GL_BLEND);
}