#pragma once
// كُتب هذا الملف بمساعدة الذكاء الاصطناعي (Claude) ومصرّح عنه في تقرير المشروع.
#include "PortEntity.h"

// كشك الميناء: جدران بنوافذ، باب بدرفتين، سقف مقوّس، وتفاصيل داخلية.
// y = 0 محلياً هو أرضية الكشك، والباب باتجاه +Z.
class PortBooth : public PortEntity {
private:
    float half;          // نصف ضلع الكشك
    float wallH;         // ارتفاع الجدران
    float doorHalf;      // نصف عرض فتحة الباب
    float doorH;
    bool  doorOpen;
    float doorAngle;

    // جدار فيه نافذة بالمنتصف، مبني من 4 قطع، وممتد على X
    void wallWithWindow() {
        float L = half * 2.0f, winHalf = 1.3f, y0 = 1.2f, y1 = 2.7f, t = 0.25f;
        float sideW = half - winHalf;
        useTexture("harbor_metal");
        PortShapes::setColor(0.72f, 0.80f, 0.86f, 0.2f);
        PortShapes::boxAt(0, y0 * 0.5f, 0, L, y0, t, 0.25f);
        PortShapes::boxAt(0, (y1 + wallH) * 0.5f, 0, L, wallH - y1, t, 0.25f);
        PortShapes::boxAt(-winHalf - sideW * 0.5f, (y0 + y1) * 0.5f, 0, sideW, y1 - y0, t, 0.25f);
        PortShapes::boxAt( winHalf + sideW * 0.5f, (y0 + y1) * 0.5f, 0, sideW, y1 - y0, t, 0.25f);
        // إطار النافذة
        useTexture("harbor_wood");
        PortShapes::setColor(0.72f, 0.36f, 0.24f);
        PortShapes::boxAt(0, y0, 0, winHalf * 2 + 0.2f, 0.14f, t + 0.14f);
        PortShapes::boxAt(0, y1, 0, winHalf * 2 + 0.2f, 0.14f, t + 0.14f);
        PortShapes::boxAt(-winHalf, (y0 + y1) * 0.5f, 0, 0.14f, y1 - y0, t + 0.14f);
        PortShapes::boxAt( winHalf, (y0 + y1) * 0.5f, 0, 0.14f, y1 - y0, t + 0.14f);
        PortShapes::boxAt(0, (y0 + y1) * 0.5f, 0, 0.08f, y1 - y0, 0.1f);
    }

    // الانتقال إلى مكان أحد الجدران الثلاثة (0 خلف، 1 يمين، 2 يسار)
    void toWall(int i) {
        float p = half - 0.125f;
        if (i == 0) glTranslatef(0, 0, -p);
        else {
            glTranslatef((i == 1) ? p : -p, 0, 0);
            glRotatef(90, 0, 1, 0);
        }
    }

    // الانتقال إلى مفصل الدرفة وتدويرها، وبعدها الدرفة ممتدة نحو الوسط
    void toDoorLeaf(int side) {
        glTranslatef(side * doorHalf, 0, half - 0.125f);
        glRotatef(side * doorAngle, 0, 1, 0);
        glTranslatef(-side * doorHalf * 0.5f, 0, 0);
    }

    void drawFront() {
        float sideW = half - doorHalf, zf = half - 0.125f;
        useTexture("harbor_metal");
        PortShapes::setColor(0.72f, 0.80f, 0.86f, 0.2f);
        PortShapes::boxAt(-doorHalf - sideW * 0.5f, wallH * 0.5f, zf, sideW, wallH, 0.25f, 0.25f);
        PortShapes::boxAt( doorHalf + sideW * 0.5f, wallH * 0.5f, zf, sideW, wallH, 0.25f, 0.25f);
        PortShapes::boxAt(0, (doorH + wallH) * 0.5f, zf, doorHalf * 2, wallH - doorH, 0.25f, 0.25f);

        useTexture("harbor_wood");
        PortShapes::setColor(0.72f, 0.36f, 0.24f);      // إطار الباب وزوايا الكشك
        PortShapes::boxAt(-doorHalf - 0.07f, doorH * 0.5f, zf, 0.14f, doorH, 0.4f);
        PortShapes::boxAt( doorHalf + 0.07f, doorH * 0.5f, zf, 0.14f, doorH, 0.4f);
        PortShapes::boxAt(0, doorH + 0.07f, zf, doorHalf * 2 + 0.28f, 0.14f, 0.4f);
        for (int a = -1; a <= 1; a += 2)
            for (int b = -1; b <= 1; b += 2)
                PortShapes::boxAt(a * zf, wallH * 0.5f, b * zf, 0.34f, wallH, 0.34f);
    }

    void drawDoorLeaves() {
        float w = doorHalf - 0.03f, h = doorH - 0.06f;
        for (int side = -1; side <= 1; side += 2) {
            glPushMatrix();
            toDoorLeaf(side);
            useTexture("harbor_wood");
            PortShapes::setColor(0.80f, 0.56f, 0.34f);
            PortShapes::boxAt(0, 0.65f, 0, w, 1.2f, 0.10f);                      // النصف السفلي خشب
            PortShapes::boxAt(0, h - 0.08f, 0, w, 0.18f, 0.10f);                 // إطار الزجاج
            PortShapes::boxAt(-w * 0.5f + 0.08f, 1.9f, 0, 0.16f, 1.45f, 0.10f);
            PortShapes::boxAt( w * 0.5f - 0.08f, 1.9f, 0, 0.16f, 1.45f, 0.10f);
            noTexture();
            PortShapes::setColor(0.85f, 0.70f, 0.30f, 0.8f);                     // المقبض
            glPushMatrix();
            glTranslatef(-side * (w * 0.5f - 0.15f), 1.15f, 0.12f);
            PortShapes::sphere(0.07f, 10, 8);
            glTranslatef(0, 0, -0.24f);
            PortShapes::sphere(0.07f, 10, 8);
            glPopMatrix();
            glPopMatrix();
        }
    }

    void drawRoof() {
        const int n = 14;
        float rx = half + 0.35f, ry = 1.25f, d = half * 2 + 0.8f;
        useTexture("harbor_metal");
        PortShapes::setColor(0.62f, 0.70f, 0.78f, 0.35f);
        for (int i = 0; i < n; i++) {
            float a0 = PortShapes::PI * i / n, a1 = PortShapes::PI * (i + 1) / n;
            float x0 = cosf(a0) * rx, y0 = sinf(a0) * ry, x1 = cosf(a1) * rx, y1 = sinf(a1) * ry;
            glPushMatrix();
            glTranslatef((x0 + x1) * 0.5f, wallH + (y0 + y1) * 0.5f, 0);
            glRotatef(atan2f(y1 - y0, x1 - x0) * 180.0f / PortShapes::PI, 0, 0, 1);
            float seg = sqrtf((x1 - x0) * (x1 - x0) + (y1 - y0) * (y1 - y0));
            PortShapes::box(seg + 0.06f, 0.12f, d, 0.25f);
            glPopMatrix();
        }
        // سد الفتحة المقوّسة من الأمام والخلف بخشب
        useTexture("harbor_wood");
        PortShapes::setColor(0.70f, 0.50f, 0.32f);
        for (int s = -1; s <= 1; s += 2) {
            glNormal3f(0, 0, (float)s);
            glBegin(GL_TRIANGLE_FAN);
            glTexCoord2f(0, 0); glVertex3f(0, wallH, s * half);
            for (int i = 0; i <= n; i++) {
                float a = PortShapes::PI * i / n;
                glTexCoord2f(cosf(a), sinf(a) * 0.5f);
                glVertex3f(cosf(a) * rx, wallH + sinf(a) * ry, s * half);
            }
            glEnd();
        }
        noTexture();
        PortShapes::setColor(0.45f, 0.50f, 0.56f, 0.5f);    // المدخنة
        PortShapes::cylinderAt(-1.1f, wallH + 0.9f, -1.0f, 0.18f, 0.18f, 1.1f, 12);
        PortShapes::cylinderAt(-1.1f, wallH + 2.0f, -1.0f, 0.34f, 0.02f, 0.3f, 12);
    }

    void drawSign() {
        const float w = 1.7f, h = 0.425f, cy = wallH + 0.35f, zs = half + 0.52f;
        useTexture("harbor_wood");
        PortShapes::setColor(0.60f, 0.42f, 0.26f);
        PortShapes::boxAt(0, cy, zs - 0.07f, w * 2 + 0.16f, h * 2 + 0.16f, 0.12f);
        useTexture("harbor_sign");
        PortShapes::setColor(1, 1, 1);
        glBegin(GL_QUADS);
        glNormal3f(0, 0, 1);
        glTexCoord2f(0, 0); glVertex3f(-w, cy - h, zs);
        glTexCoord2f(1, 0); glVertex3f( w, cy - h, zs);
        glTexCoord2f(1, 1); glVertex3f( w, cy + h, zs);
        glTexCoord2f(0, 1); glVertex3f(-w, cy + h, zs);
        glEnd();
    }

    void drawInterior() {
        // طاولة عند الجدار الخلفي
        useTexture("harbor_wood");
        PortShapes::setColor(0.66f, 0.44f, 0.27f);
        PortShapes::boxAt(0, 1.0f, -1.75f, 2.8f, 0.1f, 1.0f);
        for (int a = -1; a <= 1; a += 2)
            for (int b = -1; b <= 1; b += 2)
                PortShapes::boxAt(a * 1.28f, 0.48f, -1.75f + b * 0.4f, 0.12f, 0.96f, 0.12f);
        // كرسي دائري
        PortShapes::cylinderAt(0.2f, 0, -0.75f, 0.10f, 0.07f, 0.6f, 10);
        PortShapes::cylinderAt(0.2f, 0.6f, -0.75f, 0.32f, 0.32f, 0.08f, 16);
        // رف عليه مرطبانات
        PortShapes::boxAt(-2.05f, 0.9f, 0.9f, 0.4f, 0.07f, 1.6f);
        noTexture();
        for (int i = 0; i < 3; i++) {
            PortShapes::setColor(0.85f - i * 0.25f, 0.35f + i * 0.2f, 0.30f + i * 0.2f, 0.6f);
            PortShapes::cylinderAt(-2.05f, 0.94f, 0.4f + i * 0.5f, 0.12f, 0.12f, 0.24f, 12);
        }
        // دفتر الميناء مفتوح على الطاولة
        PortShapes::setColor(0.95f, 0.92f, 0.82f);
        PortShapes::boxAt(0.24f, 1.07f, -1.6f, 0.38f, 0.04f, 0.5f);
        PortShapes::boxAt(0.64f, 1.07f, -1.6f, 0.38f, 0.04f, 0.5f);
        PortShapes::setColor(0.50f, 0.18f, 0.15f);
        PortShapes::boxAt(0.44f, 1.05f, -1.6f, 0.86f, 0.03f, 0.56f);
        // مقود سفينة معلّق بين الباب والزاوية من الداخل
        glPushMatrix();
        glTranslatef(1.82f, 1.8f, half - 0.36f);
        PortShapes::setColor(0.55f, 0.35f, 0.20f, 0.3f);
        PortShapes::torus(0.30f, 0.04f);
        for (int i = 0; i < 4; i++) {
            glPushMatrix();
            glRotatef(45.0f * i, 0, 0, 1);
            PortShapes::box(0.84f, 0.05f, 0.05f);
            glPopMatrix();
        }
        glPopMatrix();
        // فانوس مضيء على الطاولة
        PortShapes::setColor(0.55f, 0.42f, 0.20f, 0.7f);
        PortShapes::cylinderAt(-0.8f, 1.05f, -1.75f, 0.17f, 0.15f, 0.08f, 12);
        PortShapes::cylinderAt(-0.8f, 1.47f, -1.75f, 0.17f, 0.05f, 0.12f, 12);
        glPushMatrix();
        glTranslatef(-0.8f, 1.66f, -1.75f);
        PortShapes::torus(0.1f, 0.015f, false, 16, 6);
        glPopMatrix();
        PortShapes::setGlow(0.95f, 0.72f, 0.28f);
        PortShapes::setColor(1.0f, 0.85f, 0.45f);
        PortShapes::cylinderAt(-0.8f, 1.13f, -1.75f, 0.11f, 0.11f, 0.34f, 12);
        PortShapes::setGlow(0, 0, 0);
    }

protected:
    virtual void draw() {
        for (int i = 0; i < 3; i++) {
            glPushMatrix();
            toWall(i);
            wallWithWindow();
            glPopMatrix();
        }
        drawFront();
        drawDoorLeaves();
        drawRoof();
        drawSign();
        drawInterior();
    }

    // الزجاج: 3 نوافذ + زجاج درفتي الباب (بيتحرك مع الباب)
    virtual void drawTransparent() {
        noTexture();
        PortShapes::setColor(0.60f, 0.88f, 0.96f, 0.9f, 0.28f);
        for (int i = 0; i < 3; i++) {
            glPushMatrix();
            toWall(i);
            PortShapes::boxAt(0, 1.95f, 0, 2.5f, 1.4f, 0.04f);
            glPopMatrix();
        }
        for (int side = -1; side <= 1; side += 2) {
            glPushMatrix();
            toDoorLeaf(side);
            PortShapes::boxAt(0, 1.88f, 0, doorHalf - 0.35f, 1.3f, 0.04f);
            glPopMatrix();
        }
    }

public:
    PortBooth(float px, float py, float pz)
        : PortEntity(px, py, pz), half(2.5f), wallH(3.4f), doorHalf(1.2f), doorH(2.7f),
          doorOpen(false), doorAngle(0.0f) {}

    void toggleDoor() { doorOpen = !doorOpen; }

    // زاوية الباب بتقرب من الهدف بسرعة ثابتة
    virtual void update(float dt) {
        float target = doorOpen ? 100.0f : 0.0f;
        float step = 130.0f * dt;
        if (doorAngle < target)      { doorAngle += step; if (doorAngle > target) doorAngle = target; }
        else if (doorAngle > target) { doorAngle -= step; if (doorAngle < target) doorAngle = target; }
    }

    // كل جدار لحاله، وفتحة الباب فاضية حتى يدخل اللاعب
    virtual void addColliders(CameraCollision& cam, float ox, float oz) {
        float cx = ox + x, cz = oz + z, t = 0.25f, top = y + wallH + 1.2f;
        cam.addCollider(cx - half, y, cz - half, cx + half, top, cz - half + t);              // خلف
        cam.addCollider(cx - half, y, cz - half, cx - half + t, top, cz + half);              // يسار
        cam.addCollider(cx + half - t, y, cz - half, cx + half, top, cz + half);              // يمين
        cam.addCollider(cx - half, y, cz + half - t, cx - doorHalf, top, cz + half);          // يسار الباب
        cam.addCollider(cx + doorHalf, y, cz + half - t, cx + half, top, cz + half);          // يمين الباب
        cam.addCollider(cx - doorHalf, y + doorH, cz + half - t, cx + doorHalf, top, cz + half); // فوق الباب
        cam.addCollider(cx - half, y + wallH, cz - half, cx + half, top, cz + half);          // السقف
        cam.addCollider(cx - 1.4f, y, cz - 2.25f, cx + 1.4f, y + 1.05f, cz - 1.25f);          // الطاولة
    }
};
