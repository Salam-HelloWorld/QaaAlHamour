#pragma once
#include <windows.h>
#include <GL/gl.h>
#include <GL/glu.h>
#include <vector>

class RocketLauncher
{
public:
    RocketLauncher();
    ~RocketLauncher();

    // ‰›” «” œ⁄«¡ main.cpp: rocket.init(texMgr, cam)
    template <class TexMgr, class Camera>
    void init(TexMgr& texMgr, Camera& cam)
    {
        // Ãœ—«‰ €—›… «·ﬁ«⁄œ… («·»«» »«·Ê«ÃÂ… Z=43)
        cam.addCollider(43.0f, 0.0f, 43.0f, 46.5f, 5.0f, 43.3f);   // √„«„Ì Ì”«—
        cam.addCollider(49.5f, 0.0f, 43.0f, 53.0f, 5.0f, 43.3f);   // √„«„Ì Ì„Ì‰
        cam.addCollider(46.5f, 3.5f, 43.0f, 49.5f, 5.0f, 43.3f);   // ›Êﬁ «·»«»
        cam.addCollider(43.0f, 0.0f, 52.7f, 53.0f, 5.0f, 53.0f);   // Œ·›Ì
        cam.addCollider(43.0f, 0.0f, 43.0f, 43.3f, 5.0f, 53.0f);   // Ì”«—
        cam.addCollider(52.7f, 0.0f, 43.0f, 53.0f, 5.0f, 53.0f);   // Ì„Ì‰
        cam.addCollider(43.0f, 5.0f, 43.0f, 53.0f, 5.3f, 53.0f);   // «·”ﬁ›
        cam.addCollider(45.0f, 0.0f, 51.2f, 51.0f, 1.5f, 52.7f);   // ÿ«Ê·… «· Õﬂ„
    }

    // ‰›” «” œ⁄«¡ main.cpp: rocket.update(dt, keys)
    void update(float dt, const bool* keys);
    bool isLaunching() const { return flying; }
    void draw();
    void launch();             // “— Space
    void reset();

private:
    void drawRoom();
    void drawGlass();
    void drawBubbles();
    void load3DS(const char* path);
    void drawModel(float size);
    std::vector<float> tris;   // —ƒÊ” „À·À«  «·„ÊœÌ·
    void checkDoor();
    void drawTower();
    void drawRocket();
    void drawFlame();
    void cylinderY(float y, float r1, float r2, float h);
    void diskY(float y, float r);

    GLUquadric* quad;
    bool  flying;
    float height;   // «·«— ›«⁄ ⁄‰ Ê÷⁄ «·»œ«Ì…
    float speed;
    float offsetX;  // «· „«Ì· «·Ã«‰»Ì
    float tilt;     // „Ì·«‰ «·’«—ÊŒ »«·œ—Ã« 
    float time;
    float door;     // 0 „”ﬂ—° 1 „› ÊÕ
    bool  nearDoor;
};