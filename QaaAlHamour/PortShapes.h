#pragma once
// كُتب هذا الملف بمساعدة الذكاء الاصطناعي (Claude) ومصرّح عنه في تقرير المشروع.
#include <windows.h>
#include <gl/GL.h>
#include <cmath>

// أشكال بسيطة مشتركة بين كل كلاسات الميناء.
// كلها inline لأن الملف بينعمله include بأكثر من مكان.
namespace PortShapes {

    const float PI = 3.14159265f;

    // لون المادة + قوة اللمعة (الإضاءة عند الفريق مفعّلة بـ GL_COLOR_MATERIAL)
    inline void setColor(float r, float g, float b, float shine = 0.0f, float alpha = 1.0f) {
        GLfloat spec[4] = { shine, shine, shine, 1.0f };
        glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, spec);
        glMaterialf(GL_FRONT_AND_BACK, GL_SHININESS, 40.0f);
        glColor4f(r, g, b, alpha);
    }

    // توهج ذاتي للمصابيح (بدون استخدام ضوء OpenGL إضافي)
    inline void setGlow(float r, float g, float b) {
        GLfloat e[4] = { r, g, b, 1.0f };
        glMaterialfv(GL_FRONT_AND_BACK, GL_EMISSION, e);
    }

    // صندوق مركزه نقطة الأصل. texScale = كم مرة تتكرر الصورة بكل وحدة طول
    inline void box(float w, float h, float d, float texScale = 0.3f) {
        float x = w * 0.5f, y = h * 0.5f, z = d * 0.5f;
        float u = w * texScale, v = h * texScale, t = d * texScale;
        glBegin(GL_QUADS);
            glNormal3f(0, 0, 1);   // أمام
            glTexCoord2f(0, 0); glVertex3f(-x, -y, z);  glTexCoord2f(u, 0); glVertex3f(x, -y, z);
            glTexCoord2f(u, v); glVertex3f(x, y, z);    glTexCoord2f(0, v); glVertex3f(-x, y, z);
            glNormal3f(0, 0, -1);  // خلف
            glTexCoord2f(0, 0); glVertex3f(x, -y, -z);  glTexCoord2f(u, 0); glVertex3f(-x, -y, -z);
            glTexCoord2f(u, v); glVertex3f(-x, y, -z);  glTexCoord2f(0, v); glVertex3f(x, y, -z);
            glNormal3f(1, 0, 0);   // يمين
            glTexCoord2f(0, 0); glVertex3f(x, -y, z);   glTexCoord2f(t, 0); glVertex3f(x, -y, -z);
            glTexCoord2f(t, v); glVertex3f(x, y, -z);   glTexCoord2f(0, v); glVertex3f(x, y, z);
            glNormal3f(-1, 0, 0);  // يسار
            glTexCoord2f(0, 0); glVertex3f(-x, -y, -z); glTexCoord2f(t, 0); glVertex3f(-x, -y, z);
            glTexCoord2f(t, v); glVertex3f(-x, y, z);   glTexCoord2f(0, v); glVertex3f(-x, y, -z);
            glNormal3f(0, 1, 0);   // فوق
            glTexCoord2f(0, 0); glVertex3f(-x, y, z);   glTexCoord2f(u, 0); glVertex3f(x, y, z);
            glTexCoord2f(u, t); glVertex3f(x, y, -z);   glTexCoord2f(0, t); glVertex3f(-x, y, -z);
            glNormal3f(0, -1, 0);  // تحت
            glTexCoord2f(0, 0); glVertex3f(-x, -y, -z); glTexCoord2f(u, 0); glVertex3f(x, -y, -z);
            glTexCoord2f(u, t); glVertex3f(x, -y, z);   glTexCoord2f(0, t); glVertex3f(-x, -y, z);
        glEnd();
    }

    // نفس الصندوق لكن بمركز محدد
    inline void boxAt(float cx, float cy, float cz, float w, float h, float d, float texScale = 0.3f) {
        glPushMatrix();
        glTranslatef(cx, cy, cz);
        box(w, h, d, texScale);
        glPopMatrix();
    }

    // أسطوانة (أو مخروط) قاعدتها عند y = 0 وترتفع للأعلى
    inline void cylinder(float rBottom, float rTop, float h, int seg = 16) {
        glBegin(GL_QUAD_STRIP);
        for (int i = 0; i <= seg; i++) {
            float a = 2.0f * PI * i / seg, c = cosf(a), s = sinf(a);
            glNormal3f(c, (rBottom - rTop) / h, s);
            glTexCoord2f(2.0f * i / seg, 0.0f);     glVertex3f(c * rBottom, 0.0f, s * rBottom);
            glTexCoord2f(2.0f * i / seg, h * 0.5f); glVertex3f(c * rTop, h, s * rTop);
        }
        glEnd();
        for (int k = 0; k < 2; k++) {               // الغطاء السفلي ثم العلوي
            float y = (k == 0) ? 0.0f : h;
            float r = (k == 0) ? rBottom : rTop;
            glNormal3f(0.0f, (k == 0) ? -1.0f : 1.0f, 0.0f);
            glBegin(GL_TRIANGLE_FAN);
            glTexCoord2f(0.5f, 0.5f); glVertex3f(0.0f, y, 0.0f);
            for (int i = 0; i <= seg; i++) {
                float a = 2.0f * PI * i / seg;
                glTexCoord2f(0.5f + 0.5f * cosf(a), 0.5f + 0.5f * sinf(a));
                glVertex3f(cosf(a) * r, y, sinf(a) * r);
            }
            glEnd();
        }
    }

    inline void cylinderAt(float x, float y, float z, float rBottom, float rTop, float h, int seg = 16) {
        glPushMatrix();
        glTranslatef(x, y, z);
        cylinder(rBottom, rTop, h, seg);
        glPopMatrix();
    }

    // كرة بنصف قطر r (مع glScalef بتصير بيضوية)
    inline void sphere(float r, int slices = 20, int stacks = 14) {
        for (int i = 0; i < stacks; i++) {
            float a0 = PI * i / stacks - PI * 0.5f;
            float a1 = PI * (i + 1) / stacks - PI * 0.5f;
            glBegin(GL_QUAD_STRIP);
            for (int j = 0; j <= slices; j++) {
                float b = 2.0f * PI * j / slices, c = cosf(b), s = sinf(b);
                glNormal3f(c * cosf(a1), sinf(a1), s * cosf(a1));
                glVertex3f(r * c * cosf(a1), r * sinf(a1), r * s * cosf(a1));
                glNormal3f(c * cosf(a0), sinf(a0), s * cosf(a0));
                glVertex3f(r * c * cosf(a0), r * sinf(a0), r * s * cosf(a0));
            }
            glEnd();
        }
    }

    // حلقة حول محور Z. إذا stripes = true بتصير أحمر/أبيض متل طوق النجاة
    inline void torus(float R, float r, bool stripes = false, int seg = 24, int sides = 10) {
        for (int i = 0; i < seg; i++) {
            if (stripes) {
                if ((i / 3) % 2 == 0) setColor(0.85f, 0.18f, 0.14f);
                else                  setColor(0.95f, 0.95f, 0.92f);
            }
            float a0 = 2.0f * PI * i / seg, a1 = 2.0f * PI * (i + 1) / seg;
            glBegin(GL_QUAD_STRIP);
            for (int j = 0; j <= sides; j++) {
                float b = 2.0f * PI * j / sides;
                float ring = R + r * cosf(b), z = r * sinf(b);
                glNormal3f(cosf(a0) * cosf(b), sinf(a0) * cosf(b), sinf(b));
                glVertex3f(cosf(a0) * ring, sinf(a0) * ring, z);
                glNormal3f(cosf(a1) * cosf(b), sinf(a1) * cosf(b), sinf(b));
                glVertex3f(cosf(a1) * ring, sinf(a1) * ring, z);
            }
            glEnd();
        }
    }

    // قضيب بين نقطتين (للحبال والمواسير)
    inline void rod(float x1, float y1, float z1, float x2, float y2, float z2, float r) {
        float dx = x2 - x1, dy = y2 - y1, dz = z2 - z1;
        float len = sqrtf(dx * dx + dy * dy + dz * dz);
        if (len < 0.0001f) return;
        glPushMatrix();
        glTranslatef(x1, y1, z1);
        // ندوّر محور Y حتى ينطبق على اتجاه القضيب
        float angle = acosf(dy / len) * 180.0f / PI;
        if (dx * dx + dz * dz > 0.000001f) glRotatef(angle, dz, 0.0f, -dx);
        else if (dy < 0.0f)                glRotatef(180.0f, 1.0f, 0.0f, 0.0f);
        cylinder(r, r, len, 8);
        glPopMatrix();
    }

    // حبل متدلي بين نقطتين
    inline void rope(float x1, float y1, float z1, float x2, float y2, float z2, float sag) {
        const int n = 8;
        for (int i = 0; i < n; i++) {
            float a = (float)i / n, b = (float)(i + 1) / n;
            rod(x1 + (x2 - x1) * a, y1 + (y2 - y1) * a - sag * 4.0f * a * (1 - a), z1 + (z2 - z1) * a,
                x1 + (x2 - x1) * b, y1 + (y2 - y1) * b - sag * 4.0f * b * (1 - b), z1 + (z2 - z1) * b, 0.05f);
        }
    }

    // مروحة حول محور X
    inline void propeller(float radius, float angle, int blades) {
        glPushMatrix();
        glRotatef(angle, 1, 0, 0);
        for (int i = 0; i < blades; i++) {
            glPushMatrix();
            glRotatef(360.0f * i / blades, 1, 0, 0);
            glTranslatef(0.0f, radius * 0.5f, 0.0f);
            glRotatef(35.0f, 0, 1, 0);           // ميلان الشفرة
            box(0.06f, radius, radius * 0.45f);
            glPopMatrix();
        }
        glPopMatrix();
    }
}
