#pragma once
#include <windows.h>
#include <gl/GL.h>
#include <gl/GLU.h>
#include <vector>
#include "TextureManager.h"

// كلاس الكائنات البحرية المتحركة (المنطقة 4: X سالب و Z موجب)
class MarineActors {
private:
    // بيانات قنديل واحد
    struct Jellyfish {
        float x, baseY, z;  // المكان، و baseY هو الارتفاع الوسطي
        float amplitude;    // كم وحدة يصعد وينزل عن الوسط
        float speed;        // سرعة الحركة
        float phase;        // نقطة بداية الحركة حتى لا تتحرك كلها معاً
    };

    // بيانات سمكة واحدة تسبح على دائرة
    struct Fish {
        float centerX, y, centerZ; // مركز الدائرة وارتفاعها
        float radius;              // نصف قطر الدائرة
        float angle;               // مكان السمكة على الدائرة (راديان)
        float speed;               // راديان بالثانية، والسالب يعكس الاتجاه
        float r, g, b;             // اللون
    };

    // بيانات فقاعة واحدة
    struct Bubble {
        float x, y, z;
        float radius;
        float speed;   // وحدة بالثانية نحو الأعلى
        float phase;   // حتى لا تتمايل كل الفقاعات معاً
    };

    std::vector<Jellyfish> jellyfish;
    std::vector<Fish> fish;
    std::vector<Bubble> bubbles;
    GLUquadric* quad;       // كائن مساعد لرسم الكرات
    float time;             // مجموع الثواني منذ بداية التشغيل

    void drawJellyfish(const Jellyfish& j);
    void drawBell(float radius);
    void drawTentacles(float radius, float phase);

    void addFishGroup(float centerX, float y, float centerZ, float radius, float speed,
                      float r, float g, float b);
    void drawFish(const Fish& f);
    void drawFishBody(float r, float g, float b);
    void drawFishFins(float r, float g, float b, float wag);

    void addBubbleSource(float x, float z);
    void drawBubbles();
    void drawCurtain();

public:
    MarineActors();
    ~MarineActors();
    void init(TextureManager& texMgr);
    void update(float dt);
    void draw();
};