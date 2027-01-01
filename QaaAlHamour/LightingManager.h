#pragma once
#include <windows.h>
#include <gl/GL.h>

// كلاس الإضاءة: شمس + 5 أضواء نقطية + كاشفان
class LightingManager {
private:
    bool spotlightsOn;
    bool lampsOn;        // لمبات البيوت والكوخ والمطعم
    bool lKeyWasPressed; // حتى تُحسب الضغطة مرة واحدة
    bool kKeyWasPressed;

    void setupSun();
    void setLight(GLenum light, bool on);
    void setupPointLight(GLenum light, float r, float g, float b);
    void setupSpotlight(GLenum light, float r, float g, float b, float cutoff);

public:
    LightingManager();
    void init();
    void update(float dt, const bool keys[256]);
    void applyLights(); // تُستدعى كل فريم بعد الكاميرا مباشرة
};