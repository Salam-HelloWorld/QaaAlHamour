#pragma once
#include <windows.h>
#include <gl/GL.h>
#include <gl/GLU.h>
#include "TextureManager.h"
#include "CameraCollision.h"

class NeighborhoodBuilder {
private:
    TextureManager* texManager; // مؤشر لمدير الإكساءات
    GLUquadric* quad;           // كائن مساعد لرسم الكرات والأسطوانات

    // متغيرات التحكم بباب منزل الأناناس (زر O)
    bool doorOpen;
    bool oKeyWasPressed;
    float doorAngle;

    // متغيرات التحكم بباب منزل شفيق (زر I)
    bool squidDoorOpen;
    bool iKeyWasPressed;
    float squidDoorAngle;

    // متغيرات التحكم برفع صخرة منزل بسيط (زر U)
    bool patrickRockOpen;
    bool uKeyWasPressed;
    float patrickRockAngle;

    // التحقق من وجود صور الإكساء
    bool hasPineappleTex;
    bool hasWoodTex;

    // دوال مساعدة للرسم اليدوي والأشكال المقوّسة
    float getPineappleRadius(float t);
    void drawBox(float x, float y, float z, float w, float h, float d);
    void drawArchedSolid(float width, float rectH, float depth);
    void drawArchedFrame(float innerW, float rectH, float thickness, float depth);
    void drawPorthole(float radius, float depth);
    void drawWalkways();

    // دوال بناء المنازل الثلاثة وتفاصيلها الداخلية
    void drawPineappleHouse(float cx, float cz);
    void drawPineappleInterior(float cx, float cz);
    void drawPineappleBedroom(float cx, float cz, float floorY);
    void drawSquidwardHouse(float cx, float cz);
    void drawSquidwardInterior(float cx, float cz);
    void drawPatrickHouse(float cx, float cz);
    void drawPatrickInterior(float cx, float cz);

public:
    NeighborhoodBuilder();
    ~NeighborhoodBuilder();
    void init(TextureManager& texMgr, CameraCollision& cam);
    void update(float dt, const bool keys[256]);
    void draw();
};