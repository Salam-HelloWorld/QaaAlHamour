#pragma once
// كُتب هذا الملف بمساعدة الذكاء الاصطناعي (Claude) ومصرّح عنه في تقرير المشروع.
#include "PortEntity.h"

// أساس مجرد لكل مركبة مائية: التمايل والمروحة والتشغيل/الإيقاف مشتركين،
// وكل ابن بيحدد مساره (move) وشكله (draw). مقدمة المركبة باتجاه +X.
class WaterCraft : public PortEntity {
protected:
    float baseY;
    float bobTime;      // للتمايل: شغّال دائماً
    float travelTime;   // للمسار: بيوقف لما تتوقف المركبة
    float propAngle;
    bool  moving;

    virtual void move(float dt) = 0;

public:
    WaterCraft(float px, float py, float pz)
        : PortEntity(px, py, pz), baseY(py), bobTime(0.0f), travelTime(0.0f), propAngle(0.0f), moving(true) {}

    void toggle() { moving = !moving; }

    virtual void update(float dt) {
        bobTime += dt;
        y = baseY + 0.07f * sinf(bobTime * 1.4f);
        if (moving) {
            travelTime += dt;
            move(dt);
        }
    }

    float getX() const { return x; }
    float getY() const { return y; }
    float getZ() const { return z; }
    float getAngle() const { return rotY; }
};
