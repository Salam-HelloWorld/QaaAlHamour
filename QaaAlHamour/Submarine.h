#pragma once
// كُتب هذا الملف بمساعدة الذكاء الاصطناعي (Claude) ومصرّح عنه في تقرير المشروع.
#include "WaterCraft.h"

// غواصة بتروح وترجع بخط مستقيم جنب الرصيف.
class Submarine : public WaterCraft {
private:
    float startX, range;

    void porthole(float px, float py, float pz, float r) {
        glPushMatrix();
        glTranslatef(px, py, pz);
        PortShapes::setColor(0.45f, 0.52f, 0.60f, 0.8f);
        PortShapes::torus(r, r * 0.22f, false, 20, 8);
        PortShapes::setColor(0.35f, 0.75f, 0.92f, 1.0f);
        glScalef(1, 1, 0.35f);
        PortShapes::sphere(r * 0.95f, 14, 10);
        glPopMatrix();
    }

protected:
    // 1 - cos بيعطي حركة ناعمة: بطيئة عند الأطراف وسريعة بالوسط
    virtual void move(float dt) {
        const float w = 0.35f;
        x = startX + range * 0.5f * (1.0f - cosf(travelTime * w));
        float speed = range * 0.5f * w * sinf(travelTime * w);
        propAngle += speed * 260.0f * dt;     // المروحة بتعكس اتجاهها مع الرجوع
    }

    virtual void draw() {
        glRotatef(2.5f * sinf(bobTime * 0.9f), 0, 0, 1);
        noTexture();

        PortShapes::setColor(0.95f, 0.76f, 0.16f, 0.7f);      // الجسم
        glPushMatrix();
        glScalef(3.6f, 1.2f, 1.2f);
        PortShapes::sphere(1.0f, 28, 20);
        glPopMatrix();

        glPushMatrix();                                        // البرج
        glTranslatef(0.4f, 0.9f, 0);
        glScalef(1.5f, 1, 1);
        PortShapes::cylinder(0.62f, 0.5f, 1.0f, 20);
        PortShapes::setColor(0.80f, 0.58f, 0.10f, 0.6f);
        PortShapes::cylinderAt(0, 0.95f, 0, 0.56f, 0.56f, 0.12f, 20);
        glPopMatrix();

        PortShapes::setColor(0.45f, 0.52f, 0.60f, 0.8f);      // المنظار
        PortShapes::cylinderAt(0.7f, 1.9f, 0, 0.08f, 0.08f, 0.9f, 10);
        PortShapes::rod(0.7f, 2.75f, 0, 1.1f, 2.75f, 0, 0.11f);

        for (int s = -1; s <= 1; s += 2) {                     // النوافذ من الجهتين
            porthole(-1.3f, 0.25f, s * 1.10f, 0.28f);
            porthole( 0.1f, 0.25f, s * 1.18f, 0.28f);
            porthole( 1.5f, 0.25f, s * 1.07f, 0.28f);
            porthole( 0.4f, 1.45f, s * 0.56f, 0.20f);
        }

        PortShapes::setColor(0.80f, 0.58f, 0.10f, 0.6f);      // الزعانف
        PortShapes::boxAt(-2.9f, 0.75f, 0, 0.9f, 1.1f, 0.1f);
        PortShapes::boxAt(-2.9f, 0, 0, 0.8f, 0.1f, 2.6f);

        PortShapes::setGlow(0.8f, 0.8f, 0.6f);                // كشاف أمامي
        PortShapes::setColor(1, 1, 0.85f);
        glPushMatrix();
        glTranslatef(3.45f, 0, 0);
        PortShapes::sphere(0.25f, 12, 8);
        glPopMatrix();
        PortShapes::setGlow(0, 0, 0);

        PortShapes::setColor(0.45f, 0.52f, 0.60f, 0.8f);      // المروحة
        PortShapes::rod(-3.4f, 0, 0, -3.95f, 0, 0, 0.12f);
        glPushMatrix();
        glTranslatef(-3.85f, 0, 0);
        PortShapes::propeller(0.75f, propAngle, 4);
        glPopMatrix();
    }

public:
    Submarine(float px, float py, float pz, float travelRange)
        : WaterCraft(px, py, pz), startX(px), range(travelRange) {}
};
