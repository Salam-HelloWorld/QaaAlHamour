#pragma once
#include <windows.h>
#include <gl/GL.h>
#include <gl/GLU.h>
#include <string>
#include <map>

class TextureManager {
private:
    std::map<std::string, GLuint> textures; // تخزين رقم كل إكساء مقابل اسمه

public:
    bool loadBMP(const std::string& name, const std::string& filepath);
    GLuint get(const std::string& name);
    void bind(const std::string& name);
};