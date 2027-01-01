#pragma once
// كُتب هذا الملف بمساعدة الذكاء الاصطناعي (Claude) ومصرّح عنه في تقرير المشروع.
#include <cmath>

// خط الشاطئ: منحنى مغلق ناعم (Catmull-Rom) بيمر بنقاط مختارة باليد.
// كلاس بيانات فقط، بيستخدمه الماء والزينة حتى يضلوا متطابقين.
// النقاط نسبةً لنقطة الميناء (41, 18).
class Shoreline {
public:
    enum { CONTROL = 20, STEPS = 6, COUNT = CONTROL * STEPS };

private:
    float px[COUNT], pz[COUNT];   // نقاط المنحنى
    float nx[COUNT], nz[COUNT];   // الاتجاه نحو اليابسة

    static float curve(float a, float b, float c, float d, float t) {
        return 0.5f * (2.0f * b + (c - a) * t + (2.0f * a - 5.0f * b + 4.0f * c - d) * t * t
                       + (3.0f * b - a - 3.0f * c + d) * t * t * t);
    }

public:
    Shoreline() {
        // لتغيير شكل الخليج عدّلي هالأرقام فقط (x ثم z)
        static const float cp[CONTROL][2] = {
            { -17.0f,   1.5f }, { -15.5f,  -6.0f }, { -17.0f, -11.5f }, { -12.5f, -15.0f },
            {  -5.5f, -16.8f }, {   2.0f, -14.8f }, {   9.5f, -17.0f }, {  18.0f, -16.4f },
            {  26.5f, -13.5f }, {  33.0f,  -8.5f }, {  34.5f,  -1.0f }, {  31.5f,   5.0f },
            {  30.5f,  11.5f }, {  25.0f,  13.8f }, {  18.5f,   9.8f }, {  11.0f,   8.8f },
            {   3.0f,   9.9f }, {  -5.0f,   8.3f }, { -12.0f,   9.6f }, { -16.5f,   7.0f }
        };
        for (int i = 0; i < COUNT; i++) {
            int k = i / STEPS;
            float t = (float)(i % STEPS) / STEPS;
            const float* a = cp[(k + CONTROL - 1) % CONTROL];
            const float* b = cp[k];
            const float* c = cp[(k + 1) % CONTROL];
            const float* d = cp[(k + 2) % CONTROL];
            px[i] = curve(a[0], b[0], c[0], d[0], t);
            pz[i] = curve(a[1], b[1], c[1], d[1], t);
        }
        for (int i = 0; i < COUNT; i++) {
            int p = (i + COUNT - 1) % COUNT, n = (i + 1) % COUNT;
            float dx = px[n] - px[p], dz = pz[n] - pz[p];
            float len = sqrtf(dx * dx + dz * dz);
            nx[i] = dz / len;
            nz[i] = -dx / len;
        }
    }

    // نقطة على بعد dist من خط الماء: موجب = على الرمل، سالب = داخل الماء
    float x(int i, float dist) const { i %= COUNT; return px[i] + nx[i] * dist; }
    float z(int i, float dist) const { i %= COUNT; return pz[i] + nz[i] * dist; }
};
