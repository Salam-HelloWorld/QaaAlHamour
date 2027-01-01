#include "CameraCollision.h"
#include <cmath>

static const float PI = 3.14159265f;
static const float DEG2RAD = PI / 180.0f;

void CameraCollision::init() {
    colliders.clear();
    mode = CAM_FREE_ROAM;

    posX = 0.0f;
    posY = 3.0f;
    posZ = 25.0f;
    yaw = -90.0f;   // النظر باتجاه -Z
    pitch = -5.0f;

    orbitAngle = 0.0f;
    orbitRadius = 45.0f;
    orbitHeight = 20.0f;

    playerRadius = 0.8f;

    lastMouseX = 0;
    lastMouseY = 0;
    isDragging = false;
}

void CameraCollision::addCollider(float minX, float minY, float minZ, float maxX, float maxY, float maxZ) {
    AABB box;
    box.minX = minX; box.minY = minY; box.minZ = minZ;
    box.maxX = maxX; box.maxY = maxY; box.maxZ = maxZ;
    colliders.push_back(box);
}

bool CameraCollision::checkCollision(float x, float y, float z) {
    // منع الكاميرا من النزول تحت أرضية قاع البحر (Y = 0)
    if (y < 1.2f) return true;

    for (size_t i = 0; i < colliders.size(); i++) {
        const AABB& b = colliders[i];
        if (x + playerRadius > b.minX && x - playerRadius < b.maxX &&
            y + playerRadius > b.minY && y - playerRadius < b.maxY &&
            z + playerRadius > b.minZ && z - playerRadius < b.maxZ) {
            return true;
        }
    }
    return false;
}

void CameraCollision::handleMouse(int mouseX, int mouseY, bool isClicked, bool isRClicked) {
    if (!isClicked && !isRClicked) {
        isDragging = false;
        return;
    }

    // عند بداية السحب نحفظ نقطة البداية حتى لا تقفز الكاميرا فجأة
    if (!isDragging) {
        lastMouseX = mouseX;
        lastMouseY = mouseY;
        isDragging = true;
        return;
    }

    int dx = mouseX - lastMouseX;
    int dy = mouseY - lastMouseY;
    lastMouseX = mouseX;
    lastMouseY = mouseY;

    if (mode == CAM_FREE_ROAM) {
        // السحب بالزر الأيسر: الالتفات حول المشهد (حساسية أخف)
        if (isClicked) {
            yaw   += dx * 0.14f;
            pitch -= dy * 0.14f;
            if (pitch > 80.0f)  pitch = 80.0f;
            if (pitch < -80.0f) pitch = -80.0f;
        }
        // السحب بالزر الأيمن للأعلى/الأسفل: التقدم والتراجع (أخف)
        if (isRClicked) {
            float radYaw = yaw * DEG2RAD;
            float step = -dy * 0.06f;
            float moveX = cosf(radYaw) * step;
            float moveZ = sinf(radYaw) * step;
            if (!checkCollision(posX + moveX, posY, posZ)) posX += moveX;
            if (!checkCollision(posX, posY, posZ + moveZ)) posZ += moveZ;
        }
    }
    else if (mode == CAM_ORBIT) {
        // السحب بالزر الأيسر: الدوران حول المدينة وتغيير الارتفاع
        if (isClicked) {
            orbitAngle  += dx * 0.20f;
            orbitHeight -= dy * 0.10f;
            if (orbitHeight < 3.0f)  orbitHeight = 3.0f;
            if (orbitHeight > 85.0f) orbitHeight = 85.0f;
        }
        // السحب بالزر الأيمن: تقريب وتبعيد الكاميرا
        if (isRClicked) {
            orbitRadius += dy * 0.16f;
            if (orbitRadius < 10.0f)  orbitRadius = 10.0f;
            if (orbitRadius > 120.0f) orbitRadius = 120.0f;
        }
    }
    else if (mode == CAM_DRIVER) {
        // السحب بالزر الأيسر: توجيه المقود يمين ويسار
        if (isClicked) {
            yaw += dx * 0.14f;
        }
    }
}

void CameraCollision::handleMouseWheel(int delta) {
    float steps = (float)delta / 120.0f; // كل نقرة بعجلة الماوس تساوي 120

    if (mode == CAM_ORBIT) {
        orbitRadius -= steps * 2.2f;
        if (orbitRadius < 10.0f)  orbitRadius = 10.0f;
        if (orbitRadius > 120.0f) orbitRadius = 120.0f;
    } else {
        float radYaw = yaw * DEG2RAD;
        float moveX = cosf(radYaw) * steps * 1.4f;
        float moveZ = sinf(radYaw) * steps * 1.4f;
        if (!checkCollision(posX + moveX, posY, posZ)) posX += moveX;
        if (!checkCollision(posX, posY, posZ + moveZ)) posZ += moveZ;
    }
}

void CameraCollision::update(const bool keys[256], float dt) {
    // التبديل بين أنماط الكاميرا عبر الأرقام 1 و 2 و 3
    if (keys['1']) mode = CAM_FREE_ROAM;
    if (keys['2']) mode = CAM_ORBIT;
    if (keys['3']) {
        mode = CAM_DRIVER;
        posY = 2.0f; // ارتفاع عين السائق الثابت
        pitch = 0.0f;
    }

    float moveSpeed = 8.0f  * dt; // كانت 18.0f
    float rotSpeed  = 42.0f * dt; // كانت 75.0f

    if (mode == CAM_FREE_ROAM) {
        // الالتفات بالأسهم بالإضافة للماوس
        if (keys[VK_LEFT])  yaw -= rotSpeed;
        if (keys[VK_RIGHT]) yaw += rotSpeed;
        if (keys[VK_UP])    pitch += rotSpeed;
        if (keys[VK_DOWN])  pitch -= rotSpeed;

        if (pitch > 80.0f)  pitch = 80.0f;
        if (pitch < -80.0f) pitch = -80.0f;

        float radYaw = yaw * DEG2RAD;
        float forwardX = cosf(radYaw);
        float forwardZ = sinf(radYaw);
        float rightX   = -forwardZ;
        float rightZ   =  forwardX;

        float dx = 0.0f, dy = 0.0f, dz = 0.0f;

        if (keys['W']) { dx += forwardX * moveSpeed; dz += forwardZ * moveSpeed; }
        if (keys['S']) { dx -= forwardX * moveSpeed; dz -= forwardZ * moveSpeed; }
        if (keys['D']) { dx += rightX   * moveSpeed; dz += rightZ   * moveSpeed; }
        if (keys['A']) { dx -= rightX   * moveSpeed; dz -= rightZ   * moveSpeed; }
        if (keys['E']) { dy += moveSpeed; }
        if (keys['Q']) { dy -= moveSpeed; }

        // فحص التصادم لكل محور على حدة للسماح بالانزلاق بنعومة بجانب الجدران
        if (!checkCollision(posX + dx, posY, posZ)) posX += dx;
        if (!checkCollision(posX, posY + dy, posZ)) posY += dy;
        if (!checkCollision(posX, posY, posZ + dz)) posZ += dz;
    }
    else if (mode == CAM_ORBIT) {
        if (keys[VK_LEFT]  || keys['A']) orbitAngle -= 28.0f * dt;
        if (keys[VK_RIGHT] || keys['D']) orbitAngle += 28.0f * dt;
        if (keys['W'] || keys[VK_UP])    orbitRadius -= 12.0f * dt;
        if (keys['S'] || keys[VK_DOWN])  orbitRadius += 12.0f * dt;
        if (keys['E']) orbitHeight += 9.0f * dt;
        if (keys['Q']) orbitHeight -= 9.0f * dt;

        if (orbitRadius < 10.0f)  orbitRadius = 10.0f;
        if (orbitRadius > 120.0f) orbitRadius = 120.0f;
        if (orbitHeight < 3.0f)   orbitHeight = 3.0f;
        if (orbitHeight > 85.0f)  orbitHeight = 85.0f;

        float rad = orbitAngle * DEG2RAD;
        posX = cosf(rad) * orbitRadius;
        posY = orbitHeight;
        posZ = sinf(rad) * orbitRadius;
    }
    else if (mode == CAM_DRIVER) {
        // التوجيه بـ A/D أو الأسهم، والقيادة بـ W/S
        if (keys['A'] || keys[VK_LEFT])  yaw -= rotSpeed;
       if (keys['D'] || keys[VK_RIGHT]) yaw += rotSpeed;

        float radYaw = yaw * DEG2RAD;
        float forwardX = cosf(radYaw);
        float forwardZ = sinf(radYaw);

        float dx = 0.0f, dz = 0.0f;
        if (keys['W'] || keys[VK_UP])   { dx += forwardX * moveSpeed * 1.2f; dz += forwardZ * moveSpeed * 1.2f; }
        if (keys['S'] || keys[VK_DOWN]) { dx -= forwardX * moveSpeed * 0.75f; dz -= forwardZ * moveSpeed * 0.75f; }

        if (!checkCollision(posX + dx, posY, posZ)) posX += dx;
        if (!checkCollision(posX, posY, posZ + dz)) posZ += dz;
    }
}

void CameraCollision::applyView() {
    if (mode == CAM_ORBIT) {
        gluLookAt(posX, posY, posZ,
                  0.0f, 3.0f, 0.0f,
                  0.0f, 1.0f, 0.0f);
    } else {
        float radYaw   = yaw * DEG2RAD;
        float radPitch = pitch * DEG2RAD;

        float dirX = cosf(radPitch) * cosf(radYaw);
        float dirY = sinf(radPitch);
        float dirZ = cosf(radPitch) * sinf(radYaw);

        gluLookAt(posX, posY, posZ,
                  posX + dirX, posY + dirY, posZ + dirZ,
                  0.0f, 1.0f, 0.0f);
    }
}