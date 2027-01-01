#pragma once
// كُتب هذا الملف بمساعدة الذكاء الاصطناعي (Claude) ومصرّح عنه في تقرير المشروع.
#include "PortEntity.h"

// عوامة بتطلع وتنزل وتتمايل مع الموج. phase بيخلي كل عوامة بتوقيت مختلف.
class Buoy : public PortEntity {
private:
    float baseY, phase, time;
    bool  striped;     // شكل مخطط طويل، أو كرة ملونة

protected:
    virtual void draw() {
        glRotatef(9.0f * sinf(time * 1.3f + phase), 1, 0, 0);
        glRotatef(7.0f * cosf(time * 1.1f + phase), 0, 0, 1);
        noTexture();
        if (striped) {
            PortShapes::setColor(0.90f, 0.72f, 0.20f, 0.4f);
            PortShapes::cylinderAt(0, -0.25f, 0, 0.45f, 0.55f, 0.35f);
            for (int i = 0; i < 4; i++) {
                if (i % 2 == 0) PortShapes::setColor(0.85f, 0.18f, 0.14f, 0.4f);
                else            PortShapes::setColor(0.95f, 0.95f, 0.92f, 0.4f);
                PortShapes::cylinderAt(0, 0.1f + i * 0.28f, 0, 0.36f - i * 0.06f, 0.30f - i * 0.06f, 0.28f);
            }
        } else {
            PortShapes::setColor(0.85f, 0.20f, 0.15f, 0.5f);
            PortShapes::sphere(0.5f);
            PortShapes::setColor(0.90f, 0.72f, 0.20f, 0.5f);
            PortShapes::cylinderAt(0, 0.45f, 0, 0.14f, 0.10f, 0.75f, 10);
        }
        PortShapes::setGlow(0.8f, 0.55f, 0.15f);      // لمبة تحذير برأس العوامة
        PortShapes::setColor(1.0f, 0.85f, 0.40f);
        glTranslatef(0, 1.28f, 0);
        PortShapes::sphere(0.12f, 10, 8);
        PortShapes::setGlow(0, 0, 0);
    }

public:
    Buoy(float px, float py, float pz, float ph, bool isStriped)
        : PortEntity(px, py, pz), baseY(py), phase(ph), time(0.0f), striped(isStriped) {}

    virtual void update(float dt) {
        time += dt;
        y = baseY + 0.10f * sinf(time * 1.5f + phase);
        rotY += 12.0f * dt;
        if (rotY > 360.0f) rotY -= 360.0f;
    }
};
