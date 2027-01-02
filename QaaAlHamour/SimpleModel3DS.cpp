#include "SimpleModel3DS.h"
#include <cstdio>
#include <cstring>
#include <cmath>

// ملف 3ds عبارة عن "قطع" (chunks): رقم القطعة (2 بايت) ثم حجمها (4 بايت) ثم محتواها

SimpleModel3DS::SimpleModel3DS() {
    listId = 0;
    for (int k = 0; k < 3; k++) minP[k] = maxP[k] = 0.0f;
}

unsigned short SimpleModel3DS::u16(size_t p) const {
    return (p + 2 <= data.size()) ? (unsigned short)(data[p] | (data[p + 1] << 8)) : 0;
}

unsigned int SimpleModel3DS::u32(size_t p) const { return u16(p) | ((unsigned int)u16(p + 2) << 16); }

float SimpleModel3DS::f32(size_t p) const {
    unsigned int bits = u32(p);
    float f;
    memcpy(&f, &bits, 4);
    return f;
}

// يقرأ اسماً وينقل p إلى ما بعده
std::string SimpleModel3DS::text(size_t& p, size_t end) const {
    std::string s;
    while (p < end && data[p] != 0) s += (char)data[p++];
    p++;
    return s;
}

// يمشي على القطع واحدة واحدة، ويدخل إلى القطع التي تحوي قطعاً أخرى
void SimpleModel3DS::readChunks(size_t p, size_t end, bool isDiffuse) {
    while (p + 6 <= end) {
        unsigned short id = u16(p);
        size_t size = u32(p + 2);
        if (size < 6 || size > end - p) return; // ملف تالف
        size_t next = p + size;
        size_t q = p + 6;

        switch (id) {
        case 0x4D4D: case 0x3D3D: case 0xAFFF: case 0x4100: // قطع تحوي قطعاً أخرى
            readChunks(q, next, false);
            break;
        case 0xA000:                                        // اسم المادة
            currentMat = text(q, next);
            break;
        case 0xA020:                                        // لون المادة
            readChunks(q, next, true);
            break;
        case 0x0011: case 0x0012:
            if (isDiffuse && q + 3 <= next) {
                Color c = { data[q] / 255.0f, data[q + 1] / 255.0f, data[q + 2] / 255.0f };
                materials[currentMat] = c;
            }
            break;
        case 0x4000:                                        // مجسم جديد
            text(q, next);
            meshes.push_back(Mesh());
            readChunks(q, next, false);
            break;
        case 0x4110:                                        // النقاط
            if (!meshes.empty()) {
                size_t n = u16(q);
                q += 2;
                for (size_t i = 0; i < n && q + 12 <= next; i++, q += 12) {
                    // في 3ds المحور Z للأعلى، وفي OpenGL المحور Y للأعلى
                    meshes.back().verts.push_back( f32(q));
                    meshes.back().verts.push_back( f32(q + 8));
                    meshes.back().verts.push_back(-f32(q + 4));
                }
            }
            break;
        case 0x4120:                                        // المثلثات
            if (!meshes.empty()) {
                size_t n = u16(q);
                q += 2;
                for (size_t i = 0; i < n && q + 8 <= next; i++, q += 8)
                    for (int k = 0; k < 3; k++) meshes.back().faces.push_back(u16(q + k * 2));
                meshes.back().faceMat.resize(meshes.back().faces.size() / 3);
                readChunks(q, next, false);
            }
            break;
        case 0x4130:                                        // أي مثلثات تأخذ أي مادة
            if (!meshes.empty()) {
                std::string mat = text(q, next);
                size_t n = u16(q);
                q += 2;
                for (size_t i = 0; i < n && q + 2 <= next; i++, q += 2) {
                    size_t f = u16(q);
                    if (f < meshes.back().faceMat.size()) meshes.back().faceMat[f] = mat;
                }
            }
            break;
        }
        p = next;
    }
}

// أصغر وأكبر قيمة على كل محور
void SimpleModel3DS::findBounds() {
    for (int k = 0; k < 3; k++) { minP[k] = 1e30f; maxP[k] = -1e30f; }
    for (size_t m = 0; m < meshes.size(); m++)
        for (size_t i = 0; i < meshes[m].verts.size(); i++) {
            float v = meshes[m].verts[i];
            int k = (int)(i % 3);
            if (v < minP[k]) minP[k] = v;
            if (v > maxP[k]) maxP[k] = v;
        }
}

// نجهز الرسم مرة واحدة داخل Display List
void SimpleModel3DS::buildList() {
    listId = glGenLists(1);
    glNewList(listId, GL_COMPILE);
    glBegin(GL_TRIANGLES);
    for (size_t m = 0; m < meshes.size(); m++) {
        const Mesh& me = meshes[m];
        for (size_t f = 0; f + 2 < me.faces.size(); f += 3) {
            size_t a = me.faces[f] * 3, b = me.faces[f + 1] * 3, c = me.faces[f + 2] * 3;
            if (a + 2 >= me.verts.size() || b + 2 >= me.verts.size() || c + 2 >= me.verts.size()) continue;
            const float *A = &me.verts[a], *B = &me.verts[b], *C = &me.verts[c];

            // الـ normal: الضرب المتجهي لضلعين من المثلث
            float ux = B[0] - A[0], uy = B[1] - A[1], uz = B[2] - A[2];
            float vx = C[0] - A[0], vy = C[1] - A[1], vz = C[2] - A[2];
            float nx = uy * vz - uz * vy, ny = uz * vx - ux * vz, nz = ux * vy - uy * vx;
            float len = sqrtf(nx * nx + ny * ny + nz * nz);
            if (len < 1e-9f) continue;

            std::map<std::string, Color>::const_iterator it = materials.find(me.faceMat[f / 3]);
            if (it != materials.end()) glColor3f(it->second.r, it->second.g, it->second.b);
            else                       glColor3f(0.8f, 0.8f, 0.8f);
            glNormal3f(nx / len, ny / len, nz / len);
            glVertex3fv(A);
            glVertex3fv(B);
            glVertex3fv(C);
        }
    }
    glEnd();
    glEndList();
}

bool SimpleModel3DS::load(const char* path) {
    FILE* file = fopen(path, "rb");
    if (file == NULL) return false;
    fseek(file, 0, SEEK_END);
    long size = ftell(file);
    fseek(file, 0, SEEK_SET);
    if (size > 0) {
        data.resize(size);
        data.resize(fread(&data[0], 1, size, file));
    }
    fclose(file);

    readChunks(0, data.size(), false);
    data.clear();
    if (meshes.empty()) return false;
    findBounds();
    buildList();
    return true;
}

void SimpleModel3DS::draw() const {
    if (listId != 0) glCallList(listId);
}

void SimpleModel3DS::drawWithHeight(float height) const {
    float size = maxP[1] - minP[1];
    if (listId == 0 || size <= 0.0f) return;
    float s = height / size;
    glPushMatrix();
    glScalef(s, s, s);
    glTranslatef(-(minP[0] + maxP[0]) * 0.5f, -minP[1], -(minP[2] + maxP[2]) * 0.5f);
    glCallList(listId);
    glPopMatrix();
}