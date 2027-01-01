// كُتب هذا الملف بمساعدة الذكاء الاصطناعي (Claude) ومصرّح عنه في تقرير المشروع.
#include "HarborPortZone.h"
#include "HarborWater.h"
#include "ShoreDecor.h"
#include "Dock.h"
#include "PortBooth.h"
#include "Buoy.h"
#include "Submarine.h"
#include "Boat.h"

// معرّفة في main.cpp، لأن harbor.update لا تستقبل الأزرار
extern bool keys[256];

// نقطة الميناء المتفق عليها مع الفريق (نقطة ثابتة داخل الخليج)
static const float HARBOR_X = 41.0f;
static const float HARBOR_Z = 18.0f;
static const float WATER_Y  = 0.9f;
static const float DECK_Y   = 1.6f;

// لا يوجد أي أمر gl هنا، لأن الكائن بينخلق قبل تجهيز OpenGL
HarborPortZone::HarborPortZone()
    : booth(NULL), submarine(NULL), boat(NULL), pWasDown(false), bWasDown(false) {}

HarborPortZone::~HarborPortZone() {
    for (size_t i = 0; i < entities.size(); i++) delete entities[i];
    entities.clear();
}

void HarborPortZone::init(TextureManager& texMgr, CameraCollision& cam) {
    // صور الميناء (قبل init العناصر، لأن الرصيف بينبني فيها داخل Display List)
    texMgr.loadBMP("harbor_wood",  "assets/textures/harbor_wood.bmp");
    texMgr.loadBMP("harbor_metal", "assets/textures/harbor_metal.bmp");
    texMgr.loadBMP("harbor_sign",  "assets/textures/harbor_sign.bmp");

    booth     = new PortBooth(-18.0f, DECK_Y, -6.0f);
    submarine = new Submarine(-5.0f, 1.5f, -6.5f, 26.0f);
    boat      = new Boat(17.0f, 1.2f, 1.5f, 9.0f, 4.5f);

    entities.push_back(new HarborWater(0.0f, WATER_Y, 0.0f));
    entities.push_back(new ShoreDecor(0.0f, WATER_Y, 0.0f));
    entities.push_back(new Dock(-8.0f, DECK_Y, -0.5f, 26.0f, 5.0f, 6.0f));
    entities.push_back(submarine);
    entities.push_back(boat);
    entities.push_back(new Buoy(-9.0f, WATER_Y, -11.5f, 0.0f, false));
    entities.push_back(new Buoy( 16.0f, WATER_Y, -12.0f, 1.5f, true));
    entities.push_back(new Buoy(-10.0f, WATER_Y,  6.0f, 3.0f, true));
    entities.push_back(new Buoy( 25.0f, WATER_Y,  9.5f, 4.5f, false));
    entities.push_back(booth);      // الأخير: زجاجه بينرسم بعد الماء

    for (size_t i = 0; i < entities.size(); i++) {
        entities[i]->init(texMgr);
        entities[i]->addColliders(cam, HARBOR_X, HARBOR_Z);
    }
}

void HarborPortZone::update(float dt) {
    // P: باب الكشك (ضغطة واحدة = تبديل واحد)
    if (keys['P'] && !pWasDown && booth != NULL) booth->toggleDoor();
    pWasDown = keys['P'];

    // B: تشغيل وإيقاف الغواصة والقارب
    if (keys['B'] && !bWasDown && submarine != NULL && boat != NULL) {
        submarine->toggle();
        boat->toggle();
    }
    bWasDown = keys['B'];

    for (size_t i = 0; i < entities.size(); i++) entities[i]->update(dt);
}

void HarborPortZone::draw() {
    glPushMatrix();
    glTranslatef(HARBOR_X, 0.0f, HARBOR_Z);

    // 1) كل الأجسام المعتمة
    glDisable(GL_BLEND);
    for (size_t i = 0; i < entities.size(); i++) entities[i]->render();

    // 2) الشفاف بعدها: الماء ثم الزجاج
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE);
    for (size_t i = 0; i < entities.size(); i++) entities[i]->renderTransparent();
    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);

    // إرجاع الإعدادات حتى لا تتأثر باقي المناطق
    glDisable(GL_TEXTURE_2D);
    PortShapes::setGlow(0.0f, 0.0f, 0.0f);
    PortShapes::setColor(1.0f, 1.0f, 1.0f);
    glPopMatrix();
}

void HarborPortZone::getSubmarineTransform(float& outX, float& outY, float& outZ, float& outAngle) const {
    if (submarine == NULL) { outX = outY = outZ = outAngle = 0.0f; return; }
    outX = HARBOR_X + submarine->getX();
    outY = submarine->getY();
    outZ = HARBOR_Z + submarine->getZ();
    outAngle = submarine->getAngle();
}
