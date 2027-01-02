#include "MarineActors.h"
#include "SimpleModel3DS.h"
#include <cmath>
#include <cstdlib>

static const float PI_MA = 3.14159265f;
static const float BUBBLE_TOP = 25.0f; // عند هذا الارتفاع ترجع الفقاعة للقاع

// رقم عشوائي بين lo و hi
static float randomRange(float lo, float hi) {
    return lo + (hi - lo) * (float)rand() / (float)RAND_MAX;
}

// ------------------------- موديل جاهز من ملف 3ds -------------------------
static SimpleModel3DS readyModel;
static const char* READY_MODEL_FILE = "assets/models/Spongebob.3ds"; // اسم الملف

extern bool keys[256];            // معرّفة في main.cpp

static float modelHeight  = 4.0f;  // الحجم  (X أكبر، Z أصغر)
static float modelFacing  = 0.0f;  // الاتجاه (T يلفه 90 درجة)
static bool  modelWalking = true;  // الحركة  (G تشغيل وإيقاف)
static float modelAngle   = 0.0f;  // مكانه على الدائرة
static float modelTime    = 0.0f;  // وقت المشي، لحركة النط

static void updateReadyModel(float dt) {
    static bool gWasDown = false, tWasDown = false;

    if (keys['X']) modelHeight += 3.0f * dt;
    if (keys['Z']) modelHeight -= 3.0f * dt;
    if (modelHeight < 0.5f)  modelHeight = 0.5f;
    if (modelHeight > 15.0f) modelHeight = 15.0f;

    if (keys['T'] && !tWasDown) modelFacing += 90.0f;
    tWasDown = keys['T'];

    if (keys['G'] && !gWasDown) modelWalking = !modelWalking;
    gWasDown = keys['G'];

    if (modelWalking) {
        modelAngle += 0.5f * dt;   // سرعة المشي
        modelTime  += dt;
    }
}

static void drawReadyModel() {
    // يمشي على دائرة قدام الكوخ، وينط قليلاً
    float x = -35.0f + 4.0f * cosf(modelAngle);
    float z =  28.0f + 4.0f * sinf(modelAngle);
    float y =  0.10f + 0.3f * fabsf(sinf(modelTime * 5.0f));

    glPushMatrix();
    glTranslatef(x, y, z);
    glRotatef(-modelAngle * 180.0f / PI_MA + modelFacing, 0.0f, 1.0f, 0.0f);
    readyModel.drawWithHeight(modelHeight);
    glPopMatrix();
}

// ------------------------- ستارة الكوخ -------------------------

// قماش قصير معلق فوق باب الكوخ: ثابت من فوق ويتمايل من تحت
static void drawHutCurtain(float time) {
    const float left = -45.5f, width = 3.0f; // عرض الباب
    const float top = 3.98f, length = 1.15f;
    const int cols = 24, rows = 6;

    float angle = 10.0f * sinf(time * 1.6f);  // تمايل الستارة كلها

    glPushMatrix();
    glTranslatef(left, top, 40.72f);          // المحور عند أعلى الستارة
    glRotatef(angle, 1.0f, 0.0f, 0.0f);

    for (int i = 0; i < rows; i++) {
        glBegin(GL_QUAD_STRIP);
        for (int j = 0; j <= cols; j++) {
            float u = (float)j / cols;
            // خطوط مرجانية وكريمية، كل 3 خطوات لون
            if ((j / 3) % 2 == 0) glColor3f(0.90f, 0.42f, 0.36f);
            else                  glColor3f(0.98f, 0.90f, 0.74f);

            for (int k = 0; k <= 1; k++) {
                float t = (float)(i + k) / rows; // 0 فوق، 1 تحت
                float fold = u * 8.0f * PI_MA;
                float wave = 0.07f * (0.4f + 0.6f * t) * sinf(fold + time * 2.0f * t);
                float hem = 0.12f * t * fabsf(sinf(u * 4.0f * PI_MA)); // حافة مموجة

                glNormal3f(0.5f * cosf(fold), 0.0f, -1.0f);
                glVertex3f(u * width, -t * length - hem, wave);
            }
        }
        glEnd();
    }
    glPopMatrix();
}

MarineActors::MarineActors() {
    time = 0.0f;
    quad = NULL;
}

MarineActors::~MarineActors() {
    if (quad != NULL) {
        gluDeleteQuadric(quad);
        quad = NULL;
    }
}

void MarineActors::init(TextureManager& texMgr) {
    if (quad == NULL) quad = gluNewQuadric();
    readyModel.load(READY_MODEL_FILE);
    jellyfish.clear();

    // x, baseY, z, amplitude, speed, phase
    const Jellyfish list[] = {
        { -85.0f,  8.0f, 25.0f, 2.0f, 1.5f, 0.0f },
        { -70.0f, 10.0f, 30.0f, 2.5f, 1.2f, 1.0f },
        { -80.0f, 12.0f, 42.0f, 2.0f, 1.0f, 2.0f },
        { -69.0f,  7.5f, 51.0f, 2.0f, 1.6f, 3.0f },
        { -88.0f,  9.0f, 55.0f, 3.0f, 1.1f, 4.0f },
        { -74.0f, 11.0f, 62.0f, 2.0f, 1.4f, 5.0f },
        { -64.0f,  8.0f, 72.0f, 2.5f, 1.3f, 0.5f },
        { -84.0f, 10.0f, 77.0f, 3.0f, 1.0f, 1.5f },

        // ربع البيوت
        { -10.0f, 13.0f, -50.0f, 2.0f, 1.2f, 0.8f },
        { -58.0f, 15.0f, -50.0f, 2.5f, 1.0f, 2.2f },
        { -80.0f,  9.0f, -30.0f, 2.0f, 1.4f, 3.6f },

        // ربع المطعم
        {  48.0f, 10.0f, -12.0f, 2.0f, 1.3f, 1.4f },
        {  45.0f, 12.0f, -45.0f, 2.5f, 1.1f, 2.8f },
        {   8.0f, 10.0f, -62.0f, 2.0f, 1.5f, 4.4f },

        // ربع الميناء
        {  15.0f, 12.0f,  35.0f, 2.0f, 1.2f, 0.3f },
        {  75.0f, 11.0f,  40.0f, 2.5f, 1.0f, 1.9f },
        {  20.0f, 10.0f,  80.0f, 2.0f, 1.4f, 5.2f }
    };
    const int count = sizeof(list) / sizeof(list[0]);
    for (int i = 0; i < count; i++) {
        jellyfish.push_back(list[i]);
    }

    fish.clear();
    //            centerX    y   centerZ radius speed   اللون
    addFishGroup(-30.0f,  5.0f, 25.0f, 10.0f,  0.6f, 1.00f, 0.55f, 0.15f); // قدام الكوخ
    addFishGroup(-30.0f,  7.0f, 75.0f, 12.0f,  0.5f, 0.95f, 0.85f, 0.25f); // خلف الكوخ
    addFishGroup(-44.0f, 11.5f, 46.0f,  9.0f, -0.7f, 0.35f, 0.80f, 0.55f); // فوق الكوخ

    // باقي الأرباع
    addFishGroup(-42.0f,  8.0f, -55.0f, 10.0f,  0.5f, 0.90f, 0.40f, 0.45f); // خلف البيوت
    addFishGroup( 24.0f, 16.0f, -25.0f,  9.0f, -0.6f, 0.40f, 0.65f, 0.95f); // فوق المطعم
    addFishGroup( 62.0f,  7.0f, -58.0f, 10.0f,  0.6f, 1.00f, 0.55f, 0.15f); // خلف المطعم
    addFishGroup( 28.0f, 13.0f,  66.0f, 10.0f,  0.5f, 0.70f, 0.50f, 0.95f); // ربع الميناء

    bubbles.clear();
    addBubbleSource(-75.0f, 50.0f); // بين القناديل
    addBubbleSource(-33.0f, 43.0f); // جنب الكوخ
    addBubbleSource(-60.0f, 85.0f); // خلف الكوخ

    // باقي الأرباع
    addBubbleSource(-10.0f, -45.0f); // جنب الأناناس
    addBubbleSource(-75.0f, -45.0f); // خلف بيت بسيط
    addBubbleSource( 45.0f, -20.0f); // جنب المطعم
    addBubbleSource( 10.0f, -50.0f); // خلف المطعم
    addBubbleSource( 20.0f,  60.0f); // ربع الميناء
    addBubbleSource( 72.0f,  45.0f); // ربع الميناء
}

void MarineActors::update(float dt) {
    time += dt; // dt بالثواني، فالسرعة نفسها على كل الأجهزة
    updateReadyModel(dt);

    for (size_t i = 0; i < fish.size(); i++) {
        fish[i].angle += fish[i].speed * dt;

        // نرجع الزاوية ضمن دورة واحدة حتى لا تكبر بلا حدود
        if (fish[i].angle >  2.0f * PI_MA) fish[i].angle -= 2.0f * PI_MA;
        if (fish[i].angle < -2.0f * PI_MA) fish[i].angle += 2.0f * PI_MA;
    }

    for (size_t i = 0; i < bubbles.size(); i++) {
        bubbles[i].y += bubbles[i].speed * dt;
        if (bubbles[i].y > BUBBLE_TOP) bubbles[i].y = 0.0f;
    }
}

void MarineActors::draw() {
    glPushMatrix();
    glDisable(GL_TEXTURE_2D);

    for (size_t i = 0; i < jellyfish.size(); i++) {
        drawJellyfish(jellyfish[i]);
    }
    for (size_t i = 0; i < fish.size(); i++) {
        drawFish(fish[i]);
    }

    drawHutCurtain(time);
    drawReadyModel();

    drawBubbles(); // آخر شيء لأنها شفافة

    glColor3f(1.0f, 1.0f, 1.0f);
    glPopMatrix();
}

void MarineActors::drawJellyfish(const Jellyfish& j) {
    // الصعود والنزول: موجة جيبية حول baseY
    float y = j.baseY + j.amplitude * sinf(time * j.speed + j.phase);

    // النبض: الجسم يتوسع ويضيق قليلاً
    float pulse = 1.0f + 0.12f * sinf(time * 3.0f + j.phase);

    glPushMatrix();
    glTranslatef(j.x, y, j.z);
    drawTentacles(1.5f, j.phase);
    glScalef(pulse, 1.0f, pulse);
    drawBell(1.5f);
    glPopMatrix();
}

// جسم القنديل: نصف كرة مرسومة يدوياً، حلقة فوق حلقة + البقع الدائرية
void MarineActors::drawBell(float radius) {
    const int rings = 8;
    const int slices = 20;

    for (int r = 0; r < rings; r++) {
        float a0 = (float)r / rings * PI_MA * 0.5f;       // 0 عند الحافة السفلية
        float a1 = (float)(r + 1) / rings * PI_MA * 0.5f; // 90 درجة عند القمة

        glBegin(GL_QUAD_STRIP);
        for (int s = 0; s <= slices; s++) {
            float b = (float)s / slices * 2.0f * PI_MA;

            // اللون أغمق عند الحافة وأفتح عند القمة
            float c0 = (float)r / rings;
            float c1 = (float)(r + 1) / rings;

            // في الكرة: اتجاه النقطة من المركز هو نفسه الـ normal
            float nx = cosf(a1) * cosf(b), ny = sinf(a1), nz = cosf(a1) * sinf(b);
            glColor3f(0.80f + 0.20f * c1, 0.30f + 0.40f * c1, 0.60f + 0.28f * c1);
            glNormal3f(nx, ny, nz);
            glVertex3f(nx * radius, ny * radius, nz * radius);

            nx = cosf(a0) * cosf(b); ny = sinf(a0); nz = cosf(a0) * sinf(b);
            glColor3f(0.80f + 0.20f * c0, 0.30f + 0.40f * c0, 0.60f + 0.28f * c0);
            glNormal3f(nx, ny, nz);
            glVertex3f(nx * radius, ny * radius, nz * radius);
        }
        glEnd();
    }

    // إغلاق الجسم من الأسفل بقرص
    glColor3f(0.62f, 0.20f, 0.46f);
    glNormal3f(0.0f, -1.0f, 0.0f);
    glBegin(GL_TRIANGLE_FAN);
    glVertex3f(0.0f, 0.0f, 0.0f);
    for (int s = 0; s <= slices; s++) {
        float b = (float)s / slices * 2.0f * PI_MA;
        glVertex3f(cosf(b) * radius, 0.0f, sinf(b) * radius);
    }
    glEnd();

    // إضافة البقع الدائرية على سطح الجرس
    // زاوية الارتفاع (أعلى/أسفل)، زاوية الدوران (يمين/يسار)، ونصف قطر البقعة
    const float spots[][3] = {
        { 0.65f, 0.3f,  0.34f }, // بقعة كبيرة
        { 0.32f, 0.6f,  0.19f }, // بقعة صغيرة يمين
        { 0.30f, 0.05f, 0.19f }, // بقعة صغيرة يسار
        // تكرار على الجهة الثانية لتظهر من كل الزوايا
        { 0.65f, 3.4f,  0.34f },
        { 0.32f, 3.7f,  0.19f },
        { 0.30f, 3.15f, 0.19f }
    };
    const int spotCount = sizeof(spots) / sizeof(spots[0]);

    for (int i = 0; i < spotCount; i++) {
        float a = spots[i][0];  // الارتفاع (راديان)
        float b = spots[i][1];  // الدوران حول القنديل (راديان)
        float sr = spots[i][2]; // حجم البقعة

        float nx = cosf(a) * cosf(b);
        float ny = sinf(a);
        float nz = cosf(a) * sinf(b);

        // إبعادها قليلاً عن السطح (radius + 0.02f) لتجنب التداخل
        float sx = nx * (radius + 0.02f);
        float sy = ny * (radius + 0.02f);
        float sz = nz * (radius + 0.02f);

        glPushMatrix();
        glTranslatef(sx, sy, sz);

        // لف البقعة لتنام على سطح الكرة
        float rotY = b * 180.0f / PI_MA;
        float rotX = -a * 180.0f / PI_MA;
        glRotatef(-rotY + 90.0f, 0.0f, 1.0f, 0.0f);
        glRotatef(rotX, 1.0f, 0.0f, 0.0f);

        // الإطار البنفسجي الغامق
        glColor3f(0.55f, 0.18f, 0.85f);
        gluDisk(quad, sr * 0.78, sr, 18, 1);

        // القلب البنفسجي الفاتح
        glColor3f(0.75f, 0.45f, 0.98f);
        gluDisk(quad, 0.0, sr * 0.80, 18, 1);

        glPopMatrix();
    }
}

// الأذرع: 6 خطوط تتمايل، وطرفها السفلي يتحرك أكثر من أعلاها
void MarineActors::drawTentacles(float radius, float phase) {
    const int arms = 6;
    const int segs = 10;
    const float length = 2.8f;

    glLineWidth(3.0f);
    glColor3f(0.95f, 0.55f, 0.78f);
    glNormal3f(0.0f, 1.0f, 0.0f);

    for (int a = 0; a < arms; a++) {
        float b = (float)a / arms * 2.0f * PI_MA;
        float startX = cosf(b) * radius * 0.6f;
        float startZ = sinf(b) * radius * 0.6f;

        glBegin(GL_LINE_STRIP);
        for (int s = 0; s <= segs; s++) {
            float t = (float)s / segs; // 0 فوق، 1 تحت
            float sway = sinf(time * 2.5f + phase + a - t * 4.0f) * 0.35f * t;
            glVertex3f(startX + sway, -t * length, startZ + sway * 0.5f);
        }
        glEnd();
    }

    glLineWidth(1.0f);
}

// ------------------------- الأسماك -------------------------

// ثلاث سمكات على نفس الدائرة، بين كل واحدة والثانية 120 درجة
void MarineActors::addFishGroup(float centerX, float y, float centerZ, float radius, float speed,
                                float r, float g, float b) {
    for (int i = 0; i < 3; i++) {
        Fish f;
        f.centerX = centerX; f.y = y; f.centerZ = centerZ;
        f.radius = radius;
        f.angle = i * 2.0f * PI_MA / 3.0f;
        f.speed = speed;
        f.r = r; f.g = g; f.b = b;
        fish.push_back(f);
    }
}

void MarineActors::drawFish(const Fish& f) {
    // المكان على الدائرة
    float x = f.centerX + f.radius * cosf(f.angle);
    float z = f.centerZ + f.radius * sinf(f.angle);
    float y = f.y + 0.4f * sinf(time * 1.5f + f.angle);

    // السمكة مرسومة ورأسها باتجاه +X، فنلفها لتنظر باتجاه السباحة
    float angleDeg = f.angle * 180.0f / PI_MA;
    float heading = (f.speed > 0.0f) ? -(angleDeg + 90.0f) : -(angleDeg - 90.0f);

    // زاوية الذيل يميناً ويساراً
    float wag = 25.0f * sinf(time * 9.0f + f.angle);

    glPushMatrix();
    glTranslatef(x, y, z);
    glRotatef(heading, 0.0f, 1.0f, 0.0f);
    drawFishBody(f.r, f.g, f.b);
    drawFishFins(f.r, f.g, f.b, wag);
    glPopMatrix();
}

// الجسم: حلقات بيضوية من الذيل إلى الرأس على محور X
void MarineActors::drawFishBody(float r, float g, float b) {
    const int rings = 12;
    const int slices = 14;
    const float halfLength = 1.3f;

    for (int i = 0; i < rings; i++) {
        glBegin(GL_QUAD_STRIP);
        for (int s = 0; s <= slices; s++) {
            float c = (float)s / slices * 2.0f * PI_MA;
            for (int k = 0; k <= 1; k++) {
                float a = (float)(i + k) / rings * PI_MA; // 0 عند الذيل، 180 عند الرأس
                float ring = sinf(a);                     // الحلقة صغيرة عند الطرفين
                float up = sinf(c);

                // الظهر أغمق والبطن أفتح
                float shade = 0.82f - 0.22f * up;
                glColor3f(r * shade, g * shade, b * shade);
                glNormal3f(-cosf(a), ring * up, ring * cosf(c));
                glVertex3f(-cosf(a) * halfLength,
                           ring * up * 0.65f,
                           ring * cosf(c) * 0.38f);
            }
        }
        glEnd();
    }

    // العينان: كرة بيضاء وداخلها كرة سوداء، على كل جهة
    for (int side = -1; side <= 1; side += 2) {
        glPushMatrix();
        glTranslatef(0.85f, 0.18f, side * 0.24f);
        glColor3f(1.0f, 1.0f, 1.0f);
        gluSphere(quad, 0.13, 10, 8);
        glTranslatef(0.04f, 0.0f, side * 0.08f);
        glColor3f(0.05f, 0.05f, 0.08f);
        gluSphere(quad, 0.075, 8, 6);
        glPopMatrix();
    }
}

// الذيل والزعنفة العلوية: مثلثات
void MarineActors::drawFishFins(float r, float g, float b, float wag) {
    glColor3f(r * 0.75f, g * 0.60f, b * 0.60f);
    glNormal3f(0.0f, 0.0f, 1.0f);

    // الزعنفة العلوية ثابتة على الظهر
    glBegin(GL_TRIANGLES);
    glVertex3f( 0.45f, 0.55f, 0.0f);
    glVertex3f(-0.65f, 0.50f, 0.0f);
    glVertex3f(-0.50f, 1.05f, 0.0f);
    glEnd();

    // الذيل يدور حول نقطة اتصاله بالجسم
    glPushMatrix();
    glTranslatef(-1.15f, 0.0f, 0.0f);
    glRotatef(wag, 0.0f, 1.0f, 0.0f);
    glBegin(GL_TRIANGLES);
    glVertex3f( 0.0f,  0.0f,  0.0f);
    glVertex3f(-0.85f, 0.70f, 0.0f);
    glVertex3f(-0.55f, 0.0f,  0.0f);

    glVertex3f( 0.0f,  0.0f,  0.0f);
    glVertex3f(-0.55f, 0.0f,  0.0f);
    glVertex3f(-0.85f, -0.70f, 0.0f);
    glEnd();
    glPopMatrix();
}

// ------------------------- الفقاعات -------------------------

// 10 فقاعات من نفس النقطة، بأحجام وسرعات وارتفاعات مختلفة
void MarineActors::addBubbleSource(float x, float z) {
    for (int i = 0; i < 10; i++) {
        Bubble b;
        b.x = x + randomRange(-1.0f, 1.0f);
        b.z = z + randomRange(-1.0f, 1.0f);
        b.y = randomRange(0.0f, BUBBLE_TOP);
        b.radius = randomRange(0.15f, 0.40f);
        b.speed = randomRange(2.0f, 4.0f);
        b.phase = randomRange(0.0f, 2.0f * PI_MA);
        bubbles.push_back(b);
    }
}

void MarineActors::drawBubbles() {
    // تفعيل الشفافية
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE); // الفقاعة لا تخفي ما خلفها

    for (size_t i = 0; i < bubbles.size(); i++) {
        const Bubble& b = bubbles[i];
        float sway = 0.35f * sinf(time * 2.0f + b.phase); // تمايل خفيف

        glPushMatrix();
        glTranslatef(b.x + sway, b.y, b.z);

        glColor4f(0.75f, 0.92f, 1.0f, 0.30f); // الرقم الرابع: الشفافية
        gluSphere(quad, b.radius, 14, 10);

        // لمعة بيضاء صغيرة
        glTranslatef(b.radius * 0.35f, b.radius * 0.45f, b.radius * 0.35f);
        glColor4f(1.0f, 1.0f, 1.0f, 0.85f);
        gluSphere(quad, b.radius * 0.22f, 8, 6);

        glPopMatrix();
    }

    // إرجاع كل شيء كما كان
    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);
}