#pragma once
// كُتب هذا الملف بمساعدة الذكاء الاصطناعي (Claude) ومصرّح عنه في تقرير المشروع.
#include "PortEntity.h"

// الرصيف الخشبي: ألواح، أعمدة، حبال، منحدر، أرضية الكشك، عمود المصباح، وأغراض.
// كله ثابت، لذلك بينرسم مرة واحدة داخل Display List.
// y = 0 محلياً هو سطح الرصيف.
class Dock : public PortEntity {
private:
    GLuint listId;
    float length, width;     // امتداد الرصيف على X وعلى Z
    float boothSize;         // ضلع أرضية الكشك المربعة

    // مجموعة ألواح متلاصقة تغطي مستطيلاً
    void planks(float x0, float x1, float z0, float z1) {
        const float step = 0.65f;
        int n = (int)((x1 - x0) / step + 0.5f);
        float w = (x1 - x0) / n;
        for (int i = 0; i < n; i++) {
            float shade = (i % 3 == 0) ? 0.82f : ((i % 3 == 1) ? 0.92f : 1.0f);
            PortShapes::setColor(0.85f * shade, 0.66f * shade, 0.44f * shade);
            PortShapes::boxAt(x0 + w * (i + 0.5f), -0.08f, (z0 + z1) * 0.5f, w - 0.05f, 0.16f, z1 - z0);
        }
    }

    // عمود خشبي مغروس بالقاع وملفوف بحبل
    void post(float px, float pz, float top) {
        useTexture("harbor_wood");
        PortShapes::setColor(0.62f, 0.44f, 0.28f);
        PortShapes::cylinderAt(px, -y, pz, 0.30f, 0.27f, y + top);
        noTexture();
        PortShapes::setColor(0.80f, 0.68f, 0.44f);
        for (int i = 0; i < 3; i++) {
            glPushMatrix();
            glTranslatef(px, top - 0.45f + i * 0.10f, pz);
            glRotatef(90, 1, 0, 0);
            PortShapes::torus(0.30f, 0.05f, false, 16, 6);
            glPopMatrix();
        }
    }

    void lifeRing(float px, float pz) {
        glPushMatrix();
        glTranslatef(px, 0.1f, pz);
        PortShapes::torus(0.42f, 0.12f, true);
        glPopMatrix();
    }

    void crate(float px, float pz, float s, float angle) {
        glPushMatrix();
        glTranslatef(px, s * 0.5f, pz);
        glRotatef(angle, 0, 1, 0);
        useTexture("harbor_wood");
        PortShapes::setColor(0.88f, 0.68f, 0.42f);
        PortShapes::box(s, s, s, 0.6f);
        PortShapes::setColor(0.55f, 0.38f, 0.22f);      // إطار الصندوق
        float h = s * 0.5f;
        for (int a = -1; a <= 1; a += 2)
            for (int b = -1; b <= 1; b += 2) {
                PortShapes::boxAt(a * h, 0, b * h, 0.1f, s + 0.1f, 0.1f);
                PortShapes::boxAt(0, a * h, b * h, s + 0.1f, 0.1f, 0.1f);
                PortShapes::boxAt(a * h, b * h, 0, 0.1f, 0.1f, s + 0.1f);
            }
        glPopMatrix();
    }

    void barrel(float px, float pz) {
        glPushMatrix();
        glTranslatef(px, 0, pz);
        useTexture("harbor_wood");
        PortShapes::setColor(0.72f, 0.48f, 0.28f);
        PortShapes::cylinder(0.38f, 0.48f, 0.5f);       // النصف السفلي بيتوسع
        PortShapes::cylinderAt(0, 0.5f, 0, 0.48f, 0.38f, 0.5f);
        noTexture();
        PortShapes::setColor(0.35f, 0.36f, 0.38f, 0.4f);
        PortShapes::cylinderAt(0, 0.16f, 0, 0.44f, 0.45f, 0.07f);
        PortShapes::cylinderAt(0, 0.77f, 0, 0.45f, 0.44f, 0.07f);
        glPopMatrix();
    }

    void ropeCoil(float px, float pz) {
        noTexture();
        PortShapes::setColor(0.80f, 0.68f, 0.44f);
        for (int i = 0; i < 4; i++) {
            glPushMatrix();
            glTranslatef(px, 0.06f + (i % 2) * 0.1f, pz);
            glRotatef(90, 1, 0, 0);
            PortShapes::torus(0.55f - i * 0.11f, 0.06f, false, 20, 6);
            glPopMatrix();
        }
    }

    // مربط حديدي للسفن
    void bollard(float px, float pz) {
        noTexture();
        PortShapes::setColor(0.33f, 0.37f, 0.42f, 0.5f);
        PortShapes::cylinderAt(px, 0, pz, 0.22f, 0.16f, 0.35f);
        PortShapes::cylinderAt(px, 0.35f, pz, 0.27f, 0.27f, 0.12f);
    }

    void lampPost(float px, float pz) {
        useTexture("harbor_wood");
        PortShapes::setColor(0.58f, 0.42f, 0.27f);
        PortShapes::cylinderAt(px, 0, pz, 0.13f, 0.10f, 4.9f, 10);
        PortShapes::boxAt(px - 0.5f, 4.6f, pz, 1.2f, 0.12f, 0.12f);
        PortShapes::rod(px, 4.1f, pz, px - 0.6f, 4.55f, pz, 0.05f);
        noTexture();
        PortShapes::setColor(0.25f, 0.27f, 0.30f, 0.5f);
        PortShapes::cylinderAt(px, 0, pz, 0.24f, 0.18f, 0.5f, 10);
        float lx = px - 0.9f;
        PortShapes::cylinderAt(lx, 4.33f, pz, 0.28f, 0.06f, 0.22f, 8);
        PortShapes::cylinderAt(lx, 3.78f, pz, 0.20f, 0.20f, 0.06f, 8);
        PortShapes::setGlow(0.95f, 0.75f, 0.30f);         // اللمبة بتبين مضيئة
        PortShapes::setColor(1.0f, 0.90f, 0.55f);
        PortShapes::cylinderAt(lx, 3.84f, pz, 0.15f, 0.18f, 0.49f, 8);
        PortShapes::setGlow(0, 0, 0);
    }

    void build() {
        float hx = length * 0.5f, hz = width * 0.5f;

        // أرضية الرصيف وأرضية الكشك الملاصقة لبدايته
        useTexture("harbor_wood");
        planks(-hx, hx, -hz, hz);
        planks(-hx, -hx + boothSize, -hz - boothSize, -hz);

        // عوارض حاملة تحت الألواح
        PortShapes::setColor(0.50f, 0.36f, 0.24f);
        PortShapes::boxAt(0, -0.28f,  hz - 0.3f, length, 0.24f, 0.24f);
        PortShapes::boxAt(0, -0.28f, -hz + 0.3f, length, 0.24f, 0.24f);
        PortShapes::boxAt(-hx + boothSize * 0.5f, -0.28f, -hz - boothSize + 0.3f, boothSize, 0.24f, 0.24f);

        // المنحدر: من سطح الرصيف إلى الرمل على امتداد 4 وحدات
        const float run = 4.0f;
        float rampLen = sqrtf(run * run + y * y);
        glPushMatrix();
        glTranslatef(-hx, 0, 0);
        glRotatef(atan2f(y, run) * 180.0f / PortShapes::PI, 0, 0, 1);
        planks(-rampLen, 0, -hz, hz);
        glPopMatrix();

        // الأعمدة والحبال: الجهة الأمامية كاملة، والخلفية بعد الكشك فقط
        const int n = 5;
        for (int i = 0; i <= n; i++) {
            float px = -hx + 0.3f + (length - 0.6f) * i / n;
            post(px, hz + 0.1f, 0.9f);
            if (i > 0) {
                float prev = -hx + 0.3f + (length - 0.6f) * (i - 1) / n;
                if (i != 3) PortShapes::rope(prev, 0.6f, hz + 0.1f, px, 0.6f, hz + 0.1f, 0.25f);
            }
            if (px > -hx + boothSize + 0.5f) post(px, -hz - 0.1f, 0.9f);
        }
        post(-hx + 0.3f, -hz - boothSize + 0.2f, 0.5f);
        post(-hx + boothSize + 0.1f, -hz - boothSize + 0.2f, 0.9f);
        post(-hx + boothSize + 0.1f, -hz - 0.1f, 0.9f);
        PortShapes::rope(-hx + boothSize + 0.1f, 0.6f, -hz - boothSize + 0.2f,
                         -hx + boothSize + 0.1f, 0.6f, -hz - 0.1f, 0.25f);

        for (int i = 1; i <= n; i += 2)
            lifeRing(-hx + 0.3f + (length - 0.6f) * i / n, hz + 0.52f);

        // الأغراض
        crate(hx - 1.2f, 1.4f, 1.0f, 12.0f);
        crate(hx - 2.5f, 1.6f, 0.8f, -20.0f);
        barrel(hx - 3.2f, -1.7f);
        barrel(-hx + boothSize + 0.9f, -1.8f);
        ropeCoil(-hx + 9.0f, 1.3f);
        bollard(2.0f, -hz + 0.5f);
        bollard(7.0f, hz - 0.5f);
        lampPost(hx - 1.0f, -hz + 1.0f);
        noTexture();
    }

protected:
    virtual void draw() { glCallList(listId); }

public:
    Dock(float px, float py, float pz, float len, float wid, float booth)
        : PortEntity(px, py, pz), listId(0), length(len), width(wid), boothSize(booth) {}

    virtual void init(TextureManager& texMgr) {
        PortEntity::init(texMgr);
        listId = glGenLists(1);
        glNewList(listId, GL_COMPILE);
        build();
        glEndList();
    }

    virtual void addColliders(CameraCollision& cam, float ox, float oz) {
        float cx = ox + x, cz = oz + z, hx = length * 0.5f, hz = width * 0.5f;
        cam.addCollider(cx - hx, 0, cz - hz, cx + hx, y, cz + hz);                                 // الرصيف
        cam.addCollider(cx - hx, 0, cz - hz - boothSize, cx - hx + boothSize, y, cz - hz);         // أرضية الكشك
        cam.addCollider(cx + hx - 1.15f, y, cz - hz + 0.85f, cx + hx - 0.85f, y + 4.9f, cz - hz + 1.15f); // عمود المصباح
        cam.addCollider(cx + hx - 1.8f, y, cz + 0.8f, cx + hx - 0.6f, y + 1.0f, cz + 2.0f);        // الصندوق الكبير
    }
};
