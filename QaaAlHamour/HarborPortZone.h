#pragma once
// كُتب هذا الملف بمساعدة الذكاء الاصطناعي (Claude) ومصرّح عنه في تقرير المشروع.
#include <vector>
#include "TextureManager.h"
#include "CameraCollision.h"

class PortEntity;
class PortBooth;
class Submarine;
class Boat;

// مدير الميناء: بيملك كل العناصر، وبيشغلها وبيرسمها بالترتيب الصحيح.
class HarborPortZone {
private:
    std::vector<PortEntity*> entities;   // كل العناصر من خلال الكلاس الأساس
    PortBooth* booth;                    // مؤشرات خاصة للتفاعل بالأزرار
    Submarine* submarine;
    Boat*      boat;
    bool pWasDown, bWasDown;

    // النسخ ممنوع لأن الكلاس بيملك مؤشرات
    HarborPortZone(const HarborPortZone&);
    HarborPortZone& operator=(const HarborPortZone&);

public:
    HarborPortZone();
    ~HarborPortZone();

    void init(TextureManager& texMgr, CameraCollision& cam);
    void update(float dt);
    void draw();

    // موقع الغواصة بإحداثيات العالم، لربط كاميرا مقعد السائق لاحقاً
    void getSubmarineTransform(float& outX, float& outY, float& outZ, float& outAngle) const;
};
