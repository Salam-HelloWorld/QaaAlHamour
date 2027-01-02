#pragma once
#include <windows.h>
#include <gl/GL.h>
#include <gl/GLU.h>

// كلاس الإضاءة والظلال: شمس + 5 أضواء نقطية + كاشفان + ظلال مستوية
class LightingManager {
private:
    bool spotlightsOn;
    bool lampsOn;        // لمبات البيوت والكوخ والمطعم
    bool shadowsOn;
    float shadowY;       // ارتفاع سطح الظل الحالي
    bool lKeyWasPressed; // حتى تُحسب الضغطة مرة واحدة
    bool nKeyWasPressed;
    bool hKeyWasPressed;

    void setupSun();
    void setLight(GLenum light, bool on);
    void drawShadowSurface(); // سطح أفقي كبير عند ارتفاع الظل
    void setupPointLight(GLenum light, float r, float g, float b);
    void setupSpotlight(GLenum light, float r, float g, float b, float cutoff);

public:
    LightingManager();
    void init();
    void update(float dt, const bool keys[256]);
    void applyLights(); // تُستدعى كل فريم بعد الكاميرا مباشرة

    // الظلال: نرسم المباني بين الدالتين، بعد رسم المشهد كله
    // groundY: ارتفاع السطح الذي يقع عليه الظل (الأرض أو الماء)
    // minY:    ما تحت هذا الارتفاع لا يرمي ظلاً (الطرقات والساحات)
    bool beginShadows(float groundY, float minY); // ترجع false إذا كانت الظلال مطفأة
    void endShadows();
};