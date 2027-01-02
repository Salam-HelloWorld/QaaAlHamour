#include <windows.h>
#include <gl/GL.h>
#include <gl/GLU.h>

#pragma comment(lib, "opengl32.lib")
#pragma comment(lib, "glu32.lib")

// Member 1
#include "TextureManager.h"
#include "CameraCollision.h"
#include "TerrainAndWater.h"
#include "NeighborhoodBuilder.h"

// Member 2
#include "KrustyKrabZone.h"
#include "HarborPortZone.h"
#include "RocketLauncher.h"

// Member 3
#include "JellyfishFieldsZone.h"
#include "MarineActors.h"
#include "LightingManager.h"
#include "AudioManager.h"

HDC hDC = NULL;
HGLRC hRC = NULL;
HWND hWnd = NULL;
bool keys[256];
bool active = true;
// متغيرات استقبال أحداث الماوس من النظام
int mouseX = 0, mouseY = 0;
bool isClicked = false, isRClicked = false;

// Global project objects
TextureManager      texMgr;
CameraCollision     cam;
TerrainAndWater     terrain;
NeighborhoodBuilder neighborhood;

KrustyKrabZone      krustyKrab;
HarborPortZone      harbor;
RocketLauncher      rocket;

JellyfishFieldsZone jellyfishFields;
MarineActors        marineActors;
LightingManager     lighting;
AudioManager        audio;

void ReSizeGLScene(GLsizei width, GLsizei height) {
    if (height == 0) height = 1;
    glViewport(0, 0, width, height);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluPerspective(45.0f, (GLfloat)width / (GLfloat)height, 0.5f, 500.0f);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
}

void InitGL() {
    glShadeModel(GL_SMOOTH);
    glClearColor(0.05f, 0.35f, 0.55f, 1.0f); // Underwater blue background
    glClearDepth(1.0f);
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LEQUAL);
    glHint(GL_PERSPECTIVE_CORRECTION_HINT, GL_NICEST);

    // Initialize all modules
    cam.init();
    terrain.init(texMgr);
    neighborhood.init(texMgr, cam);

    krustyKrab.init(texMgr, cam);
    harbor.init(texMgr, cam);
    rocket.init(texMgr, cam);

    jellyfishFields.init(texMgr, cam);
    marineActors.init(texMgr);
    lighting.init();
    audio.init();
}

// Temporary grid to verify scene before TerrainAndWater is built
void DrawTempGrid() {
    glDisable(GL_TEXTURE_2D);
    glColor3f(0.8f, 0.85f, 0.9f);
    glBegin(GL_LINES);
    for (int i = -50; i <= 50; i += 5) {
        glVertex3f((float)i, 0.0f, -50.0f);
        glVertex3f((float)i, 0.0f,  50.0f);
        glVertex3f(-50.0f, 0.0f, (float)i);
        glVertex3f( 50.0f, 0.0f, (float)i);
    }
    glEnd();
}

void DrawGLScene() {
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glLoadIdentity();

    cam.applyView();
    lighting.applyLights();

   // DrawTempGrid();
terrain.draw(cam.getX(), cam.getY(), cam.getZ());
    neighborhood.draw();
    krustyKrab.draw();
    harbor.draw();
    rocket.draw();
    jellyfishFields.draw();
    marineActors.draw();

    // الظلال (العضو الثالث): رسم ثانٍ للمباني "مكبوسة" على الأرض
    if (lighting.beginShadows(0.12f, 0.30f)) {
        neighborhood.draw();
        krustyKrab.draw();
        rocket.draw();
        jellyfishFields.draw();
        marineActors.draw();
        lighting.endShadows();
    }
    // الميناء لحاله، لأن ظله يقع على سطح الماء
    if (lighting.beginShadows(1.02f, 1.35f)) {
        harbor.draw();
        lighting.endShadows();
    }
}

LRESULT CALLBACK WndProc(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam) {
    switch (uMsg) {
        case WM_CLOSE:
            PostQuitMessage(0);
            return 0;
        case WM_KEYDOWN:
            ///
            if (wParam == 'M' && !keys['M']) {
                audio.toggleMute();
            }
            ///
            keys[wParam] = true;
            return 0;
        case WM_KEYUP:
            keys[wParam] = false;
            return 0;
        case WM_SIZE:
            ReSizeGLScene(LOWORD(lParam), HIWORD(lParam));
            ///
            break;
            ///
			case WM_MOUSEMOVE:
            mouseX = (int)(short)LOWORD(lParam);
            mouseY = (int)(short)HIWORD(lParam);
            isClicked  = (LOWORD(wParam) & MK_LBUTTON) ? true : false;
            isRClicked = (LOWORD(wParam) & MK_RBUTTON) ? true : false;
            return 0;
        case WM_LBUTTONDOWN:
            isClicked = true;
            return 0;
        case WM_LBUTTONUP:
            isClicked = false;
            return 0;
        case WM_RBUTTONDOWN:
            isRClicked = true;
            return 0;
        case WM_RBUTTONUP:
            isRClicked = false;
            return 0;
        case WM_MOUSEWHEEL:
            cam.handleMouseWheel((short)HIWORD(wParam));
            return 0;
			
			return 0;
    }
    return DefWindowProc(hWnd, uMsg, wParam, lParam);
}

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow) {
    WNDCLASS wc = {0};
    wc.style = CS_HREDRAW | CS_VREDRAW | CS_OWNDC;
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInstance;
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.lpszClassName = "QaaAlHamourClass";
    RegisterClass(&wc);

    hWnd = CreateWindowEx(
        WS_EX_APPWINDOW | WS_EX_WINDOWEDGE,
        "QaaAlHamourClass",
        "Qaa Al-Hamour 3D",
        WS_OVERLAPPEDWINDOW,
        100, 100, 1024, 720,
        NULL, NULL, hInstance, NULL
    );

    static PIXELFORMATDESCRIPTOR pfd = {
        sizeof(PIXELFORMATDESCRIPTOR), 1,
        PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER,
        PFD_TYPE_RGBA, 32, 0,0,0,0,0,0,0,0,0,0,0,0,0,
        24, 8, 0, PFD_MAIN_PLANE, 0, 0, 0, 0
    };

    hDC = GetDC(hWnd);
    GLuint pixelFormat = ChoosePixelFormat(hDC, &pfd);
    SetPixelFormat(hDC, pixelFormat, &pfd);
    hRC = wglCreateContext(hDC);
    wglMakeCurrent(hDC, hRC);

    ShowWindow(hWnd, SW_SHOW);
    SetForegroundWindow(hWnd);
    SetFocus(hWnd);
    ReSizeGLScene(1024, 720);
    InitGL();

    DWORD lastTime = GetTickCount();
    MSG msg;
    bool done = false;

    while (!done) {
        if (PeekMessage(&msg, NULL, 0, 0, PM_REMOVE)) {
            if (msg.message == WM_QUIT) done = true;
            else {
                TranslateMessage(&msg);
                DispatchMessage(&msg);
            }
        } else {
            if (keys[VK_ESCAPE]) done = true;

            DWORD currentTime = GetTickCount();
            float dt = (currentTime - lastTime) / 1000.0f;
            if (dt > 0.05f) dt = 0.05f;
            lastTime = currentTime;

            // Update all modules
            cam.update(keys, dt);
			cam.handleMouse(mouseX, mouseY, isClicked, isRClicked);
            neighborhood.update(dt, keys);
            krustyKrab.update(dt, keys);
            harbor.update(dt);
            rocket.update(dt, keys);
            jellyfishFields.update(dt);
            marineActors.update(dt);
            lighting.update(dt, keys);

            ///
           bool launchActive = rocket.isLaunching(); // بدّليها بالمتغير الحقيقي للإطلاق من RocketLauncher إذا متوفر
            audio.update(cam.getX(), cam.getY(), cam.getZ(), launchActive);
            ///

            DrawGLScene();
            SwapBuffers(hDC);
        }
    }

    ///
    audio.shutdown();
    ///
    wglMakeCurrent(NULL, NULL);
    wglDeleteContext(hRC);
    ReleaseDC(hWnd, hDC);
    DestroyWindow(hWnd);
    return (int)msg.wParam;
}