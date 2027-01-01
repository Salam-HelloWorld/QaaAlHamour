#pragma once
// كُتب هذا الملف بمساعدة الذكاء الاصطناعي (Claude) ومصرّح عنه في تقرير المشروع.
#include "WaterCraft.h"

// قارب خشبي بمحرك خلفي بيدور على مسار بيضوي.
class Boat : public WaterCraft {
private:
    float centerX, centerZ, radiusX, radiusZ;

    // وجه رباعي مع حساب الـ normal من أضلاعه. flip بيقلب الاتجاه للوجه الداخلي
    static void quad(const float* a, const float* b, const float* c, const float* d, bool flip) {
        float u[3], v[3];
        for (int i = 0; i < 3; i++) { u[i] = c[i] - a[i]; v[i] = d[i] - b[i]; }
        float s = flip ? -1.0f : 1.0f;
        glNormal3f(s * (u[1] * v[2] - u[2] * v[1]), s * (u[2] * v[0] - u[0] * v[2]), s * (u[0] * v[1] - u[1] * v[0]));
        glTexCoord2f(a[0] * 0.4f, a[1]); glVertex3fv(a);
        glTexCoord2f(b[0] * 0.4f, b[1]); glVertex3fv(b);
        glTexCoord2f(c[0] * 0.4f, c[1]); glVertex3fv(c);
        glTexCoord2f(d[0] * 0.4f, d[1]); glVertex3fv(d);
    }

    // الهيكل مبني من مقاطع من المؤخرة للمقدمة. inset > 0 بيعطي الوجه الداخلي
    void hull(float inset, bool inside) {
        const int n = 6;
        const float px[n]  = { -2.0f, -1.0f, 0.0f, 1.0f, 1.7f, 2.3f };
        const float w[n]   = { 0.80f, 0.95f, 0.95f, 0.78f, 0.45f, 0.03f };
        const float top[n] = { 0.55f, 0.52f, 0.52f, 0.60f, 0.72f, 0.88f };
        glBegin(GL_QUADS);
        for (int i = 0; i < n - 1; i++) {
            for (int s = -1; s <= 1; s += 2) {
                float w0 = (w[i] > inset) ? w[i] - inset : 0.0f;
                float w1 = (w[i + 1] > inset) ? w[i + 1] - inset : 0.0f;
                float x0 = px[i] + ((i == 0) ? inset : 0.0f);
                float a[3] = { x0,        -0.45f, s * w0 * 0.65f };
                float b[3] = { px[i + 1], -0.45f, s * w1 * 0.65f };
                float c[3] = { px[i + 1], top[i + 1], s * w1 };
                float d[3] = { x0,        top[i],     s * w0 };
                quad(a, b, c, d, (s < 0) != inside);
            }
        }
        float x0 = px[0] + inset, w0 = w[0] - inset;            // لوح المؤخرة
        float a[3] = { x0, -0.45f, -w0 * 0.65f }, b[3] = { x0, -0.45f, w0 * 0.65f };
        float c[3] = { x0, top[0], w0 },          d[3] = { x0, top[0], -w0 };
        quad(a, b, c, d, inside);
        glEnd();

        if (inside) {                                           // الأرضية
            glNormal3f(0, 1, 0);
            glBegin(GL_TRIANGLE_STRIP);
            for (int i = 0; i < n; i++) {
                float ww = w[i] * 0.84f - inset;
                if (ww < 0.0f) ww = 0.0f;
                glTexCoord2f(px[i] * 0.4f, 0); glVertex3f(px[i], 0.0f, -ww);
                glTexCoord2f(px[i] * 0.4f, 0.6f); glVertex3f(px[i], 0.0f, ww);
            }
            glEnd();
        } else {                                                // حافة علوية
            for (int i = 0; i < n - 1; i++)
                for (int s = -1; s <= 1; s += 2)
                    PortShapes::rod(px[i], top[i], s * w[i], px[i + 1], top[i + 1], s * w[i + 1], 0.06f);
            PortShapes::rod(px[0], top[0], -w[0], px[0], top[0], w[0], 0.06f);
        }
    }

protected:
    virtual void move(float dt) {
        float a = travelTime * 0.4f;
        x = centerX + radiusX * cosf(a);
        z = centerZ + radiusZ * sinf(a);
        // اتجاه الحركة = مشتقة الموقع، ومنه زاوية المقدمة
        float dx = -radiusX * sinf(a), dz = radiusZ * cosf(a);
        rotY = atan2f(-dz, dx) * 180.0f / PortShapes::PI;
        propAngle += 900.0f * dt;
        if (propAngle > 360.0f) propAngle -= 360.0f;
    }

    virtual void draw() {
        glRotatef(3.0f * sinf(bobTime * 1.7f), 1, 0, 0);
        useTexture("harbor_wood");
        PortShapes::setColor(0.95f, 0.90f, 0.82f, 0.2f);
        hull(0.0f, false);
        PortShapes::setColor(0.72f, 0.50f, 0.32f);
        hull(0.07f, true);
        PortShapes::boxAt(-0.9f, 0.28f, 0, 0.45f, 0.08f, 1.55f);   // مقاعد
        PortShapes::boxAt( 0.2f, 0.28f, 0, 0.45f, 0.08f, 1.55f);
        PortShapes::boxAt( 1.0f, 0.30f, 0, 0.12f, 0.6f, 0.9f);     // لوحة القيادة
        noTexture();

        glPushMatrix();                                            // المقود
        glTranslatef(0.86f, 0.62f, 0);
        glRotatef(70, 0, 1, 0);
        PortShapes::setColor(0.40f, 0.25f, 0.15f, 0.3f);
        PortShapes::torus(0.22f, 0.03f, false, 18, 6);
        PortShapes::box(0.44f, 0.04f, 0.04f);
        PortShapes::box(0.04f, 0.44f, 0.04f);
        glPopMatrix();

        PortShapes::setColor(0.35f, 0.42f, 0.50f, 0.6f);           // المحرك
        PortShapes::boxAt(-2.2f, 0.75f, 0, 0.45f, 0.5f, 0.4f);
        PortShapes::setColor(0.25f, 0.28f, 0.32f, 0.5f);
        PortShapes::boxAt(-2.25f, 0.05f, 0, 0.18f, 1.0f, 0.16f);
        glPushMatrix();
        glTranslatef(-2.42f, -0.38f, 0);
        PortShapes::propeller(0.24f, propAngle, 3);
        glPopMatrix();
    }

public:
    Boat(float cx, float py, float cz, float rx, float rz)
        : WaterCraft(cx, py, cz), centerX(cx), centerZ(cz), radiusX(rx), radiusZ(rz) {
        move(0.0f);      // حتى يبدأ على المسار وليس بالمركز
    }
};
