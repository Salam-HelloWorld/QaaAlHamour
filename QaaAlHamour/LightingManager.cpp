#include "LightingManager.h"

// ---------------- رقم خاص لكل ضوء ----------------
static const GLenum LIGHT_SUN        = GL_LIGHT0;
static const GLenum LIGHT_RESTAURANT = GL_LIGHT1;
static const GLenum LIGHT_PINEAPPLE  = GL_LIGHT2;
static const GLenum LIGHT_HUT        = GL_LIGHT3;
static const GLenum LIGHT_HARBOR     = GL_LIGHT4; // كاشف
static const GLenum LIGHT_ROCKET     = GL_LIGHT5; // كاشف
static const GLenum LIGHT_SQUID      = GL_LIGHT6;
static const GLenum LIGHT_PATRICK    = GL_LIGHT7;

// ---------------- أماكن الأضواء ----------------
// الرقم الرابع w: صفر = ضوء اتجاهي (الشمس)، واحد = ضوء له مكان
static const GLfloat SUN_DIR[4]       = {  0.35f, 0.8f,  0.55f, 0.0f };
static const GLfloat PINEAPPLE_POS[4] = { -22.0f, 4.0f, -26.0f, 1.0f };
static const GLfloat SQUID_POS[4]     = { -42.0f, 4.0f, -26.0f, 1.0f };
static const GLfloat PATRICK_POS[4]   = { -62.0f, 3.0f, -26.0f, 1.0f };
static const GLfloat RESTAURANT_POS[4] = { 24.0f, 4.2f, -22.5f, 1.0f };
static const GLfloat HUT_POS[4]       = { -50.0f, 5.0f,  50.0f, 1.0f };

// أماكن مؤقتة: تُعدَّل عندما يحددها العضو الثاني
static const GLfloat HARBOR_POS[4]     = { 30.0f, 15.0f,  30.0f, 1.0f };
static const GLfloat HARBOR_DIR[3]     = { 15.0f, -15.0f, 15.0f };
static const GLfloat ROCKET_POS[4]     = { 60.0f, 18.0f,  60.0f, 1.0f };
static const GLfloat ROCKET_DIR[3]     = { 10.0f, -15.0f, 10.0f };

LightingManager::LightingManager() {
    spotlightsOn = true;
    lampsOn = true;
    lKeyWasPressed = false;
    nKeyWasPressed = false;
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
    setupPointLight(LIGHT_SQUID,      1.0f, 0.80f, 0.55f);
    setupPointLight(LIGHT_PATRICK,    1.0f, 0.70f, 0.50f);
    setupPointLight(LIGHT_HUT,        1.0f, 0.65f, 0.35f);

    setupSpotlight(LIGHT_HARBOR, 2.2f, 2.3f, 1.7f, 30.0f);
    setupSpotlight(LIGHT_ROCKET, 2.4f, 2.1f, 1.5f, 20.0f);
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
    glLightfv(LIGHT_SQUID,      GL_POSITION, SQUID_POS);
    glLightfv(LIGHT_PATRICK,    GL_POSITION, PATRICK_POS);
    glLightfv(LIGHT_HUT,        GL_POSITION, HUT_POS);

    glLightfv(LIGHT_HARBOR, GL_POSITION,       HARBOR_POS);
    glLightfv(LIGHT_HARBOR, GL_SPOT_DIRECTION, HARBOR_DIR);
    glLightfv(LIGHT_ROCKET, GL_POSITION,       ROCKET_POS);
    glLightfv(LIGHT_ROCKET, GL_SPOT_DIRECTION, ROCKET_DIR);

    setLight(LIGHT_HARBOR, spotlightsOn);
    setLight(LIGHT_ROCKET, spotlightsOn);

    setLight(LIGHT_RESTAURANT, lampsOn);
    setLight(LIGHT_PINEAPPLE,  lampsOn);
    setLight(LIGHT_SQUID,      lampsOn);
    setLight(LIGHT_PATRICK,    lampsOn);
    setLight(LIGHT_HUT,        lampsOn);

    // نلغي لمعان المواد الباقي من الفريم السابق حتى لا يلمع الرمل
    GLfloat noSpecular[4] = { 0.0f, 0.0f, 0.0f, 1.0f };
    glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, noSpecular);

    // خلفية البحر مرسومة بلا normal، فنعطيها واحداً ثابتاً ليبقى لونها متساوياً
    glNormal3f(0.0f, 1.0f, 0.0f);
}