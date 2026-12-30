#include "TextureManager.h"
#include <cstdio>
#include <vector>

bool TextureManager::loadBMP(const std::string& name, const std::string& filepath) {
    FILE* file = fopen(filepath.c_str(), "rb");
    if (!file) {
        return false; // الملف غير موجود
    }

    unsigned char header[54];
    if (fread(header, 1, 54, file) != 54) {
        fclose(file);
        return false;
    }

    // التأكد أن الملف هو صورة BMP صالحة
    if (header[0] != 'B' || header[1] != 'M') {
        fclose(file);
        return false;
    }

    int dataOffset = *(int*)&header[10];
    int width      = *(int*)&header[18];
    int height     = *(int*)&header[22];

    if (width <= 0 || height <= 0) {
        fclose(file);
        return false;
    }

    // في صيغة BMP كل صف بكسلات يكون من مضاعفات 4 بايت
    int rowPadded = (width * 3 + 3) & (~3);
    std::vector<unsigned char> data(rowPadded * height);

    fseek(file, dataOffset, SEEK_SET);
    fread(&data[0], 1, rowPadded * height, file);
    fclose(file);

    // تحويل الألوان من BGR إلى RGB ليفهمها OpenGL
    for (int y = 0; y < height; y++) {
        for (int x = 0; x < width; x++) {
            int i = y * rowPadded + x * 3;
            unsigned char temp = data[i];
            data[i] = data[i + 2];
            data[i + 2] = temp;
        }
    }

    GLuint texID;
    glGenTextures(1, &texID);
    glBindTexture(GL_TEXTURE_2D, texID);

    // تفعيل تكرار الإكساء وتنعيمه
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);

    // رفع الصورة لكرت الشاشة (يدعم أي مقاس تلقائياً)
    gluBuild2DMipmaps(GL_TEXTURE_2D, GL_RGB, width, height, GL_RGB, GL_UNSIGNED_BYTE, &data[0]);

    textures[name] = texID;
    return true;
}

GLuint TextureManager::get(const std::string& name) {
    if (textures.find(name) != textures.end()) {
        return textures[name];
    }
    return 0;
}

void TextureManager::bind(const std::string& name) {
    GLuint id = get(name);
    if (id != 0) {
        glBindTexture(GL_TEXTURE_2D, id);
    }
}