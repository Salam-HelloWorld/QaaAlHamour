#include "NeighborhoodBuilder.h"
#include <cmath>

static const float PI_N = 3.14159265f;

// دوال داخلية لحساب انحناء الأناناس البيضاوي الحقيقي (قبة مفلطحة ومدوّرة)
static float getPineappleTheta(float t) {
    return (-0.18f + t * 0.64f) * PI_N;
}

static float getPineappleY(float t) {
    float theta0 = -0.18f * PI_N;
    return 9.5f * (sinf(getPineappleTheta(t)) - sinf(theta0));
}

static float getPineappleR(float t) {
    return 6.8f * cosf(getPineappleTheta(t));
}

// فحص هل النقطة تقع داخل فتحة الباب المقوّس الأمامي (+Z)
static bool isInsideDoorArch(float x, float y, float z, float archRadius, float rectH) {
    if (z <= 0.0f) return false;
    if (y <= rectH) {
        return fabsf(x) < archRadius;
    }
    float dy = y - rectH;
    return (x * x + dy * dy) < (archRadius * archRadius);
}

// فحص هل النقطة تقع داخل فتحة أحد شباكي الأناناس لتفريغهما من الخارج والداخل
// فحص هل النقطة تقع داخل فتحة أحد شباكي الأناناس لتفريغهما بدقة تحت الإطار المعدني
static bool isInsidePineappleWindow(float x, float y, float z, float scale) {
    // 1. الشباك العلوي الأيسر (في غرفة النوم بالطابق الثاني)
    {
        float wt = 0.52f;
        float wy = getPineappleY(wt);
        float wr = getPineappleR(wt) - 0.11f; // منتصف سماكة الجدار
        float wang = 118.0f * PI_N / 180.0f;
        float wx = cosf(wang) * wr;
        float wz = sinf(wang) * wr;
        float dx = x - wx, dy = y - wy, dz = z - wz;
        float holeR = 1.37f * scale;
        if (dx * dx + dy * dy + dz * dz < holeR * holeR) return true;
    }
    // 2. الشباك السفلي الأيمن (في غرفة المعيشة بالطابق الأول)
    {
        float wt = 0.18f;
        float wy = getPineappleY(wt);
        float wr = getPineappleR(wt) - 0.11f; // منتصف سماكة الجدار
        float wang = 52.0f * PI_N / 180.0f;
        float wx = cosf(wang) * wr;
        float wz = sinf(wang) * wr;
        float dx = x - wx, dy = y - wy, dz = z - wz;
        float holeR = 1.28f * scale;
        if (dx * dx + dy * dy + dz * dz < holeR * holeR) return true;
    }
    return false;
}
NeighborhoodBuilder::NeighborhoodBuilder() {
    texManager = NULL;
    quad = NULL;

    doorOpen = false;
    oKeyWasPressed = false;
    doorAngle = 0.0f;

    squidDoorOpen = false;
    iKeyWasPressed = false;
    squidDoorAngle = 0.0f;

    patrickRockOpen = false;
    uKeyWasPressed = false;
    patrickRockAngle = 0.0f;

    hasPineappleTex = false;
    hasWoodTex = false;
}

NeighborhoodBuilder::~NeighborhoodBuilder() {
    if (quad != NULL) {
        gluDeleteQuadric(quad);
        quad = NULL;
    }
}

void NeighborhoodBuilder::init(TextureManager& texMgr, CameraCollision& cam) {
    texManager = &texMgr;
    quad = gluNewQuadric();
    gluQuadricNormals(quad, GLU_SMOOTH);
    gluQuadricTexture(quad, GL_TRUE);

    // محاولة تحميل صور إكساء اختيارية إن وُجدت في مجلد المشروع
    hasPineappleTex = texManager->loadBMP("pineapple", "assets/textures/pineapple.bmp");
    hasWoodTex      = texManager->loadBMP("wood_floor", "assets/textures/wood_floor.bmp");

    // --- تسجيل صناديق التصادم (AABB) في الربع الأول (X < 0, Z < 0) ---

    // 1. جدران منزل الأناناس عند (-22, 0, -26) مع ترك فتحة الباب الأمامي للدخول
    cam.addCollider(-29.2f, 0.0f, -33.2f, -14.8f, 15.0f, -31.8f); // الجدار الخلفي
    cam.addCollider(-29.2f, 0.0f, -32.8f, -27.8f, 15.0f, -19.2f); // الجدار الأيسر
    cam.addCollider(-16.2f, 0.0f, -32.8f, -14.8f, 15.0f, -19.2f); // الجدار الأيمن
    cam.addCollider(-28.8f, 0.0f, -20.2f, -23.9f, 15.0f, -18.5f); // الأمامي يسار الباب
    cam.addCollider(-20.1f, 0.0f, -20.2f, -15.2f, 15.0f, -18.5f); // الأمامي يمين الباب

    // 2. جدران منزل شفيق عند (-42, 0, -26) مع ترك فتحة الباب الأمامي للدخول
    cam.addCollider(-47.5f, 0.0f, -31.5f, -36.5f, 20.0f, -30.2f); // الجدار الخلفي
    cam.addCollider(-47.5f, 0.0f, -31.2f, -46.2f, 20.0f, -20.8f); // الجدار الأيسر
    cam.addCollider(-37.8f, 0.0f, -31.2f, -36.5f, 20.0f, -20.8f); // الجدار الأيمن
    cam.addCollider(-47.2f, 0.0f, -21.6f, -43.7f, 20.0f, -20.2f); // الأمامي يسار الباب
    cam.addCollider(-40.3f, 0.0f, -21.6f, -36.8f, 20.0f, -20.2f); // الأمامي يمين الباب

    // 3. تصادم خفيف عند مفصلة صخرة بسيط الخلفية (-62, 0, -26)
    cam.addCollider(-68.2f, 0.0f, -33.0f, -55.8f, 7.0f, -31.5f);
}

void NeighborhoodBuilder::update(float dt, const bool keys[256]) {
    // 1. فتح وإغلاق باب منزل الأناناس بزر O
    if (keys['O']) {
        if (!oKeyWasPressed) {
            doorOpen = !doorOpen;
            oKeyWasPressed = true;
        }
    } else {
        oKeyWasPressed = false;
    }

    float targetPineapple = doorOpen ? 85.0f : 0.0f;
    if (doorAngle < targetPineapple) {
        doorAngle += 120.0f * dt;
        if (doorAngle > targetPineapple) doorAngle = targetPineapple;
    } else if (doorAngle > targetPineapple) {
        doorAngle -= 120.0f * dt;
        if (doorAngle < targetPineapple) doorAngle = targetPineapple;
    }

    // 2. فتح وإغلاق باب منزل شفيق بزر I
    if (keys['I']) {
        if (!iKeyWasPressed) {
            squidDoorOpen = !squidDoorOpen;
            iKeyWasPressed = true;
        }
    } else {
        iKeyWasPressed = false;
    }

    float targetSquid = squidDoorOpen ? 85.0f : 0.0f;
    if (squidDoorAngle < targetSquid) {
        squidDoorAngle += 120.0f * dt;
        if (squidDoorAngle > targetSquid) squidDoorAngle = targetSquid;
    } else if (squidDoorAngle > targetSquid) {
        squidDoorAngle -= 120.0f * dt;
        if (squidDoorAngle < targetSquid) squidDoorAngle = targetSquid;
    }

    // 3. رفع وإغلاق صخرة منزل بسيط بزر U
    if (keys['U']) {
        if (!uKeyWasPressed) {
            patrickRockOpen = !patrickRockOpen;
            uKeyWasPressed = true;
        }
    } else {
        uKeyWasPressed = false;
    }

    float targetRock = patrickRockOpen ? 68.0f : 0.0f;
    if (patrickRockAngle < targetRock) {
        patrickRockAngle += 95.0f * dt;
        if (patrickRockAngle > targetRock) patrickRockAngle = targetRock;
    } else if (patrickRockAngle > targetRock) {
        patrickRockAngle -= 95.0f * dt;
        if (patrickRockAngle < targetRock) patrickRockAngle = targetRock;
    }
}

float NeighborhoodBuilder::getPineappleRadius(float t) {
    return getPineappleR(t);
}

// دالة مساعدة لرسم متوازي مستطيلات بأبعاد محددة
void NeighborhoodBuilder::drawBox(float x, float y, float z, float w, float h, float d) {
    float hw = w * 0.5f;
    float hh = h * 0.5f;
    float hd = d * 0.5f;

    glPushMatrix();
    glTranslatef(x, y, z);
    glBegin(GL_QUADS);
    glNormal3f(0, 0, 1);
    glVertex3f(-hw, -hh,  hd); glVertex3f( hw, -hh,  hd);
    glVertex3f( hw,  hh,  hd); glVertex3f(-hw,  hh,  hd);
    glNormal3f(0, 0, -1);
    glVertex3f( hw, -hh, -hd); glVertex3f(-hw, -hh, -hd);
    glVertex3f(-hw,  hh, -hd); glVertex3f( hw,  hh, -hd);
    glNormal3f(-1, 0, 0);
    glVertex3f(-hw, -hh, -hd); glVertex3f(-hw, -hh,  hd);
    glVertex3f(-hw,  hh,  hd); glVertex3f(-hw,  hh, -hd);
    glNormal3f(1, 0, 0);
    glVertex3f( hw, -hh,  hd); glVertex3f( hw, -hh, -hd);
    glVertex3f( hw,  hh, -hd); glVertex3f( hw,  hh,  hd);
    glNormal3f(0, 1, 0);
    glVertex3f(-hw,  hh,  hd); glVertex3f( hw,  hh,  hd);
    glVertex3f( hw,  hh, -hd); glVertex3f(-hw,  hh, -hd);
    glNormal3f(0, -1, 0);
    glVertex3f(-hw, -hh, -hd); glVertex3f( hw, -hh, -hd);
    glVertex3f( hw, -hh,  hd); glVertex3f(-hw, -hh,  hd);
    glEnd();
    glPopMatrix();
}

// دالة لرسم لوح باب مقوّس من الأعلى (مستطيل سفلي + نصف دائرة علوية)
void NeighborhoodBuilder::drawArchedSolid(float width, float rectH, float depth) {
    float r = width * 0.5f;
    float hd = depth * 0.5f;
    int segs = 24;

    drawBox(0.0f, rectH * 0.5f, 0.0f, width, rectH, depth);

    glBegin(GL_TRIANGLE_FAN);
    glNormal3f(0.0f, 0.0f, 1.0f);
    glVertex3f(0.0f, rectH, hd);
    for (int i = 0; i <= segs; i++) {
        float a = (float)i / segs * PI_N;
        glVertex3f(cosf(a) * r, rectH + sinf(a) * r, hd);
    }
    glEnd();

    glBegin(GL_TRIANGLE_FAN);
    glNormal3f(0.0f, 0.0f, -1.0f);
    glVertex3f(0.0f, rectH, -hd);
    for (int i = segs; i >= 0; i--) {
        float a = (float)i / segs * PI_N;
        glVertex3f(cosf(a) * r, rectH + sinf(a) * r, -hd);
    }
    glEnd();

    glBegin(GL_QUAD_STRIP);
    for (int i = 0; i <= segs; i++) {
        float a = (float)i / segs * PI_N;
        glNormal3f(cosf(a), sinf(a), 0.0f);
        glVertex3f(cosf(a) * r, rectH + sinf(a) * r,  hd);
        glVertex3f(cosf(a) * r, rectH + sinf(a) * r, -hd);
    }
    glEnd();
}

// دالة لرسم إطار باب مقوّس ثلاثي الأبعاد
void NeighborhoodBuilder::drawArchedFrame(float innerW, float rectH, float thickness, float depth) {
    float rIn  = innerW * 0.5f;
    float rOut = rIn + thickness;
    float hd   = depth * 0.5f;
    int segs   = 24;

    drawBox(-(rIn + thickness * 0.5f), rectH * 0.5f, 0.0f, thickness, rectH, depth);
    drawBox( (rIn + thickness * 0.5f), rectH * 0.5f, 0.0f, thickness, rectH, depth);

    glBegin(GL_QUAD_STRIP);
    glNormal3f(0.0f, 0.0f, 1.0f);
    for (int i = 0; i <= segs; i++) {
        float a = (float)i / segs * PI_N;
        glVertex3f(cosf(a) * rOut, rectH + sinf(a) * rOut, hd);
        glVertex3f(cosf(a) * rIn,  rectH + sinf(a) * rIn,  hd);
    }
    glEnd();

    glBegin(GL_QUAD_STRIP);
    glNormal3f(0.0f, 0.0f, -1.0f);
    for (int i = 0; i <= segs; i++) {
        float a = (float)i / segs * PI_N;
        glVertex3f(cosf(a) * rIn,  rectH + sinf(a) * rIn,  -hd);
        glVertex3f(cosf(a) * rOut, rectH + sinf(a) * rOut, -hd);
    }
    glEnd();

    glBegin(GL_QUAD_STRIP);
    for (int i = 0; i <= segs; i++) {
        float a = (float)i / segs * PI_N;
        glNormal3f(cosf(a), sinf(a), 0.0f);
        glVertex3f(cosf(a) * rOut, rectH + sinf(a) * rOut,  hd);
        glVertex3f(cosf(a) * rOut, rectH + sinf(a) * rOut, -hd);
    }
    glEnd();

    glBegin(GL_QUAD_STRIP);
    for (int i = 0; i <= segs; i++) {
        float a = (float)i / segs * PI_N;
        glNormal3f(-cosf(a), -sinf(a), 0.0f);
        glVertex3f(cosf(a) * rIn, rectH + sinf(a) * rIn, -hd);
        glVertex3f(cosf(a) * rIn, rectH + sinf(a) * rIn,  hd);
    }
    glEnd();
}

// دالة لرسم نافذة دائرية مفرّغة تماماً (بإطار معدني داخلي وخارجي وزجاج شفاف يُرى من الطرفين)
// دالة لرسم نافذة دائرية مفرّغة ومتوسّطة تماماً على الجدار
void NeighborhoodBuilder::drawPorthole(float radius, float depth) {
    float innerR = radius * 0.66f; // إطار معدني عريض يغطي حافة القصّ بالكامل

    glPushMatrix();
    glTranslatef(0.0f, 0.0f, -depth * 0.5f); // توسيط الشباك بحيث يمتد بالتساوي للداخل والخارج

    // 1. الأسطوانة المعدنية الخارجية والداخلية لنفق الشباك
    glColor3f(0.50f, 0.62f, 0.72f);
    gluCylinder(quad, radius, radius, depth, 28, 1);
    glColor3f(0.42f, 0.54f, 0.64f);
    gluCylinder(quad, innerR, innerR, depth, 28, 1);

    // 2. الحلقة المعدنية الخارجية
    glPushMatrix();
    glTranslatef(0.0f, 0.0f, depth);
    glColor3f(0.58f, 0.70f, 0.80f);
    gluDisk(quad, innerR, radius, 28, 1);
    glPopMatrix();

    // 3. الحلقة المعدنية الداخلية
    glPushMatrix();
    glRotatef(180.0f, 0.0f, 1.0f, 0.0f);
    glColor3f(0.48f, 0.60f, 0.70f);
    gluDisk(quad, innerR, radius, 28, 1);
    glPopMatrix();

    // 4. الزجاج الأزرق الشفاف في منتصف الشباك
    // 4. الزجاج الأزرق الشفاف مع لمعة زجاجية وخصائص لمعان للإضاءة
    glPushMatrix();
    glTranslatef(0.0f, 0.0f, depth * 0.5f);

    // تجهيز خصائص لمعان الزجاج (تعمل تلقائياً عند تفعيل الإضاءة في LightingManager)
    GLfloat glassSpec[] = { 1.0f, 1.0f, 1.0f, 1.0f };
    GLfloat noSpec[]    = { 0.0f, 0.0f, 0.0f, 1.0f };
    glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, glassSpec);
    glMaterialf(GL_FRONT_AND_BACK, GL_SHININESS, 120.0f);

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE);

    // لوح الزجاج الأزرق الشفاف (يسمح برؤية الداخل مع وضوح وجود الزجاج)
    glColor4f(0.55f, 0.85f, 0.96f, 0.40f);
    gluDisk(quad, 0.0f, innerR, 28, 1);

    // خطّا اللمعة المائلان على سطح الزجاج (من الأمام والخلف)
    glPushMatrix();
    glRotatef(35.0f, 0.0f, 0.0f, 1.0f);
    glColor4f(1.0f, 1.0f, 1.0f, 0.45f);
    glBegin(GL_QUADS);
    // اللمعة العريضة
    glVertex3f(-0.38f * innerR, -0.72f * innerR,  0.02f);
    glVertex3f(-0.12f * innerR, -0.72f * innerR,  0.02f);
    glVertex3f(-0.12f * innerR,  0.72f * innerR,  0.02f);
    glVertex3f(-0.38f * innerR,  0.72f * innerR,  0.02f);
    // اللمعة الرفيعة بجانبها
    glVertex3f(-0.02f * innerR, -0.78f * innerR,  0.02f);
    glVertex3f( 0.08f * innerR, -0.78f * innerR,  0.02f);
    glVertex3f( 0.08f * innerR,  0.78f * innerR,  0.02f);
    glVertex3f(-0.02f * innerR,  0.78f * innerR,  0.02f);
    glEnd();
    glPopMatrix();

    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);

    // إعادة اللمعان إلى الوضع الافتراضي حتى لا يتأثر باقي المشهد
    glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, noSpec);
    glMaterialf(GL_FRONT_AND_BACK, GL_SHININESS, 0.0f);
    glPopMatrix();

    glPopMatrix();
}

// رسم الممرات الحجرية التي تربط المنازل الثلاثة بالشارع الرئيسي
// رسم أحجار الخطوة والممرات الطبيعية أمام المنازل الثلاثة
void NeighborhoodBuilder::drawWalkways() {
    glPushMatrix();
    glDisable(GL_TEXTURE_2D);

    // 1. بلاطات حجرية مائلة للخضرة الهادئة أمام منزل الأناناس (-22, -26)
    for (int i = 0; i < 4; i++) {
        float z = -18.2f + i * 2.2f;
        float w = 2.4f - i * 0.25f;
        glColor3f(0.42f, 0.54f, 0.46f);
        drawBox(-22.0f, 0.07f, z, w, 0.14f, 1.35f);
    }

    // 2. ألواح خطوة خشبية صغيرة أمام منزل شفيق (-42, -26)
    for (int i = 0; i < 4; i++) {
        float z = -18.5f + i * 2.1f;
        glColor3f(0.50f, 0.36f, 0.22f);
        drawBox(-42.0f, 0.07f, z, 2.1f, 0.14f, 0.95f);
    }

    // 3. أحجار رملية منخفضة أمام صخرة بسيط (-62, -26)
    for (int i = 0; i < 3; i++) {
        float z = -18.2f + i * 2.5f;
        glColor3f(0.64f, 0.58f, 0.45f);
        glPushMatrix();
        glTranslatef(-62.0f, 0.08f, z);
        glScalef(1.3f, 0.18f, 0.85f);
        gluSphere(quad, 0.75f, 12, 8);
        glPopMatrix();
    }

    glPopMatrix();
}
// ---------------------------------------------------------------------------
// 1. منزل الأناناس (الخارج + الطابق الأرضي + الطابق الثاني غرفة النوم)
// ---------------------------------------------------------------------------

void NeighborhoodBuilder::drawPineappleHouse(float cx, float cz) {
    glPushMatrix();
    glTranslatef(cx, 0.0f, cz);

   int slices = 112;
    int stacks = 56;
    float topY = getPineappleY(1.0f);

    if (hasPineappleTex && texManager != NULL) {
        glEnable(GL_TEXTURE_2D);
        texManager->bind("pineapple");
        glColor3f(1.0f, 1.0f, 1.0f);
    } else {
        glDisable(GL_TEXTURE_2D);
    }

    // السطح الخارجي للأناناس مع تفريغ فتحة الباب المقوّسة + فتحتي الشباكين الدائريين
    for (int j = 0; j < stacks; j++) {
        float t0 = (float)j / stacks;
        float t1 = (float)(j + 1) / stacks;
        float y0 = getPineappleY(t0);
        float y1 = getPineappleY(t1);
        float r0 = getPineappleRadius(t0);
        float r1 = getPineappleRadius(t1);
        float ny0 = sinf(getPineappleTheta(t0));
        float ny1 = sinf(getPineappleTheta(t1));

        glBegin(GL_QUADS);
        for (int i = 0; i < slices; i++) {
            float a0 = (float)i / slices * 2.0f * PI_N;
            float a1 = (float)(i + 1) / slices * 2.0f * PI_N;
            float aMid = 0.5f * (a0 + a1);
            float yMid = 0.5f * (y0 + y1);
            float rMid = 0.5f * (r0 + r1);
            float xMid = cosf(aMid) * rMid;
            float zMid = sinf(aMid) * rMid;

            // تفريغ فتحة الباب وتفريغ فتحتي الشباكين
            if (isInsideDoorArch(xMid, yMid, zMid, 1.95f, 2.4f)) continue;
            if (isInsidePineappleWindow(xMid, yMid, zMid, 1.0f)) continue;

            if (!hasPineappleTex) {
                float shade = 0.08f * cosf(getPineappleTheta(t0));
                glColor3f(0.84f + shade, 0.55f + shade * 0.7f, 0.20f);
            }

            float c0 = cosf(a0), s0 = sinf(a0);
            float c1 = cosf(a1), s1 = sinf(a1);

            glNormal3f(c0, ny0, s0); glTexCoord2f((float)i / slices * 4.0f, t0 * 3.0f);
            glVertex3f(c0 * r0, y0, s0 * r0);

            glNormal3f(c1, ny0, s1); glTexCoord2f((float)(i + 1) / slices * 4.0f, t0 * 3.0f);
            glVertex3f(c1 * r0, y0, s1 * r0);

            glNormal3f(c1, ny1, s1); glTexCoord2f((float)(i + 1) / slices * 4.0f, t1 * 3.0f);
            glVertex3f(c1 * r1, y1, s1 * r1);

            glNormal3f(c0, ny1, s0); glTexCoord2f((float)i / slices * 4.0f, t1 * 3.0f);
            glVertex3f(c0 * r1, y1, s0 * r1);
        }
        glEnd();
    }

    glDisable(GL_TEXTURE_2D);

    // رسم شبكة المعيّنات المتناسقة (مع تخطي الباب والشباكين)
    if (!hasPineappleTex) {
        glLineWidth(2.0f);
        glColor3f(0.68f, 0.34f, 0.12f);
        int numSpirals = 12;
        int segs = 36;
        float twist = 0.55f * PI_N;

        glBegin(GL_LINES);
        for (int s = 0; s < numSpirals; s++) {
            float baseA = (float)s / numSpirals * 2.0f * PI_N;

            for (int dir = -1; dir <= 1; dir += 2) {
                for (int k = 0; k < segs; k++) {
                    float t0 = (float)k / segs;
                    float t1 = (float)(k + 1) / segs;
                    float y0 = getPineappleY(t0);
                    float y1 = getPineappleY(t1);
                    float r0 = getPineappleRadius(t0) + 0.05f;
                    float r1 = getPineappleRadius(t1) + 0.05f;

                    float a0 = baseA + dir * t0 * twist;
                    float a1 = baseA + dir * t1 * twist;

                    float x0 = cosf(a0) * r0, z0 = sinf(a0) * r0;
                    float x1 = cosf(a1) * r1, z1 = sinf(a1) * r1;
                    float xm = 0.5f * (x0 + x1), ym = 0.5f * (y0 + y1), zm = 0.5f * (z0 + z1);

                    if (isInsideDoorArch(xm, ym, zm, 2.55f, 2.4f)) continue;
                    if (isInsidePineappleWindow(xm, ym, zm, 1.18f)) continue;

                    glVertex3f(x0, y0, z0);
                    glVertex3f(x1, y1, z1);
                }
            }
        }
        glEnd();
        glLineWidth(1.0f);
    }

    // إغلاق القمة الصغيرة أسفل الأوراق
    glColor3f(0.76f, 0.48f, 0.18f);
    glPushMatrix();
    glTranslatef(0.0f, topY, 0.0f);
    glRotatef(-90.0f, 1.0f, 0.0f, 0.0f);
    gluDisk(quad, 0.0f, getPineappleRadius(1.0f), 20, 1);
    glPopMatrix();

    // تاج أوراق الأناناس الكثيف والطويل
    glColor3f(0.22f, 0.48f, 0.24f);
    for (int k = 0; k < 10; k++) {
        glPushMatrix();
        glTranslatef(0.0f, topY - 0.5f, 0.0f);
        glRotatef((float)k * 36.0f, 0.0f, 1.0f, 0.0f);
        glRotatef(-45.0f, 1.0f, 0.0f, 0.0f);
        glScalef(1.0f, 0.45f, 1.0f);
        gluCylinder(quad, 1.35f, 0.0f, 6.8f, 8, 2);
        glPopMatrix();
    }
    glColor3f(0.28f, 0.58f, 0.28f);
    for (int k = 0; k < 8; k++) {
        glPushMatrix();
        glTranslatef(0.0f, topY - 0.2f, 0.0f);
        glRotatef((float)k * 45.0f + 18.0f, 0.0f, 1.0f, 0.0f);
        glRotatef(-66.0f, 1.0f, 0.0f, 0.0f);
        glScalef(1.0f, 0.45f, 1.0f);
        gluCylinder(quad, 1.25f, 0.0f, 8.4f, 8, 2);
        glPopMatrix();
    }
    glColor3f(0.35f, 0.65f, 0.32f);
    for (int k = 0; k < 5; k++) {
        glPushMatrix();
        glTranslatef(0.0f, topY, 0.0f);
        glRotatef((float)k * 72.0f, 0.0f, 1.0f, 0.0f);
        glRotatef(-80.0f, 1.0f, 0.0f, 0.0f);
        glScalef(1.0f, 0.5f, 1.0f);
        gluCylinder(quad, 1.10f, 0.0f, 9.4f, 8, 2);
        glPopMatrix();
    }
    glPushMatrix();
    glTranslatef(0.0f, topY, 0.0f);
    glRotatef(-90.0f, 1.0f, 0.0f, 0.0f);
    gluCylinder(quad, 1.05f, 0.0f, 10.2f, 8, 2);
    glPopMatrix();

    // إطار الباب المقوّس المحكم وباب الأناناس المتحرك بزر O
    glPushMatrix();
    glTranslatef(0.0f, 0.0f, 6.10f);
    glColor3f(0.56f, 0.66f, 0.74f);
    drawArchedFrame(3.2f, 2.4f, 0.85f, 2.4f);

    glPushMatrix();
    glTranslatef(-1.60f, 0.0f, 0.95f);
    glRotatef(-doorAngle, 0.0f, 1.0f, 0.0f);
    glTranslatef(1.60f, 0.0f, 0.0f);

    glColor3f(0.46f, 0.58f, 0.68f);
    drawArchedSolid(3.22f, 2.42f, 0.28f);

    // دفة السفينة الدائرية بمنتصف الباب
    glPushMatrix();
    glTranslatef(0.0f, 2.0f, 0.22f);
    glColor3f(0.74f, 0.82f, 0.88f);
    gluDisk(quad, 0.58f, 0.78f, 20, 1);
    gluDisk(quad, 0.0f, 0.26f, 16, 1);
    for (int sp = 0; sp < 6; sp++) {
        glPushMatrix();
        glRotatef((float)sp * 60.0f, 0.0f, 0.0f, 1.0f);
        drawBox(0.0f, 0.0f, 0.02f, 0.14f, 1.95f, 0.12f);
        glPopMatrix();
    }
    glPopMatrix();
    glPopMatrix();
    glPopMatrix();

   // المدخنة الجانبية المثنية على اليمين (مثبّتة على السطح الخارجي بدون اختراق غرفة النوم)
    glColor3f(0.58f, 0.68f, 0.76f);
    glPushMatrix();
    float chT = 0.48f;
    float chY = getPineappleY(chT);
    float chR = getPineappleRadius(chT) - 0.08f;
    glTranslatef(chR, chY, 0.0f);
    glRotatef(90.0f, 0.0f, 1.0f, 0.0f);
    gluCylinder(quad, 0.42f, 0.42f, 2.2f, 14, 2);
    glTranslatef(0.0f, 0.0f, 2.2f);
    gluSphere(quad, 0.45f, 12, 12);
    glRotatef(-90.0f, 1.0f, 0.0f, 0.0f);
  gluCylinder(quad, 0.42f, 0.58f, 2.6f, 14, 2);
    glPopMatrix(); // إغلاق المدخنة

    glPopMatrix(); // إغلاق بيت الأناناس (لو هاد ناقص بيطلع الجدار الداخلي لبرا!)
}

// رسم الطابق الأول (غرفة المعيشة) مع فاصل دائري 100% داخل الجدران وشباك مفرّغ
void NeighborhoodBuilder::drawPineappleInterior(float cx, float cz) {
    glPushMatrix();
    glTranslatef(cx, 0.0f, cz);

   int slices = 112;
    int stacks = 56;
    int ceilStack = 23;
    float ceilY = getPineappleY((float)ceilStack / stacks);

    // 1. بطانة جدران الطابق الأول (ألواح خيزران زرقاء هادئة) مع تفريغ الباب والشباك
    glDisable(GL_TEXTURE_2D);
    for (int j = 0; j < ceilStack; j++) {
        float t0 = (float)j / stacks;
        float t1 = (float)(j + 1) / stacks;
        float y0 = getPineappleY(t0);
        float y1 = getPineappleY(t1);
        float r0 = getPineappleRadius(t0) - 0.22f;
        float r1 = getPineappleRadius(t1) - 0.22f;

        glBegin(GL_QUADS);
        for (int i = 0; i < slices; i++) {
            float a0 = (float)i / slices * 2.0f * PI_N;
            float a1 = (float)(i + 1) / slices * 2.0f * PI_N;
            float aMid = 0.5f * (a0 + a1);
            float yMid = 0.5f * (y0 + y1);
            float rMid = 0.5f * (r0 + r1);
            float xMid = cosf(aMid) * rMid;
            float zMid = sinf(aMid) * rMid;

            if (isInsideDoorArch(xMid, yMid, zMid, 1.95f, 2.4f)) continue;
            if (isInsidePineappleWindow(xMid, yMid, zMid, 1.0f)) continue;

            if (i % 2 == 0) glColor3f(0.36f, 0.60f, 0.68f);
            else            glColor3f(0.30f, 0.54f, 0.62f);

            float c0 = cosf(a0), s0 = sinf(a0);
            float c1 = cosf(a1), s1 = sinf(a1);

            glNormal3f(-c0, 0.0f, -s0); glVertex3f(c0 * r0, y0, s0 * r0);
            glNormal3f(-c0, 0.0f, -s0); glVertex3f(c0 * r1, y1, s0 * r1);
            glNormal3f(-c1, 0.0f, -s1); glVertex3f(c1 * r1, y1, s1 * r1);
            glNormal3f(-c1, 0.0f, -s1); glVertex3f(c1 * r0, y0, s1 * r0);
        }
        glEnd();
    }

    // 2. فاصل الطابقين الدائري (بالحلقات القطبية ليبقى 100% داخل البيت بدون أي زوايا بارزة)
    float ceilR = getPineappleRadius((float)ceilStack / stacks) - 0.30f;
    int rings = 12;
    for (int r = 0; r < rings; r++) {
        float rad0 = (float)r / rings * ceilR;
        float ring1 = (float)(r + 1) / rings * ceilR;

        for (int i = 0; i < slices; i++) {
            float a0 = (float)i / slices * 2.0f * PI_N;
            float a1 = (float)(i + 1) / slices * 2.0f * PI_N;
            float aMid = 0.5f * (a0 + a1);
            float rMid = 0.5f * (rad0 + ring1);
            float mx = cosf(aMid) * rMid;
            float mz = sinf(aMid) * rMid;

            // ترك فتحة صعود فوق السلم الخشبي
            if (rMid > 3.2f && rMid < 5.3f && aMid > 0.06f && aMid < 0.48f) continue;

            float x00 = cosf(a0) * rad0, z00 = sinf(a0) * rad0;
            float x10 = cosf(a0) * ring1, z10 = sinf(a0) * ring1;
            float x11 = cosf(a1) * ring1, z11 = sinf(a1) * ring1;
            float x01 = cosf(a1) * rad0, z01 = sinf(a1) * rad0;

            // الوجه السفلي (سقف غرفة المعيشة البني الهادئ)
            glColor3f(0.42f, 0.30f, 0.20f);
            glBegin(GL_QUADS);
            glNormal3f(0.0f, -1.0f, 0.0f);
            glVertex3f(x00, ceilY, z00);
            glVertex3f(x10, ceilY, z10);
            glVertex3f(x11, ceilY, z11);
            glVertex3f(x01, ceilY, z01);
            glEnd();

            // الوجه العلوي (أرضية غرفة النوم الرملية الفاتحة)
            glColor3f(0.80f, 0.77f, 0.64f);
            glBegin(GL_QUADS);
            glNormal3f(0.0f, 1.0f, 0.0f);
            glVertex3f(x00, ceilY + 0.12f, z00);
            glVertex3f(x01, ceilY + 0.12f, z01);
            glVertex3f(x11, ceilY + 0.12f, z11);
            glVertex3f(x10, ceilY + 0.12f, z10);
            glEnd();
        }
    }

    // 3. الأرضية الرملية الفاتحة داخل غرفة المعيشة
    if (hasWoodTex && texManager != NULL) {
        glEnable(GL_TEXTURE_2D);
        texManager->bind("wood_floor");
        glColor3f(0.92f, 0.90f, 0.84f);
    } else {
        glDisable(GL_TEXTURE_2D);
        glColor3f(0.83f, 0.80f, 0.66f);
    }
    glPushMatrix();
    glTranslatef(0.0f, 0.08f, 0.0f);
    glRotatef(-90.0f, 1.0f, 0.0f, 0.0f);
    gluDisk(quad, 0.0f, 5.5f, 28, 1);
    glPopMatrix();
    glDisable(GL_TEXTURE_2D);

    // 4. البابان الخشبيان المقوّسان في الجدار الخلفي
    float backDoors[2][3] = { {-2.6f, -4.6f, 24.0f}, {-0.5f, -5.2f, 6.0f} };
    for (int d = 0; d < 2; d++) {
        glPushMatrix();
        glTranslatef(backDoors[d][0], 0.08f, backDoors[d][1]);
        glRotatef(backDoors[d][2], 0.0f, 1.0f, 0.0f);
        glColor3f(0.54f, 0.36f, 0.20f);
        drawArchedSolid(1.45f, 2.3f, 0.20f);
        glColor3f(0.36f, 0.23f, 0.12f);
        drawBox(-0.35f, 1.4f, 0.12f, 0.05f, 2.7f, 0.03f);
        drawBox( 0.35f, 1.4f, 0.12f, 0.05f, 2.7f, 0.03f);
        glPushMatrix();
        glTranslatef(0.0f, 2.25f, 0.11f);
        drawPorthole(0.38f, 0.12f);
        glPopMatrix();
        glPopMatrix();
    }

    // 5. الكرسي البرتقالي الهادئ + عوامة النجاة أمامه
    glPushMatrix();
    glTranslatef(1.1f, 0.08f, -3.5f);
    glRotatef(-15.0f, 0.0f, 1.0f, 0.0f);
    glColor3f(0.78f, 0.38f, 0.18f);
    drawBox(0.0f, 0.55f, 0.0f,  1.8f, 0.85f, 1.5f);
    drawBox(0.0f, 1.65f, -0.55f, 1.85f, 1.75f, 0.45f);
    glColor3f(0.70f, 0.32f, 0.14f);
    drawBox(-0.85f, 0.95f, 0.05f, 0.38f, 0.95f, 1.45f);
    drawBox( 0.85f, 0.95f, 0.05f, 0.38f, 0.95f, 1.45f);

    glPushMatrix();
    glTranslatef(0.0f, 0.32f, 1.25f);
    for (int s = 0; s < 12; s++) {
        float a = (float)s * 30.0f;
        if (s % 3 == 0) glColor3f(0.72f, 0.26f, 0.24f);
        else            glColor3f(0.86f, 0.84f, 0.78f);
        glPushMatrix();
        glRotatef(a, 0.0f, 1.0f, 0.0f);
        glTranslatef(0.58f, 0.0f, 0.0f);
        gluSphere(quad, 0.26f, 10, 10);
        glPopMatrix();
    }
    glPopMatrix();
    glPopMatrix();

    // 6. كنبة الخيزران الخضراء + الوسادة الزرقاء الهادئة
    glPushMatrix();
    glTranslatef(3.7f, 0.08f, -0.8f);
    glRotatef(-75.0f, 0.0f, 1.0f, 0.0f);
    glColor3f(0.26f, 0.48f, 0.68f);
    drawBox(0.0f, 0.35f, 0.55f, 3.1f, 0.55f, 1.45f);
    for (int b = 0; b < 3; b++) {
        glColor3f(0.42f + b * 0.03f, 0.60f + b * 0.03f, 0.28f);
        glPushMatrix();
        glTranslatef(-1.55f, 0.55f + b * 0.58f, -0.25f);
        glRotatef(90.0f, 0.0f, 1.0f, 0.0f);
        gluCylinder(quad, 0.30f, 0.30f, 3.1f, 14, 2);
        gluDisk(quad, 0.0f, 0.30f, 14, 1);
        glTranslatef(0.0f, 0.0f, 3.1f);
        gluDisk(quad, 0.0f, 0.30f, 14, 1);
        glPopMatrix();
    }
    glPopMatrix();

    // 7. طاولة جانبية عليها الصدفة البنفسجية
    glPushMatrix();
    glTranslatef(2.7f, 0.08f, -2.8f);
    glColor3f(0.52f, 0.42f, 0.30f);
    glPushMatrix();
    glRotatef(-90.0f, 1.0f, 0.0f, 0.0f);
    gluCylinder(quad, 0.14f, 0.14f, 1.0f, 10, 1);
    glTranslatef(0.0f, 0.0f, 1.0f);
    gluDisk(quad, 0.0f, 0.65f, 16, 1);
    glPopMatrix();
    glColor3f(0.56f, 0.40f, 0.62f);
    glTranslatef(0.0f, 1.18f, 0.0f);
    glScalef(1.3f, 0.75f, 0.9f);
    gluSphere(quad, 0.28f, 12, 10);
    glPopMatrix();

    // 8. مجسم السمكة المعلقة + طاولة النبتة تحتها
    glPushMatrix();
    glTranslatef(-4.7f, 2.7f, -1.5f);
    glRotatef(75.0f, 0.0f, 1.0f, 0.0f);
    glColor3f(0.46f, 0.56f, 0.30f);
    glPushMatrix();
    glScalef(2.2f, 0.75f, 0.45f);
    gluSphere(quad, 0.70f, 16, 12);
    glPopMatrix();
    glColor3f(0.44f, 0.50f, 0.64f);
    glPushMatrix();
    glTranslatef(0.0f, -0.22f, 0.08f);
    glScalef(1.8f, 0.40f, 0.40f);
    gluSphere(quad, 0.65f, 14, 10);
    glPopMatrix();
    glColor3f(0.90f, 0.90f, 0.86f);
    glPushMatrix();
    glTranslatef(-0.85f, 0.15f, 0.28f);
    gluSphere(quad, 0.18f, 10, 10);
    glColor3f(0.15f, 0.15f, 0.18f);
    glTranslatef(0.0f, 0.0f, 0.13f);
    gluSphere(quad, 0.08f, 8, 8);
    glPopMatrix();
    glPopMatrix();

    glPushMatrix();
    glTranslatef(-4.3f, 0.08f, -1.4f);
    glColor3f(0.50f, 0.40f, 0.28f);
    glPushMatrix();
    glRotatef(-90.0f, 1.0f, 0.0f, 0.0f);
    gluCylinder(quad, 0.12f, 0.12f, 0.95f, 10, 1);
    glTranslatef(0.0f, 0.0f, 0.95f);
    gluDisk(quad, 0.0f, 0.58f, 16, 1);
    glPopMatrix();
    glColor3f(0.58f, 0.34f, 0.22f);
    glPushMatrix();
    glTranslatef(0.0f, 0.95f, 0.0f);
    glRotatef(-90.0f, 1.0f, 0.0f, 0.0f);
    gluCylinder(quad, 0.20f, 0.26f, 0.36f, 10, 1);
    glPopMatrix();
    glColor3f(0.84f, 0.72f, 0.78f);
    glTranslatef(0.0f, 1.48f, 0.0f);
    gluSphere(quad, 0.20f, 10, 10);
    glPopMatrix();

    // 9. تلفاز خوذة الغوص + السلم الخشبي الواصل للطابق الثاني
    glPushMatrix();
    glTranslatef(2.6f, 0.08f, 3.0f);
    glRotatef(-145.0f, 0.0f, 1.0f, 0.0f);
    glColor3f(0.42f, 0.45f, 0.48f);
    drawBox(0.0f, 0.85f, 0.0f, 1.7f, 1.35f, 1.0f);
    glColor3f(0.48f, 0.78f, 0.84f);
    drawBox(0.0f, 0.90f, 0.52f, 1.3f, 0.90f, 0.06f);
    glPopMatrix();

    glPushMatrix();
    glTranslatef(4.4f, 0.08f, 1.2f);
    glRotatef(-90.0f, 0.0f, 1.0f, 0.0f);
    glColor3f(0.58f, 0.44f, 0.26f);
    float ladderH = ceilY + 0.6f;
    drawBox(-0.55f, ladderH * 0.5f, 0.0f, 0.14f, ladderH, 0.14f);
    drawBox( 0.55f, ladderH * 0.5f, 0.0f, 0.14f, ladderH, 0.14f);
    for (float ry = 0.6f; ry < ladderH - 0.3f; ry += 0.72f) {
        drawBox(0.0f, ry, 0.0f, 1.1f, 0.12f, 0.12f);
    }
    glPopMatrix();

    // 10. المرآة العاكسة بإطار خيزران
    glPushMatrix();
    glTranslatef(-4.5f, 2.6f, 2.2f);
    glRotatef(118.0f, 0.0f, 1.0f, 0.0f);
    glColor3f(0.72f, 0.62f, 0.36f);
    drawBox(0.0f, 0.0f, -0.05f, 2.3f, 2.8f, 0.12f);

    GLfloat mirrorSpec[] = { 1.0f, 1.0f, 1.0f, 1.0f };
    glMaterialfv(GL_FRONT, GL_SPECULAR, mirrorSpec);
    glMaterialf(GL_FRONT, GL_SHININESS, 100.0f);

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glBegin(GL_QUADS);
    glNormal3f(0.0f, 0.0f, 1.0f);
    glColor4f(0.70f, 0.86f, 0.92f, 0.85f); glVertex3f(-0.95f, -1.2f, 0.05f);
    glColor4f(0.80f, 0.92f, 0.96f, 0.85f); glVertex3f( 0.95f, -1.2f, 0.05f);
    glColor4f(0.88f, 0.95f, 0.98f, 0.90f); glVertex3f( 0.95f,  1.2f, 0.05f);
    glColor4f(0.66f, 0.84f, 0.90f, 0.85f); glVertex3f(-0.95f,  1.2f, 0.05f);
    glEnd();
    glDisable(GL_BLEND);
    glPopMatrix();

    glPopMatrix();

    // رسم الطابق الثاني (غرفة نوم سبونج بوب)
    drawPineappleBedroom(cx, cz, ceilY + 0.12f);

  // رسم الشباكين الدائريين المفرّغين أخيراً (متمركزين تماماً على منتصف سماكة الجدار)
    glPushMatrix();
    glTranslatef(cx, 0.0f, cz);
    // الشباك العلوي الأيسر (غرفة النوم)
    {
        float wt = 0.52f;
        float wy = getPineappleY(wt);
        float wr = getPineappleRadius(wt) - 0.11f;
        float wang = 118.0f * PI_N / 180.0f;
        glPushMatrix();
        glTranslatef(cosf(wang) * wr, wy, sinf(wang) * wr);
        glRotatef(-28.0f, 0.0f, 1.0f, 0.0f);
        glRotatef(-20.0f, 1.0f, 0.0f, 0.0f);
        drawPorthole(1.65f, 1.40f);
        glPopMatrix();
    }
    // الشباك السفلي الأيمن (غرفة المعيشة)
    {
        float wt = 0.18f;
        float wy = getPineappleY(wt);
        float wr = getPineappleRadius(wt) - 0.11f;
        float wang = 52.0f * PI_N / 180.0f;
        glPushMatrix();
        glTranslatef(cosf(wang) * wr, wy, sinf(wang) * wr);
        glRotatef(38.0f, 0.0f, 1.0f, 0.0f);
        glRotatef(8.0f, 1.0f, 0.0f, 0.0f);
        drawPorthole(1.55f, 1.40f);
        glPopMatrix();
    }
    glPopMatrix();
}

// رسم الطابق الثاني لبيت الأناناس (غرفة نوم سبونج بوب مع شباك مفرّغ)
void NeighborhoodBuilder::drawPineappleBedroom(float cx, float cz, float floorY) {
    glPushMatrix();
    glTranslatef(cx, 0.0f, cz);

    int slices = 112;
    int stacks = 56;
    int ceilStack = 23;
    // 1. بطانة جدران الطابق الثاني مع تفريغ الشباك العلوي
    glDisable(GL_TEXTURE_2D);
    for (int j = ceilStack; j < stacks; j++) {
        float t0 = (float)j / stacks;
        float t1 = (float)(j + 1) / stacks;
        float y0 = getPineappleY(t0);
        float y1 = getPineappleY(t1);
        float r0 = getPineappleRadius(t0) - 0.22f;
        float r1 = getPineappleRadius(t1) - 0.22f;

        glBegin(GL_QUADS);
        for (int i = 0; i < slices; i++) {
            float a0 = (float)i / slices * 2.0f * PI_N;
            float a1 = (float)(i + 1) / slices * 2.0f * PI_N;
            float aMid = 0.5f * (a0 + a1);
            float yMid = 0.5f * (y0 + y1);
            float rMid = 0.5f * (r0 + r1);

            if (isInsidePineappleWindow(cosf(aMid) * rMid, yMid, sinf(aMid) * rMid, 1.0f)) continue;

            if ((i + j) % 2 == 0) glColor3f(0.68f, 0.42f, 0.24f);
            else                  glColor3f(0.62f, 0.37f, 0.20f);

            float c0 = cosf(a0), s0 = sinf(a0);
            float c1 = cosf(a1), s1 = sinf(a1);

            glNormal3f(-c0, -0.2f, -s0); glVertex3f(c0 * r0, y0, s0 * r0);
            glNormal3f(-c0, -0.2f, -s0); glVertex3f(c0 * r1, y1, s0 * r1);
            glNormal3f(-c1, -0.2f, -s1); glVertex3f(c1 * r1, y1, s1 * r1);
            glNormal3f(-c1, -0.2f, -s1); glVertex3f(c1 * r0, y0, s1 * r0);
        }
        glEnd();
    }

    // 2. سرير سبونج بوب
    glPushMatrix();
    glTranslatef(-1.0f, floorY, -1.6f);

    glColor3f(0.58f, 0.74f, 0.86f);
    drawBox(0.0f, 0.55f, 0.0f, 2.3f, 0.85f, 3.2f);
    glColor3f(0.50f, 0.26f, 0.48f);
    drawBox(0.0f, 0.98f, 0.35f, 2.34f, 0.14f, 2.1f);
    glColor3f(0.90f, 0.90f, 0.86f);
    glPushMatrix();
    glTranslatef(0.0f, 1.12f, -1.0f);
    glScalef(1.4f, 0.45f, 0.75f);
    gluSphere(quad, 0.55f, 12, 10);
    glPopMatrix();

    glColor3f(0.76f, 0.66f, 0.28f);
    float posts[4][2] = { {-1.15f, -1.6f}, {1.15f, -1.6f}, {-1.15f, 1.6f}, {1.15f, 1.6f} };
    for (int p = 0; p < 4; p++) {
        float ph = (p < 2) ? 2.8f : 1.5f;
        glPushMatrix();
        glTranslatef(posts[p][0], 0.0f, posts[p][1]);
        glRotatef(-90.0f, 1.0f, 0.0f, 0.0f);
        gluCylinder(quad, 0.12f, 0.10f, ph, 10, 1);
        glPopMatrix();
    }
    glPushMatrix();
    glTranslatef(0.0f, 1.9f, -1.55f);
    for (int s = 0; s < 10; s++) {
        float a = (float)s * 36.0f;
        if (s % 2 == 0) glColor3f(0.32f, 0.56f, 0.28f);
        else            glColor3f(0.84f, 0.82f, 0.76f);
        glPushMatrix();
        glRotatef(a, 0.0f, 0.0f, 1.0f);
        glTranslatef(0.55f, 0.0f, 0.0f);
        gluSphere(quad, 0.22f, 8, 8);
        glPopMatrix();
    }
    glPopMatrix();
    glPopMatrix();

    // 3. برميل خشبي وعليه منبه البوق الشهير
    glPushMatrix();
    glTranslatef(-3.2f, floorY, -1.8f);
    glColor3f(0.50f, 0.34f, 0.18f);
    glPushMatrix();
    glRotatef(-90.0f, 1.0f, 0.0f, 0.0f);
    gluCylinder(quad, 0.55f, 0.55f, 1.25f, 14, 2);
    glTranslatef(0.0f, 0.0f, 1.25f);
    gluDisk(quad, 0.0f, 0.55f, 14, 1);
    glPopMatrix();
    glColor3f(0.68f, 0.72f, 0.76f);
    glPushMatrix();
    glTranslatef(0.0f, 1.25f, 0.0f);
    glRotatef(-90.0f, 1.0f, 0.0f, 0.0f);
    gluCylinder(quad, 0.18f, 0.15f, 0.9f, 10, 1);
    glTranslatef(0.0f, 0.0f, 0.9f);
    glRotatef(90.0f, 1.0f, 0.0f, 0.0f);
    gluCylinder(quad, 0.15f, 0.48f, 0.75f, 12, 1);
    glPopMatrix();
    glPopMatrix();

    // 4. صحن غاري + صندوق الكنز الخشبي
    glPushMatrix();
    glTranslatef(-0.8f, floorY, 1.2f);
    glColor3f(0.38f, 0.56f, 0.32f);
    glRotatef(-90.0f, 1.0f, 0.0f, 0.0f);
    gluCylinder(quad, 0.42f, 0.35f, 0.22f, 12, 1);
    glTranslatef(0.0f, 0.0f, 0.22f);
    glColor3f(0.54f, 0.38f, 0.22f);
    gluDisk(quad, 0.0f, 0.34f, 12, 1);
    glPopMatrix();

    glPushMatrix();
    glTranslatef(1.8f, floorY + 0.45f, -2.5f);
    glRotatef(-25.0f, 0.0f, 1.0f, 0.0f);
    glColor3f(0.48f, 0.32f, 0.18f);
    drawBox(0.0f, 0.0f, 0.0f, 1.4f, 0.9f, 0.95f);
    glColor3f(0.76f, 0.64f, 0.28f);
    drawBox(0.0f, 0.1f, 0.49f, 0.24f, 0.28f, 0.08f);
    glPopMatrix();

    glPopMatrix();
}

// ---------------------------------------------------------------------------
// 2. منزل شفيق (تمثال حجري مفرّغ + باب متحرك بزر I + أثاث داخلي بسيط)
// ---------------------------------------------------------------------------

void NeighborhoodBuilder::drawSquidwardHouse(float cx, float cz) {
    glPushMatrix();
    glTranslatef(cx, 0.0f, cz);

    float h = 19.5f;
    float rBot = 5.2f;
    float rTop = 3.6f;
    int slices = 36;
    int stacks = 18;

    glDisable(GL_TEXTURE_2D);
    for (int j = 0; j < stacks; j++) {
        float t0 = (float)j / stacks;
        float t1 = (float)(j + 1) / stacks;
        float y0 = t0 * h;
        float y1 = t1 * h;
        float r0 = rBot + (rTop - rBot) * t0;
        float r1 = rBot + (rTop - rBot) * t1;

        glBegin(GL_QUADS);
        for (int i = 0; i < slices; i++) {
            float a0 = (float)i / slices * 2.0f * PI_N;
            float a1 = (float)(i + 1) / slices * 2.0f * PI_N;
            float aMid = 0.5f * (a0 + a1);
            float yMid = 0.5f * (y0 + y1);
            float rMid = 0.5f * (r0 + r1);

            if (isInsideDoorArch(cosf(aMid) * rMid, yMid, sinf(aMid) * rMid, 1.75f, 3.0f)) {
                continue;
            }

            glColor3f(0.24f, 0.36f, 0.48f);
            float c0 = cosf(a0), s0 = sinf(a0);
            float c1 = cosf(a1), s1 = sinf(a1);

            glNormal3f(c0, 0.08f, s0); glVertex3f(c0 * r0, y0, s0 * r0);
            glNormal3f(c1, 0.08f, s1); glVertex3f(c1 * r0, y0, s1 * r0);
            glNormal3f(c1, 0.08f, s1); glVertex3f(c1 * r1, y1, s1 * r1);
            glNormal3f(c0, 0.08f, s0); glVertex3f(c0 * r1, y1, s0 * r1);
        }
        glEnd();
    }

    glColor3f(0.22f, 0.34f, 0.46f);
    glPushMatrix();
    glTranslatef(0.0f, h, 0.0f);
    glRotatef(-90.0f, 1.0f, 0.0f, 0.0f);
    gluDisk(quad, 0.0f, rTop, 24, 1);
    glPopMatrix();

    glColor3f(0.20f, 0.32f, 0.44f);
    drawBox(-4.8f, 9.6f, 0.0f, 1.8f, 5.4f, 2.2f);
    drawBox( 4.8f, 9.6f, 0.0f, 1.8f, 5.4f, 2.2f);

    glColor3f(0.26f, 0.40f, 0.52f);
    drawBox(0.0f, 13.8f, 3.9f, 6.8f, 1.6f, 2.2f);

    glColor3f(0.28f, 0.42f, 0.54f);
    float topW = 0.85f, botW = 1.65f;
    float yTop = 13.1f, yBot = 6.8f;
    float zBack = 3.8f, zFrontTop = 5.1f, zFrontBot = 5.9f;

    glBegin(GL_QUADS);
    glNormal3f(0.0f, 0.1f, 1.0f);
    glVertex3f(-botW, yBot, zFrontBot); glVertex3f( botW, yBot, zFrontBot);
    glVertex3f( topW, yTop, zFrontTop); glVertex3f(-topW, yTop, zFrontTop);
    glNormal3f(-1.0f, 0.0f, 0.2f);
    glVertex3f(-botW, yBot, zBack);     glVertex3f(-botW, yBot, zFrontBot);
    glVertex3f(-topW, yTop, zFrontTop); glVertex3f(-topW, yTop, zBack);
    glNormal3f(1.0f, 0.0f, 0.2f);
    glVertex3f( botW, yBot, zFrontBot); glVertex3f( botW, yBot, zBack);
    glVertex3f( topW, yTop, zBack);     glVertex3f( topW, yTop, zFrontTop);
    glNormal3f(0.0f, -1.0f, 0.0f);
    glVertex3f(-botW, yBot, zBack);     glVertex3f( botW, yBot, zBack);
    glVertex3f( botW, yBot, zFrontBot); glVertex3f(-botW, yBot, zFrontBot);
    glEnd();

    for (int side = -1; side <= 1; side += 2) {
        glPushMatrix();
        glTranslatef(side * 2.15f, 11.7f, 3.85f);
        glRotatef(side * 16.0f, 0.0f, 1.0f, 0.0f);
        drawPorthole(1.15f, 0.95f);
        glPopMatrix();
    }

    glPushMatrix();
    glTranslatef(0.0f, 0.0f, 4.75f);
    glColor3f(0.18f, 0.28f, 0.38f);
    drawArchedFrame(3.1f, 3.0f, 0.65f, 1.8f);

    glPushMatrix();
    glTranslatef(-1.55f, 0.0f, 0.65f);
    glRotatef(-squidDoorAngle, 0.0f, 1.0f, 0.0f);
    glTranslatef(1.55f, 0.0f, 0.0f);

    glColor3f(0.58f, 0.42f, 0.22f);
    drawArchedSolid(3.08f, 2.98f, 0.28f);
    glColor3f(0.38f, 0.26f, 0.14f);
    drawBox(-0.75f, 2.1f, 0.16f, 0.08f, 4.0f, 0.04f);
    drawBox( 0.00f, 2.2f, 0.16f, 0.08f, 4.3f, 0.04f);
    drawBox( 0.75f, 2.1f, 0.16f, 0.08f, 4.0f, 0.04f);
    glColor3f(0.84f, 0.72f, 0.30f);
    glTranslatef(0.95f, 2.1f, 0.24f);
    gluSphere(quad, 0.22f, 12, 12);
    glPopMatrix();
    glPopMatrix();

    glPopMatrix();
}

void NeighborhoodBuilder::drawSquidwardInterior(float cx, float cz) {
    glPushMatrix();
    glTranslatef(cx, 0.0f, cz);
    glDisable(GL_TEXTURE_2D);

    glColor3f(0.58f, 0.56f, 0.64f);
    glPushMatrix();
    glTranslatef(0.0f, 0.08f, 0.0f);
    glRotatef(-90.0f, 1.0f, 0.0f, 0.0f);
    gluDisk(quad, 0.0f, 4.9f, 24, 1);
    glPopMatrix();

    int slices = 36;
    glBegin(GL_QUADS);
    for (int i = 0; i < slices; i++) {
        float a0 = (float)i / slices * 2.0f * PI_N;
        float a1 = (float)(i + 1) / slices * 2.0f * PI_N;
        float aMid = 0.5f * (a0 + a1);
        if (isInsideDoorArch(cosf(aMid) * 4.8f, 2.0f, sinf(aMid) * 4.8f, 1.75f, 3.0f)) continue;

        glColor3f(0.50f, 0.46f, 0.58f);
        float r0 = 4.95f, r1 = 4.45f;
        glNormal3f(-cosf(a0), 0.0f, -sinf(a0)); glVertex3f(cosf(a0) * r0, 0.0f, sinf(a0) * r0);
        glNormal3f(-cosf(a0), 0.0f, -sinf(a0)); glVertex3f(cosf(a0) * r1, 7.0f, sinf(a0) * r1);
        glNormal3f(-cosf(a1), 0.0f, -sinf(a1)); glVertex3f(cosf(a1) * r1, 7.0f, sinf(a1) * r1);
        glNormal3f(-cosf(a1), 0.0f, -sinf(a1)); glVertex3f(cosf(a1) * r0, 0.0f, sinf(a1) * r0);
    }
    glEnd();

    glColor3f(0.46f, 0.30f, 0.20f);
    drawBox(0.0f, 1.15f, -0.5f, 2.2f, 0.16f, 1.4f);
    drawBox(-0.9f, 0.58f, -1.0f, 0.16f, 1.15f, 0.16f);
    drawBox( 0.9f, 0.58f, -1.0f, 0.16f, 1.15f, 0.16f);
    drawBox(-0.9f, 0.58f,  0.0f, 0.16f, 1.15f, 0.16f);
    drawBox( 0.9f, 0.58f,  0.0f, 0.16f, 1.15f, 0.16f);

    glColor3f(0.40f, 0.64f, 0.68f);
    glPushMatrix();
    glTranslatef(0.0f, 1.23f, -0.5f);
    glRotatef(-90.0f, 1.0f, 0.0f, 0.0f);
    gluCylinder(quad, 0.22f, 0.12f, 0.55f, 12, 1);
    glPopMatrix();

    glPushMatrix();
    glTranslatef(0.0f, 0.08f, -2.3f);
    glColor3f(0.56f, 0.34f, 0.38f);
    drawBox(0.0f, 0.72f, 0.0f,  1.4f, 0.24f, 1.2f);
    drawBox(0.0f, 1.55f, -0.5f, 1.4f, 1.55f, 0.22f);
    glColor3f(0.40f, 0.26f, 0.18f);
    drawBox(-0.55f, 0.36f, -0.45f, 0.14f, 0.72f, 0.14f);
    drawBox( 0.55f, 0.36f, -0.45f, 0.14f, 0.72f, 0.14f);
    drawBox(-0.55f, 0.36f,  0.45f, 0.14f, 0.72f, 0.14f);
    drawBox( 0.55f, 0.36f,  0.45f, 0.14f, 0.72f, 0.14f);
    glPopMatrix();

    glPushMatrix();
    glTranslatef(2.6f, 0.08f, -1.6f);
    glRotatef(-35.0f, 0.0f, 1.0f, 0.0f);
    glColor3f(0.50f, 0.34f, 0.20f);
    drawBox(-0.4f, 1.4f, 0.0f, 0.12f, 2.8f, 0.12f);
    drawBox( 0.4f, 1.4f, 0.0f, 0.12f, 2.8f, 0.12f);
    drawBox( 0.0f, 1.3f, 0.15f, 1.3f, 0.12f, 0.20f);
    glColor3f(0.88f, 0.86f, 0.80f);
    drawBox(0.0f, 2.0f, 0.12f, 1.25f, 1.4f, 0.08f);
    glColor3f(0.32f, 0.58f, 0.58f);
    drawBox(0.0f, 2.0f, 0.17f, 0.55f, 0.75f, 0.03f);
    glPopMatrix();

    glPopMatrix();
}

// ---------------------------------------------------------------------------
// 3. منزل الصخرة - بسيط (ترتفع الصخرة للأعلى بزر U لتكشف أثاثه الرملي)
// ---------------------------------------------------------------------------

void NeighborhoodBuilder::drawPatrickHouse(float cx, float cz) {
    glPushMatrix();
    glTranslatef(cx, 0.0f, cz);

    glTranslatef(0.0f, 0.0f, -6.2f);
    glRotatef(-patrickRockAngle, 1.0f, 0.0f, 0.0f);
    glTranslatef(0.0f, 0.0f,  6.2f);

    glColor3f(0.36f, 0.20f, 0.20f);
    int slices = 28;
    int stacks = 12;
    float R = 6.5f;
    float H = 5.5f;

    for (int j = 0; j < stacks; j++) {
        float phi0 = (float)j / stacks * (PI_N * 0.5f);
        float phi1 = (float)(j + 1) / stacks * (PI_N * 0.5f);
        float r0 = R * cosf(phi0), y0 = H * sinf(phi0);
        float r1 = R * cosf(phi1), y1 = H * sinf(phi1);

        glBegin(GL_QUADS);
        for (int i = 0; i < slices; i++) {
            float a0 = (float)i / slices * 2.0f * PI_N;
            float a1 = (float)(i + 1) / slices * 2.0f * PI_N;
            float c0 = cosf(a0), s0 = sinf(a0);
            float c1 = cosf(a1), s1 = sinf(a1);

            glNormal3f(c0 * cosf(phi0), sinf(phi0), s0 * cosf(phi0)); glVertex3f(c0 * r0, y0, s0 * r0);
            glNormal3f(c1 * cosf(phi0), sinf(phi0), s1 * cosf(phi0)); glVertex3f(c1 * r0, y0, s1 * r0);
            glNormal3f(c1 * cosf(phi1), sinf(phi1), s1 * cosf(phi1)); glVertex3f(c1 * r1, y1, s1 * r1);
            glNormal3f(c0 * cosf(phi1), sinf(phi1), s0 * cosf(phi1)); glVertex3f(c0 * r1, y1, s0 * r1);
        }
        glEnd();
    }

    glPushMatrix();
    glTranslatef(0.0f, H - 0.15f, 0.0f);
    glRotatef(-20.0f, 0.0f, 1.0f, 0.0f);
    glColor3f(0.74f, 0.68f, 0.36f);

    glPushMatrix();
    glRotatef(-90.0f, 1.0f, 0.0f, 0.0f);
    gluCylinder(quad, 0.20f, 0.18f, 3.1f, 10, 1);
    glPopMatrix();

    glPushMatrix();
    glTranslatef(0.0f, 2.85f, 0.0f);
    drawBox(0.0f, 0.0f, 0.0f, 4.2f, 0.22f, 0.22f);

    glPushMatrix();
    glTranslatef(2.15f, 0.0f, 0.0f);
    glRotatef(90.0f, 0.0f, 1.0f, 0.0f);
    gluCylinder(quad, 0.65f, 0.0f, 1.15f, 4, 1);
    glPopMatrix();

    for (int f = 0; f < 3; f++) {
        float fx = -1.1f - f * 0.45f;
        glPushMatrix();
        glTranslatef(fx, 0.42f, 0.0f);
        glRotatef(38.0f, 0.0f, 0.0f, 1.0f);
        drawBox(0.0f, 0.0f, 0.0f, 0.16f, 1.05f, 0.14f);
        glPopMatrix();

        glPushMatrix();
        glTranslatef(fx, -0.42f, 0.0f);
        glRotatef(-38.0f, 0.0f, 0.0f, 1.0f);
        drawBox(0.0f, 0.0f, 0.0f, 0.16f, 1.05f, 0.14f);
        glPopMatrix();
    }
    glPopMatrix();
    glPopMatrix();

    glPopMatrix();
}

void NeighborhoodBuilder::drawPatrickInterior(float cx, float cz) {
    glPushMatrix();
    glTranslatef(cx, 0.0f, cz);
    glDisable(GL_TEXTURE_2D);

    glColor3f(0.74f, 0.65f, 0.44f);
    glPushMatrix();
    glTranslatef(0.0f, 0.07f, 0.0f);
    glRotatef(-90.0f, 1.0f, 0.0f, 0.0f);
    gluDisk(quad, 0.0f, 6.1f, 24, 1);
    glPopMatrix();

    glPushMatrix();
    glTranslatef(-1.6f, 0.08f, -1.2f);
    glRotatef(25.0f, 0.0f, 1.0f, 0.0f);
    glColor3f(0.78f, 0.68f, 0.46f);
    drawBox(0.0f, 0.55f, 0.0f,  1.9f, 0.9f, 1.6f);
    drawBox(0.0f, 1.50f, -0.6f, 1.9f, 1.4f, 0.45f);
    drawBox(-0.85f, 0.95f, 0.0f, 0.4f, 0.95f, 1.5f);
    drawBox( 0.85f, 0.95f, 0.0f, 0.4f, 0.95f, 1.5f);
    glPopMatrix();

    glPushMatrix();
    glTranslatef(1.4f, 0.08f, 1.4f);
    glRotatef(-155.0f, 0.0f, 1.0f, 0.0f);
    glColor3f(0.76f, 0.66f, 0.44f);
    drawBox(0.0f, 0.75f, 0.0f, 1.8f, 1.3f, 1.0f);
    glColor3f(0.42f, 0.38f, 0.30f);
    drawBox(0.0f, 0.80f, 0.52f, 1.3f, 0.85f, 0.05f);
    drawBox(-0.25f, 1.75f, 0.0f, 0.06f, 0.8f, 0.06f);
    drawBox( 0.25f, 1.75f, 0.0f, 0.06f, 0.8f, 0.06f);
    glPopMatrix();

    glPushMatrix();
    glTranslatef(1.2f, 0.08f, -1.8f);
    glColor3f(0.72f, 0.62f, 0.42f);
    drawBox(0.0f, 0.55f, 0.0f, 1.1f, 1.1f, 1.1f);
    glColor3f(0.84f, 0.76f, 0.52f);
    glTranslatef(0.0f, 1.1f, 0.0f);
    glRotatef(-90.0f, 1.0f, 0.0f, 0.0f);
    gluCylinder(quad, 0.12f, 0.10f, 0.5f, 8, 1);
    glTranslatef(0.0f, 0.0f, 0.45f);
    gluCylinder(quad, 0.42f, 0.20f, 0.45f, 10, 1);
    glPopMatrix();

    glPopMatrix();
}

void NeighborhoodBuilder::draw() {
    glPushMatrix();

    drawWalkways();

    // 1. منزل الأناناس (الخارج + غرفة المعيشة + غرفة النوم + الشباكين المفرّغين)
    drawPineappleHouse(-22.0f, -26.0f);
    drawPineappleInterior(-22.0f, -26.0f);

    // 2. منزل شفيق (الخارج المفرّغ + الباب المتحرك + الداخل)
    drawSquidwardHouse(-42.0f, -26.0f);
    drawSquidwardInterior(-42.0f, -26.0f);

    // 3. منزل بسيط (الداخل الرملي + الصخرة القابلة للرفع)
    drawPatrickInterior(-62.0f, -26.0f);
    drawPatrickHouse(-62.0f, -26.0f);

    glDisable(GL_TEXTURE_2D);
    glDisable(GL_BLEND);
    glPopMatrix();
}