#include "LightingManager.h"

// ---------------- رقم خاص لكل ضوء ----------------
static const GLenum LIGHT_SUN        = GL_LIGHT0;
static const GLenum LIGHT_RESTAURANT = GL_LIGHT1;
static const GLenum LIGHT_PINEAPPLE  = GL_LIGHT2;
static const GLenum LIGHT_HUT        = GL_LIGHT3;
static const GLenum LIGHT_HARBOR     = GL_LIGHT4; // كاشف
static const GLenum LIGHT_ROCKET     = GL_LIGHT5; // كاشف
static const GLenum LIGHT_ROOM       = GL_LIGHT6; // غرفة تحكم الصاروخ
static const GLenum LIGHT_BOOTH      = GL_LIGHT7; // كشك الميناء

// ---------------- أماكن الأضواء ----------------
// الرقم الرابع w: صفر = ضوء اتجاهي (الشمس)، واحد = ضوء له مكان
static const GLfloat SUN_DIR[4]       = {  0.65f, 0.85f, 0.45f, 0.0f };
static const GLfloat PINEAPPLE_POS[4]  = { -22.0f, 4.0f, -26.0f, 1.0f };
static const GLfloat RESTAURANT_POS[4] = {  24.0f, 4.2f, -22.5f, 1.0f };
static const GLfloat HUT_POS[4]        = { -44.0f, 4.2f,  47.4f, 1.0f }; // تحت مصباح الكوخ
static const GLfloat ROOM_POS[4]       = {  48.0f, 4.2f,  47.5f, 1.0f };
static const GLfloat BOOTH_POS[4]      = {  23.0f, 4.4f,  12.0f, 1.0f };

// الكاشفان: المكان ثم الاتجاه
static const GLfloat HARBOR_POS[4] = { 40.0f,  14.0f,  36.0f, 1.0f };
static const GLfloat HARBOR_DIR[3] = {  2.0f, -13.0f, -19.0f };       // نحو وسط الميناء
static const GLfloat ROCKET_POS[4] = { 38.0f,  18.0f,  36.0f, 1.0f };
static const GLfloat ROCKET_DIR[3] = { 10.0f,  -8.0f,  12.0f };       // نحو جسم الصاروخ

// ---------------- الظلال ----------------
static const float SHADOW_DARKNESS = 0.42f;

// معادلة المستوى من ثلاث نقاط: a*x + b*y + c*z + d = 0
static void m3dGetPlaneEquation(GLfloat plane[4], const GLfloat p1[3], const GLfloat p2[3], const GLfloat p3[3]) {
    GLfloat u[3], v[3];
    for (int i = 0; i < 3; i++) {
        u[i] = p2[i] - p1[i];
        v[i] = p3[i] - p1[i];
    }
    // الضرب المتجهي يعطي الاتجاه العمودي على المستوى
    plane[0] = u[1] * v[2] - u[2] * v[1];
    plane[1] = u[2] * v[0] - u[0] * v[2];
    plane[2] = u[0] * v[1] - u[1] * v[0];
    plane[3] = -(plane[0] * p1[0] + plane[1] * p1[1] + plane[2] * p1[2]);
}

// مصفوفة تُسقط أي نقطة على المستوى باتجاه الضوء
static void m3dMakePlanarShadowMatrix(GLfloat m[16], const GLfloat plane[4], const GLfloat light[4]) {
    GLfloat dot = plane[0] * light[0] + plane[1] * light[1] + plane[2] * light[2] + plane[3] * light[3];
    for (int col = 0; col < 4; col++) {
        for (int row = 0; row < 4; row++) {
            m[col * 4 + row] = ((row == col) ? dot : 0.0f) - light[row] * plane[col];
        }
    }
}

// عكس مصفوفة الكاميرا: هي دوران + إزاحة فقط، فالعكس = منقول الدوران وإزاحة معاكسة
static void invertCamera(GLfloat inv[16], const GLfloat v[16]) {
    for (int c = 0; c < 3; c++) {
        for (int r = 0; r < 3; r++) inv[c * 4 + r] = v[r * 4 + c];
        inv[c * 4 + 3] = 0.0f;
    }
    for (int r = 0; r < 3; r++)
        inv[12 + r] = -(v[r * 4] * v[12] + v[r * 4 + 1] * v[13] + v[r * 4 + 2] * v[14]);
    inv[15] = 1.0f;
}

LightingManager::LightingManager() {
    spotlightsOn = true;
    lampsOn = true;
    shadowsOn = true;
    shadowY = 0.0f;
    lKeyWasPressed = false;
    nKeyWasPressed = false;
    hKeyWasPressed = false;
}

// الألوان والإعدادات الثابتة: مرة واحدة
void LightingManager::init() {
    glEnable(GL_LIGHTING);
    glEnable(GL_NORMALIZE);      // يصحح الـ normals بعد glScalef

    // يجعل glColor يعمل مع الإضاءة
    glColorMaterial(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE);
    glEnable(GL_COLOR_MATERIAL);

    // نلغي الضوء العام الافتراضي، لأن الشمس فيها ambient خاص بها
    GLfloat noAmbient[4] = { 0.0f, 0.0f, 0.0f, 1.0f };
    glLightModelfv(GL_LIGHT_MODEL_AMBIENT, noAmbient);

    setupSun();

    setupPointLight(LIGHT_RESTAURANT, 1.0f, 0.75f, 0.45f);
    setupPointLight(LIGHT_PINEAPPLE,  1.0f, 0.75f, 0.45f);
    setupPointLight(LIGHT_ROOM,       0.75f, 0.90f, 1.0f);
    setupPointLight(LIGHT_BOOTH,      1.0f, 0.80f, 0.50f);
    setupPointLight(LIGHT_HUT,        1.0f, 0.65f, 0.35f);

    setupSpotlight(LIGHT_HARBOR, 2.2f, 2.3f, 1.7f, 30.0f);
    setupSpotlight(LIGHT_ROCKET, 2.4f, 2.1f, 1.5f, 22.0f);
}

void LightingManager::setupSun() {
    GLfloat ambient[4] = { 0.52f, 0.53f, 0.56f, 1.0f }; // يصل لكل مكان حتى الظل
    GLfloat diffuse[4] = { 0.62f, 0.61f, 0.57f, 1.0f }; // يصل للوجوه المقابلة للشمس

    glLightfv(LIGHT_SUN, GL_AMBIENT, ambient);
    glLightfv(LIGHT_SUN, GL_DIFFUSE, diffuse);
    glEnable(LIGHT_SUN);
}

void LightingManager::setupPointLight(GLenum light, float r, float g, float b) {
    GLfloat color[4] = { r, g, b, 1.0f };
    glLightfv(light, GL_DIFFUSE, color);

    // الضوء يضعف كلما ابتعدنا عنه
    glLightf(light, GL_CONSTANT_ATTENUATION,  1.0f);
    glLightf(light, GL_LINEAR_ATTENUATION,    0.08f);
    glLightf(light, GL_QUADRATIC_ATTENUATION, 0.03f);
}

void LightingManager::setupSpotlight(GLenum light, float r, float g, float b, float cutoff) {
    GLfloat color[4] = { r, g, b, 1.0f };
    glLightfv(light, GL_DIFFUSE, color);
    glLightf(light, GL_SPOT_CUTOFF, cutoff);  // نصف زاوية المخروط بالدرجات
    glLightf(light, GL_SPOT_EXPONENT, 8.0f);  // أقوى في الوسط وأخف عند الأطراف
    glLightf(light, GL_QUADRATIC_ATTENUATION, 0.003f); // حتى لا يصل إلى خلفية البحر
}

void LightingManager::update(float dt, const bool keys[256]) {
    // تشغيل وإطفاء الكاشفين بزر L
    if (keys['L']) {
        if (!lKeyWasPressed) {
            spotlightsOn = !spotlightsOn;
            lKeyWasPressed = true;
        }
    } else {
        lKeyWasPressed = false;
    }

    // تشغيل وإطفاء اللمبات بزر N
    if (keys['N']) {
        if (!nKeyWasPressed) {
            lampsOn = !lampsOn;
            nKeyWasPressed = true;
        }
    } else {
        nKeyWasPressed = false;
    }

    // تشغيل وإطفاء الظلال بزر H
    if (keys['H']) {
        if (!hKeyWasPressed) {
            shadowsOn = !shadowsOn;
            hKeyWasPressed = true;
        }
    } else {
        hKeyWasPressed = false;
    }
}

void LightingManager::setLight(GLenum light, bool on) {
    if (on) glEnable(light);
    else    glDisable(light);
}

// الأماكن: كل فريم بعد الكاميرا، وإلا تتحرك الأضواء معها
void LightingManager::applyLights() {
    glLightfv(LIGHT_SUN,        GL_POSITION, SUN_DIR);
    glLightfv(LIGHT_RESTAURANT, GL_POSITION, RESTAURANT_POS);
    glLightfv(LIGHT_PINEAPPLE,  GL_POSITION, PINEAPPLE_POS);
    glLightfv(LIGHT_ROOM,       GL_POSITION, ROOM_POS);
    glLightfv(LIGHT_BOOTH,      GL_POSITION, BOOTH_POS);
    glLightfv(LIGHT_HUT,        GL_POSITION, HUT_POS);

    glLightfv(LIGHT_HARBOR, GL_POSITION,       HARBOR_POS);
    glLightfv(LIGHT_HARBOR, GL_SPOT_DIRECTION, HARBOR_DIR);
    glLightfv(LIGHT_ROCKET, GL_POSITION,       ROCKET_POS);
    glLightfv(LIGHT_ROCKET, GL_SPOT_DIRECTION, ROCKET_DIR);

    setLight(LIGHT_HARBOR, spotlightsOn);
    setLight(LIGHT_ROCKET, spotlightsOn);

    setLight(LIGHT_RESTAURANT, lampsOn);
    setLight(LIGHT_PINEAPPLE,  lampsOn);
    setLight(LIGHT_ROOM,       lampsOn);
    setLight(LIGHT_BOOTH,      lampsOn);
    setLight(LIGHT_HUT,        lampsOn);

    // نلغي لمعان المواد الباقي من الفريم السابق حتى لا يلمع الرمل
    GLfloat noSpecular[4] = { 0.0f, 0.0f, 0.0f, 1.0f };
    glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, noSpecular);

    // خلفية البحر مرسومة بلا normal، فنعطيها واحداً ثابتاً ليبقى لونها متساوياً
    glNormal3f(0.0f, 1.0f, 0.0f);
}

// ------------------------- الظلال المستوية -------------------------
// نستخدم الـ stencil: رقم صغير لكل بكسل على الشاشة
//   1 = هنا يظهر سطح الأرض        2 = هنا يظهر سطح الأرض وعليه ظل
bool LightingManager::beginShadows(float groundY, float minY) {
    GLint stencilBits = 0;
    glGetIntegerv(GL_STENCIL_BITS, &stencilBits);
    if (!shadowsOn || stencilBits == 0) return false;

    shadowY = groundY;

    // لا نرسم ألواناً ولا عمقاً في هذه المرحلة، فقط stencil
    glColorMask(GL_FALSE, GL_FALSE, GL_FALSE, GL_FALSE);
    glDepthMask(GL_FALSE);
    glClearStencil(0);
    glClear(GL_STENCIL_BUFFER_BIT);
    glEnable(GL_STENCIL_TEST);

    // 1) نضع 1 في كل بكسل يظهر فيه السطح (غير مغطى ببناء)
    glStencilFunc(GL_ALWAYS, 1, 0xFF);
    glStencilOp(GL_KEEP, GL_KEEP, GL_REPLACE);
    drawShadowSurface();

    // 2) مصفوفة الظل: مستوى السطح من ثلاث نقاط، ثم الإسقاط باتجاه الشمس
    const GLfloat p1[3] = { 0.0f, shadowY, 0.0f };
    const GLfloat p2[3] = { 0.0f, shadowY, 1.0f };
    const GLfloat p3[3] = { 1.0f, shadowY, 0.0f };
    GLfloat plane[4], shadow[16], view[16], invView[16], m[16];
    m3dGetPlaneEquation(plane, p1, p2, p3);
    m3dMakePlanarShadowMatrix(shadow, plane, SUN_DIR);

    // نضعها في الـ projection، فيبقى كود رسم المباني كما هو
    glGetFloatv(GL_MODELVIEW_MATRIX, view);
    invertCamera(invView, view);
    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glMultMatrixf(view);
    glMultMatrixf(shadow);
    glMultMatrixf(invView);

    // نبدّل صف العمق بالارتفاع الحقيقي، فيقص الـ near plane كل ما هو تحت minY
    // (حتى لا ترمي الطرقات والساحات ظلاً على نفسها)
    const float k = 0.005f;
    glGetFloatv(GL_PROJECTION_MATRIX, m);
    for (int c = 0; c < 4; c++) {
        GLfloat height = invView[c * 4 + 1] - ((c == 3) ? minY : 0.0f);
        m[c * 4 + 2] = -m[c * 4 + 3] + k * height;
    }
    glLoadMatrixf(m);
    glMatrixMode(GL_MODELVIEW);

    // 3) كل بكسل فيه 1 ووقع عليه ظل يصبح 2 (مرة واحدة فقط مهما تراكبت الظلال)
    glDepthFunc(GL_ALWAYS);
    glStencilFunc(GL_EQUAL, 1, 0xFF);
    glStencilOp(GL_KEEP, GL_KEEP, GL_INCR);

    glEnable(GL_ALPHA_TEST);     // الأشياء الشفافة (ماء، زجاج، فقاعات) بلا ظل
    glAlphaFunc(GL_GREATER, 0.9f);
    return true;
}

void LightingManager::endShadows() {
    glMatrixMode(GL_PROJECTION);
    glPopMatrix();
    glMatrixMode(GL_MODELVIEW);
    glDepthFunc(GL_LEQUAL);
    glDisable(GL_ALPHA_TEST);
    glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);

    // 4) نغمّق السطح حيث الرقم 2
    glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT | GL_COLOR_BUFFER_BIT);
    glStencilFunc(GL_EQUAL, 2, 0xFF);
    glStencilOp(GL_KEEP, GL_KEEP, GL_KEEP);
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_LIGHTING);
    glDisable(GL_TEXTURE_2D);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glColor4f(0.02f, 0.05f, 0.10f, SHADOW_DARKNESS);
    drawShadowSurface();
    glPopAttrib();

    glDisable(GL_STENCIL_TEST);
    glDepthMask(GL_TRUE);
}

// مربعات صغيرة بدل مربع واحد كبير، حتى يُحسب الضباب بدقة
void LightingManager::drawShadowSurface() {
    const float size = 140.0f, step = 14.0f;
    for (float x = -size; x < size; x += step) {
        glBegin(GL_QUAD_STRIP);
        for (float z = -size; z <= size; z += step) {
            glVertex3f(x,        shadowY, z);
            glVertex3f(x + step, shadowY, z);
        }
        glEnd();
    }
}