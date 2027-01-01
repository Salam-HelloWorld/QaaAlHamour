#pragma once
// كُتب هذا الملف بمساعدة الذكاء الاصطناعي (Claude) ومصرّح عنه في تقرير المشروع.
#include "PortEntity.h"
#include "Shoreline.h"

// طبيعة الشاطئ: صخور وأعشاب بحرية ومرجان أنبوبي موزعة على طول خط الماء.
// y = ارتفاع سطح الماء. كلها ثابتة ضمن Display List.
class ShoreDecor : public PortEntity {
private:
    Shoreline shore;
    GLuint listId;

    // صخرة غير منتظمة: كرة مشوّهة بموجات sin
    void rock(float s, int seed) {
        const int slices = 12, stacks = 8;
        useTexture("rock");
        PortShapes::setColor(0.74f, 0.74f, 0.86f);
        for (int i = 0; i < stacks; i++) {
            glBegin(GL_QUAD_STRIP);
            for (int j = 0; j <= slices; j++)
                for (int k = 1; k >= 0; k--) {
                    float a = PortShapes::PI * (i + k) / stacks - PortShapes::PI * 0.5f;
                    float b = 2.0f * PortShapes::PI * (j % slices) / slices;
                    float nx = cosf(a) * cosf(b), ny = sinf(a), nz = cosf(a) * sinf(b);
                    float r = s * (1.0f + 0.16f * sinf(nx * 4.0f + seed) + 0.14f * sinf(nz * 5.0f + seed * 2.0f)
                                        + 0.10f * sinf(ny * 6.0f + seed * 3.0f));
                    glNormal3f(nx, ny, nz);
                    glTexCoord2f((float)j / slices * 2.0f, (float)(i + k) / stacks);
                    glVertex3f(nx * r * 1.25f, ny * r * 0.8f, nz * r);
                }
            glEnd();
        }
    }

    void seaweed(int seed) {
        noTexture();
        for (int b = 0; b < 5; b++) {
            float a = b * 1.3f + seed, h = 1.1f + 0.35f * ((b * 7 + seed) % 4);
            float ox = 0.28f * cosf(a), oz = 0.28f * sinf(a);
            PortShapes::setColor(0.16f + 0.05f * (b % 3), 0.52f + 0.07f * (b % 2), 0.24f);
            for (int side = 0; side < 2; side++) {
                // وجهين متعامدين حتى يبين النبات من كل الجهات
                glNormal3f(side ? 0.0f : 0.6f, 0.5f, side ? 0.6f : 0.0f);
                glBegin(GL_TRIANGLE_STRIP);
                for (int k = 0; k <= 8; k++) {
                    float t = k / 8.0f, w = 0.11f * (1.0f - t) + 0.005f;
                    float sway = 0.16f * sinf(t * 6.0f + a) * t;
                    glVertex3f(ox + sway + (side ? w : 0), h * t - 0.2f, oz + sway + (side ? 0 : w));
                    glVertex3f(ox + sway - (side ? w : 0), h * t - 0.2f, oz + sway - (side ? 0 : w));
                }
                glEnd();
            }
        }
    }

    void tubeCoral(int seed) {
        noTexture();
        for (int i = 0; i < 4; i++) {
            float a = i * 1.7f + seed, h = 0.55f + 0.25f * ((i * 3 + seed) % 3);
            glPushMatrix();
            glTranslatef(0.33f * cosf(a), -0.15f, 0.33f * sinf(a));
            glRotatef(12.0f, sinf(a), 0, -cosf(a));
            if (seed % 2) PortShapes::setColor(0.72f, 0.36f, 0.70f, 0.2f);
            else          PortShapes::setColor(0.93f, 0.48f, 0.38f, 0.2f);
            PortShapes::cylinder(0.13f, 0.20f, h, 12);
            PortShapes::setColor(0.35f, 0.16f, 0.34f);
            PortShapes::cylinderAt(0, h, 0, 0.14f, 0.14f, 0.01f, 12);
            glPopMatrix();
        }
    }

protected:
    virtual void draw() { glCallList(listId); }

public:
    ShoreDecor(float px, float py, float pz) : PortEntity(px, py, pz), listId(0) {}

    virtual void init(TextureManager& texMgr) {
        PortEntity::init(texMgr);
        listId = glGenLists(1);
        glNewList(listId, GL_COMPILE);
        int n = 0;
        for (int i = 2; i < Shoreline::COUNT; i += 3, n++) {
            // أماكن شبه عشوائية لكن ثابتة بكل تشغيل
            float d = 0.5f + 1.2f * sinf(i * 2.3f);
            float px = shore.x(i, d), pz = shore.z(i, d);
            // نترك منطقة الكشك وبداية الرصيف فاضية
            if (px < -11.0f && pz > -11.0f && pz < 5.0f) continue;
            float ground = (d < 0.0f) ? d * 0.38f : 0.05f;
            glPushMatrix();
            glTranslatef(px, ground, pz);
            glRotatef(i * 67.0f, 0, 1, 0);
            int kind = n % 5;
            if (kind == 0 || kind == 3) {
                float s = 0.45f + 0.4f * fabsf(sinf(i * 1.7f));
                rock(s, i);
                glTranslatef(s * 1.5f, -0.1f, s * 0.5f);
                rock(s * 0.55f, i + 1);
            }
            else if (kind == 1 || kind == 4) seaweed(i);
            else                             tubeCoral(i);
            glPopMatrix();
        }
        noTexture();
        glEndList();
    }
};
