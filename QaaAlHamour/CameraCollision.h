#pragma once
#include <windows.h>
#include <gl/GL.h>
#include <gl/GLU.h>
#include <vector>

// بنية صندوق التصادم (AABB)
struct AABB {
    float minX, minY, minZ;
    float maxX, maxY, maxZ;
};

// أنماط الكاميرا الثلاثة
enum CameraMode {
    CAM_FREE_ROAM = 0, // التجوال الحر
    CAM_ORBIT     = 1, // الدوران حول المشهد
    CAM_DRIVER    = 2  // مقعد السائق
};

class CameraCollision {
private:
    std::vector<AABB> colliders; // قائمة صناديق التصادم المسجّلة
    CameraMode mode;

    // موقع الكاميرا وزوايا النظر (بالدرجات)
    float posX, posY, posZ;
    float yaw;   // الدوران يمين ويسار
    float pitch; // النظر للأعلى والأسفل

    // إعدادات نمط الدوران حول المشهد (Orbit)
    float orbitAngle;
    float orbitRadius;
    float orbitHeight;

    float playerRadius; // نصف قطر جسم اللاعب لمنع الاقتراب الزائد من الجدران

    // متغيرات تتبع حركة الماوس
    int lastMouseX, lastMouseY;
    bool isDragging;

    bool checkCollision(float x, float y, float z);

public:
    void init();
    void addCollider(float minX, float minY, float minZ, float maxX, float maxY, float maxZ);
    void update(const bool keys[256], float dt);
    void handleMouse(int mouseX, int mouseY, bool isClicked, bool isRClicked);
    void handleMouseWheel(int delta);
    void applyView();

    // دوال جلب موقع الكاميرا لربطها لاحقاً مع كلاس الصوت (AudioManager)
    float getX() const { return posX; }
    float getY() const { return posY; }
    float getZ() const { return posZ; }
    CameraMode getMode() const { return mode; }
};