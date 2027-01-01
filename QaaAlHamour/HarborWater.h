#pragma once
// كُتب هذا الملف بمساعدة الذكاء الاصطناعي (Claude) ومصرّح عنه في تقرير المشروع.
#include "PortEntity.h"
#include "Shoreline.h"

// خليج طبيعي: شاطئ رملي متدرج، وماء بيغمق لونه كلما بعدنا عن الشاطئ، ورغوة على الحافة.
// y = ارتفاع سطح الماء، وقاع البحر تحته بنفس المسافة.
class HarborWater : public PortEntity {
private:
    enum { BANK = 7, RINGS = 16 };
    Shoreline shore;
    GLuint bankList;      // الشاطئ ثابت فبينحفظ بـ Display List
    float time;

    float waveHeight(float px, float pz) const {
        return 0.05f * sinf(px * 0.8f + time * 1.6f) + 0.04f * sinf(pz * 1.1f - time * 1.2f);
    }

    // نقطة على الشاطئ: r من 0 (تحت الماء) إلى BANK-1 (مستوى القاع من برّا)
    void bankPoint(int i, int r, float* p) const {
        static const float dist[BANK] = { -2.4f, -1.2f, 0.0f, 0.9f, 1.7f, 2.5f, 3.3f };
        const float ground = -y + 0.03f;
        const float h[BANK] = { ground, -0.45f, 0.0f, 0.15f, 0.06f, -0.40f, ground };
        i %= Shoreline::COUNT;
        float a = 2.0f * PortShapes::PI * i / Shoreline::COUNT;
        p[0] = shore.x(i, dist[r]);
        p[1] = h[r];
        p[2] = shore.z(i, dist[r]);
        // كثبان خفيفة غير منتظمة على قمة الشاطئ
        if (r == 3 || r == 4) p[1] += 0.07f * sinf(a * 9.0f) + 0.05f * sinf(a * 23.0f + 1.0f);
    }

    void bankVertex(int i, int r) const {
        float p[3], e[3], w[3], n[3], s[3];
        bankPoint(i, r, p);
        bankPoint(i + 1, r, e);
        bankPoint(i + Shoreline::COUNT - 1, r, w);
        bankPoint(i, (r < BANK - 1) ? r + 1 : r, n);
        bankPoint(i, (r > 0) ? r - 1 : r, s);
        float ux = e[0] - w[0], uy = e[1] - w[1], uz = e[2] - w[2];
        float vx = n[0] - s[0], vy = n[1] - s[1], vz = n[2] - s[2];
        float nx = uy * vz - uz * vy, ny = uz * vx - ux * vz, nz = ux * vy - uy * vx;
        if (ny < 0.0f) { nx = -nx; ny = -ny; nz = -nz; }
        glNormal3f(nx, ny, nz);
        glTexCoord2f(p[0] * 0.034f, p[2] * 0.034f);
        glVertex3fv(p);
    }

    // نقطة على سطح الماء: t = 0 بوسط الخليج، 1 عند الشاطئ
    void waterVertex(int i, float t) const {
        const float cx = 9.0f, cz = -2.5f;
        float px = cx + (shore.x(i, 0.25f) - cx) * t;
        float pz = cz + (shore.z(i, 0.25f) - cz) * t;
        float shallow = t * t * t;
        glColor4f(0.04f + 0.30f * shallow, 0.34f + 0.42f * shallow, 0.58f + 0.20f * shallow, 0.84f - 0.42f * shallow);
        glNormal3f(-0.05f * cosf(px * 0.8f + time * 1.6f), 1.0f, -0.05f * cosf(pz * 1.1f - time * 1.2f));
        glVertex3f(px, waveHeight(px, pz) * (1.0f - 0.6f * shallow), pz);
    }

protected:
    virtual void draw() { glCallList(bankList); }

    virtual void drawTransparent() {
        noTexture();
        PortShapes::setColor(1, 1, 1, 0.4f);
        for (int r = 0; r < RINGS; r++) {
            float t0 = (float)r / RINGS, t1 = (float)(r + 1) / RINGS;
            glBegin(GL_QUAD_STRIP);
            for (int i = 0; i <= Shoreline::COUNT; i++) {
                waterVertex(i, t0);
                waterVertex(i, t1);
            }
            glEnd();
        }

        // رغوة بتقرب وتبعد عن الشاطئ مع الموج
        PortShapes::setColor(1, 1, 1);
        glNormal3f(0, 1, 0);
        glBegin(GL_QUAD_STRIP);
        for (int i = 0; i <= Shoreline::COUNT; i++) {
            float a = 2.0f * PortShapes::PI * (i % Shoreline::COUNT) / Shoreline::COUNT;
            float d = -0.35f + 0.25f * sinf(time * 1.1f + a * 7.0f);
            float w = 0.32f + 0.14f * sinf(a * 31.0f + time);
            glColor4f(1, 1, 1, 0.65f);
            glVertex3f(shore.x(i, d), 0.09f, shore.z(i, d));
            glColor4f(1, 1, 1, 0.0f);
            glVertex3f(shore.x(i, d - w * 2.0f), 0.09f, shore.z(i, d - w * 2.0f));
        }
        glEnd();
    }

public:
    HarborWater(float px, float py, float pz) : PortEntity(px, py, pz), bankList(0), time(0.0f) {}

    virtual void init(TextureManager& texMgr) {
        PortEntity::init(texMgr);
        bankList = glGenLists(1);
        glNewList(bankList, GL_COMPILE);
        useTexture("sand");
        PortShapes::setColor(0.95f, 0.90f, 0.74f);
        for (int r = 0; r < BANK - 1; r++) {
            glBegin(GL_QUAD_STRIP);
            for (int i = 0; i <= Shoreline::COUNT; i++) {
                bankVertex(i, r);
                bankVertex(i, r + 1);
            }
            glEnd();
        }
        noTexture();
        glEndList();
    }

    virtual void update(float dt) { time += dt; }
};
