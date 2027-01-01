#pragma once

class TextureManager;
class CameraCollision;

class RocketLauncher {
public:
    enum LaunchState {
        STATE_IDLE = 0,
        STATE_COUNTDOWN,
        STATE_LAUNCHING,
        STATE_FLIGHT_DONE
    };

    RocketLauncher();

    void init(TextureManager& texMgr, CameraCollision& cam);
    void update(float dt, const bool keys[256]);
    void draw();

    // «” œ⁄«ƒÂ« „‰ «·œ«Œ· („À·« ⁄‰œ «·«ﬁ —«» „‰ “— «·≈ÿ·«ﬁ Ê«·÷€ÿ ⁄·Ï E)
    bool isNearLaunchButton(float px, float py, float pz, float radius = 3.0f) const;
    void triggerLaunch();
    void resetRocket();

    LaunchState getState() const { return m_state; }
    float getRocketY() const { return m_rocketY; }

private:
    void drawPadBase();
    void drawControlCabinAndButton();
    void drawLaunchTowers();
    void drawRocketPlaceholderOrModel();
    void drawExhaustFlame();

private:
    // ≈Õœ«ÀÌ«  «·„‰’… ÷„‰ «·—»⁄ «·À«·À (X > 0, Z > 0)
    float m_posX;
    float m_posY;
    float m_posZ;

    // „Êﬁ⁄ «·“— «· ›«⁄·Ì œ«Œ· «·ﬁ«⁄œ… (»«·‰”»… ·„—ﬂ“ «·„‰’…)
    float m_btnLocalX;
    float m_btnLocalY;
    float m_btnLocalZ;

    // Õ«·… «·Õ—ﬂ… Ê«·›Ì“Ì«¡ «·»”Ìÿ…
    LaunchState m_state;
    float m_timer;
    float m_rocketY;
    float m_rocketVelY;
    float m_shakeOffset;
    float m_flamePhase;

    // „‰⁄  ﬂ—«— «·÷€ÿ «·„ Ê«’· ··“—/«·„› «Õ
    bool m_prevSpace;
    bool m_prevE;
    bool m_prevR;

    bool m_hasPadTexture;
    bool m_hasMetalTexture;
};