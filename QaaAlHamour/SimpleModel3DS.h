#pragma once
#include <windows.h>
#include <gl/GL.h>
#include <map>
#include <string>
#include <vector>

// كلاس لقراءة ورسم موديل من ملف .3ds
class SimpleModel3DS {
private:
    struct Color { float r, g, b; };
    struct Mesh {
        std::vector<float> verts;            // x, y, z لكل نقطة
        std::vector<unsigned short> faces;   // 3 أرقام نقاط لكل مثلث
        std::vector<std::string> faceMat;    // اسم مادة كل مثلث
    };

    std::vector<unsigned char> data;         // محتوى الملف
    std::map<std::string, Color> materials;  // لون كل مادة
    std::vector<Mesh> meshes;
    std::string currentMat;
    GLuint listId;                           // Display List
    float minP[3], maxP[3];                  // حدود الموديل، لمعرفة حجمه الأصلي

    SimpleModel3DS(const SimpleModel3DS&);   // النسخ ممنوع
    SimpleModel3DS& operator=(const SimpleModel3DS&);

    // قراءة رقم أو اسم من مكان معين في الملف
    unsigned short u16(size_t p) const;
    unsigned int   u32(size_t p) const;
    float          f32(size_t p) const;
    std::string    text(size_t& p, size_t end) const;

    void readChunks(size_t p, size_t end, bool isDiffuse);
    void findBounds();
    void buildList();

public:
    SimpleModel3DS();
    bool load(const char* path);             // مرة واحدة في init، ترجع false إذا لم يوجد الملف
    void draw() const;                       // بالحجم الأصلي
    void drawWithHeight(float height) const; // بالارتفاع المطلوب، وقاعدته على الأرض
};