#pragma once
// كُتب هذا الملف بمساعدة الذكاء الاصطناعي (Claude) ومصرّح عنه في تقرير المشروع.
#include <windows.h>
#include <gl/GL.h>
#include <string>
#include "TextureManager.h"
#include "CameraCollision.h"
#include "PortShapes.h"

// الكلاس الأساس المجرد: كل عنصر بالميناء بيرث منه.
// المواقع نسبةً لنقطة الميناء وليست إحداثيات العالم.
class PortEntity {
protected:
    float x, y, z;
    float rotY;              // الدوران حول المحور العمودي بالدرجات
    TextureManager* tex;

    virtual void draw() = 0;            // الأجزاء المعتمة: إجباري على كل ابن
    virtual void drawTransparent() {}   // الأجزاء الشفافة: اختياري

    // تشغيل الإكساء فقط إذا كانت الصورة محمّلة فعلاً
    void useTexture(const std::string& name) {
        if (tex != NULL && tex->get(name) != 0) {
            glEnable(GL_TEXTURE_2D);
            tex->bind(name);
        } else {
            glDisable(GL_TEXTURE_2D);
        }
    }
    void noTexture() { glDisable(GL_TEXTURE_2D); }

public:
    PortEntity(float px, float py, float pz) : x(px), y(py), z(pz), rotY(0.0f), tex(NULL) {}
    virtual ~PortEntity() {}

    virtual void init(TextureManager& texMgr) { tex = &texMgr; }
    virtual void addColliders(CameraCollision& cam, float ox, float oz) {}
    virtual void update(float dt) {}

    // نفس الخطوات لكل العناصر: احفظ المصفوفة، انقل، دوّر، ارسم، رجّع المصفوفة
    void render() {
        glPushMatrix();
        glTranslatef(x, y, z);
        glRotatef(rotY, 0, 1, 0);
        draw();
        noTexture();
        glPopMatrix();
    }
    void renderTransparent() {
        glPushMatrix();
        glTranslatef(x, y, z);
        glRotatef(rotY, 0, 1, 0);
        drawTransparent();
        noTexture();
        glPopMatrix();
    }
};
