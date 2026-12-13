#include <algorithm>
#include <cstdio>
#include <Windows.h>
#include <gl/GL.h>
#include <gl/GLU.h>
#include <chrono>
#include <cmath>
#include "Torso.h"
#include "Arms.h"
#include "Tyre.h"
#include "RollingAnimation.h"
#include "drawLegs.h"
#include "SpearAnimation.h"
#include "Spear.h"

#pragma comment(lib, "OpenGL32.lib")
#pragma comment(lib, "GLU32.lib")

float rotation = 0.0f;
bool showFire = true;
int outfitMode = 0;
float fireColor[3] = { 1.0f, 0.45f, 0.0f };
extern float fireColor[3];
bool cycleFireColor = false;
int polygonCount = 0;

namespace
{
    constexpr float pi = 3.14159265f;
    constexpr float torsoScale = 0.82f;
    constexpr float rimRadius = 1.96f;
    float rotateX = 18, rotateY = 68;
    float leftShoulder = 0, rightShoulder = 0;
    float leftElbow = 0, rightElbow = 0;
    constexpr float floorY = -4.10f;

    struct Light
    {
        GLfloat position[4];
        GLfloat colour[4];
        float opacity;
        bool enabled;
    };

    struct Scene
    {
        int view = 1;
        float panX = 0, panY = 0, distance = 19, zoom = 1, bank = 0;
        int selected = 0;
        bool shadows = true;
        Light lights[2] = {
            { { -8, 12, 7, 1 },{ 0.95f, 0.79f, 0.59f, 1 }, 0.54f, true },
            { { 3, 14, -6, 1 },{ 0.38f, 0.61f, 0.85f, 1 }, 0.34f, true }
        };
    };

    Scene scene;
    float limit(float value, float low, float high)
    {
        return (std::max)(low, (std::min)(high, value));
    }

    struct Centre { float y, z; };

    Centre ringCentre()
    {
        const float bends[] = { LOWER_BEND, LOWER_BEND + MID_BEND, TOTAL_BEND };
        float y = 0, z = 0;
        for (float angle : bends)
        {
            y += torsoScale * std::cos(angle * pi / 180);
            z += torsoScale * std::sin(angle * pi / 180);
        }
        const float lowerY = -1.75f;
        const float dy = y - lowerY;
        const float lengthSquared = dy * dy + z * z;
        const float offset = std::sqrt(rimRadius * rimRadius / lengthSquared - 0.25f);
        return { (y + lowerY) * 0.5f + offset * z, z * 0.5f - offset * dy };
    }

    const Centre centre = ringCentre();

    void resetPose()
    {
        RollingAnimation::reset();
        SpearAnimation::reset();
        rotation = 0;
        rotateX = 18;
        rotateY = 68;
        outfitMode = 0;
        scene = Scene();
        showFire = true;
        cycleFireColor = false;
        fireColor[0] = 1.0f; fireColor[1] = 0.45f; fireColor[2] = 0.0f;
        leftShoulder = rightShoulder = leftElbow = rightElbow = 0;
    }

    void drawUpperBody()
    {
        float strike = SpearAnimation::getAttackProgress();

        float finalLeftShoulder = RollingAnimation::blend(leftShoulder, 55) - TOTAL_BEND - strike * 95.0f;
        float finalLeftElbow = RollingAnimation::blend(leftElbow, 96) + (strike < 0.0f ? -strike * 35.0f : strike * 45.0f);

        float finalRightShoulder = RollingAnimation::blend(rightShoulder, 55) - TOTAL_BEND + strike * 45.0f;
        float finalRightElbow = RollingAnimation::blend(rightElbow, 96) + std::abs(strike) * 20.0f;

        glPushMatrix();
        glTranslatef(0, SHOULDER_Y, 0);
        glScalef(1, 1 / torsoScale, 1 / torsoScale);
        glTranslatef(0, -SHOULDER_Y, 0);
        //drawLeftArm(RollingAnimation::blend(leftShoulder, 55) - TOTAL_BEND, RollingAnimation::blend(leftElbow, 96));
        drawLeftArm(finalLeftShoulder, finalLeftElbow);
        drawRightArm(finalRightShoulder, finalRightElbow);
        glPopMatrix();
    }

    void drawCharacter(float seconds)
    {
        if (cycleFireColor)
        {
            // 5 colors: Orange -> Red -> Blue -> Green -> Purple
            const float palette[5][3] = {
                { 1.00f, 0.45f, 0.00f }, // 0: Original Orange
                { 1.00f, 0.08f, 0.02f }, // 1: Red
                { 0.15f, 0.65f, 1.00f }, // 2: Blue
                { 0.20f, 1.00f, 0.25f }, // 3: Green
                { 0.80f, 0.20f, 1.00f }  // 4: Purple
            };

            static float cycleProgress = 0.0f;
            const float speed = 0.4f; // Lower = slower transition (0.4 takes ~2.5s per color)
            //cycleProgress += seconds * speed;
            cycleProgress = std::fmod(cycleProgress + seconds * speed, 5.0f);
            if (cycleProgress >= 5.0f) cycleProgress -= 5.0f;

            int current = static_cast<int>(cycleProgress);
            int next = (current + 1) % 5;
            float t = cycleProgress - current; // Fractional blend from 0.0 to 1.0

            for (int c = 0; c < 3; ++c)
            {
                fireColor[c] = palette[current][c] + (palette[next][c] - palette[current][c]) * t;
            }
        }
        SpearAnimation::update(seconds);
        float strike = SpearAnimation::getAttackProgress();

        // Torso winds back on wind-up and twists/leans into the thrust
        float attackLowerBend = LOWER_BEND + strike * 14.0f;
        float attackUpperBend = UPPER_BEND + strike * 8.0f;
        float torsoTwistY = strike * 22.0f;

        glPushMatrix();
        glRotatef(torsoTwistY, 0.0f, 1.0f, 0.0f);
        glScalef(1, torsoScale, torsoScale);
        drawTorso(attackLowerBend, MID_BEND, attackUpperBend, drawUpperBody);
        glPopMatrix();

        glPushMatrix();
        glTranslatef(0, 0.12f, 0);
        glScalef(1, 1.18f, 1);
        glTranslatef(0, -0.12f, 0);
        drawLegs(seconds);
        glPopMatrix();

        glPushMatrix();
        glTranslatef(0, centre.y, centre.z);
        glRotatef(TOTAL_BEND, 1, 0, 0);
        glTranslatef(0, -rimRadius, 0);
        drawTyre();
        glPopMatrix();

        glPushMatrix();
        glTranslatef(-1.90f, -0.35f, 0.35f); // Slightly wider X/Z so the spear clears the torso
        drawSpear();
        glPopMatrix();
        
    }

    void drawModel(float seconds)
    {
        polygonCount = 0;
        RollingAnimation::beginRoll(centre.y, centre.z);
        drawCharacter(seconds);
        RollingAnimation::endRoll(centre.z);
    }

    void floorQuad()
    {
        glBegin(GL_QUADS);
        glVertex3f(-90, floorY, -90);
        glVertex3f(-90, floorY, 90);
        glVertex3f(90, floorY, 90);
        glVertex3f(90, floorY, -90);
        glEnd();
    }

    void drawFloor()
    {
        glPushAttrib(GL_ALL_ATTRIB_BITS);
        glDisable(GL_LIGHTING);
        glDisable(GL_TEXTURE_2D);
        glEnable(GL_STENCIL_TEST);
        glStencilFunc(GL_ALWAYS, 1, 0xff);
        glStencilOp(GL_KEEP, GL_KEEP, GL_REPLACE);
        glColor3f(0.24f, 0.255f, 0.29f);
        floorQuad();

        glDisable(GL_STENCIL_TEST);
        glColor3f(0.29f, 0.305f, 0.34f);
        glBegin(GL_LINES);
        for (int i = -30; i <= 44; i += 2)
        {
            glVertex3f(-30, floorY + 0.005f, float(i));
            glVertex3f(30, floorY + 0.005f, float(i));
            if (i <= 30)
            {
                glVertex3f(float(i), floorY + 0.005f, -30);
                glVertex3f(float(i), floorY + 0.005f, 45);
            }
        }
        glEnd();
        glPopAttrib();
    }

    void setLights()
    {
        const GLfloat ambient[] = { 0.29f, 0.29f, 0.31f, 1 };
        const GLfloat black[] = { 0, 0, 0, 1 };
        glLightModelfv(GL_LIGHT_MODEL_AMBIENT, ambient);
        glEnable(GL_LIGHTING);
        glEnable(GL_NORMALIZE);
        for (int i = 0; i < 2; ++i)
        {
            GLenum id = GL_LIGHT0 + i;
            const Light& light = scene.lights[i];
            if (!light.enabled)
            {
                glDisable(id);
                continue;
            }
            glEnable(id);
            glLightfv(id, GL_POSITION, light.position);
            glLightfv(id, GL_AMBIENT, black);
            glLightfv(id, GL_DIFFUSE, light.colour);
            glLightfv(id, GL_SPECULAR, light.colour);
        }
    }

    void drawShadow(const Light& light, float seconds)
    {
        // planar projection in column-major order: dot(plane, light) * identity - light * plane
        const GLfloat plane[4] = { 0, 1, 0, -floorY };
        const float dot = light.position[1] - floorY;
        GLfloat matrix[16];
        for (int col = 0; col < 4; ++col)
            for (int row = 0; row < 4; ++row)
                matrix[4 * col + row] = (row == col ? dot : 0)
                - light.position[row] * plane[col];

        glPushAttrib(GL_ALL_ATTRIB_BITS);
        glDisable(GL_LIGHTING);
        glDisable(GL_DEPTH_TEST);
        glDepthMask(GL_FALSE);
        glEnable(GL_STENCIL_TEST);

        // mark each floor pixel only once, even where several body parts overlap
        glStencilFunc(GL_EQUAL, 1, 0xff);
        glStencilOp(GL_KEEP, GL_KEEP, GL_INCR);
        glColorMask(GL_FALSE, GL_FALSE, GL_FALSE, GL_FALSE);
        glPushMatrix();
        glMultMatrixf(matrix);
        bool fireEnabled = showFire;
        showFire = false;
        drawModel(seconds);
        showFire = fireEnabled;
        glPopMatrix();

        // shade the silhouette and restore the floor mask for the other light
        glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
        glStencilFunc(GL_EQUAL, 2, 0xff);
        glStencilOp(GL_KEEP, GL_KEEP, GL_DECR);
        glDisable(GL_TEXTURE_2D);
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glColor4f(0.025f, 0.02f, 0.055f, light.opacity);
        floorQuad();
        glPopAttrib();
    }

    void drawView(float seconds, int x, int width, int height, bool perspective)
    {
        glViewport(x, 0, width, height);
        const float aspect = static_cast<float>(width) / height;
        const float halfHeight = (std::max)(6.65f, 9.0f / aspect) / scene.zoom;
        const float halfWidth = halfHeight * aspect;
        glMatrixMode(GL_PROJECTION);
        glLoadIdentity();
        if (perspective)
        {
            double fov = 360.0 / pi * std::atan(halfHeight / 19.0);
            gluPerspective(fov, aspect, 0.5, 120);
        }
        else
            glOrtho(-halfWidth, halfWidth, -halfHeight, halfHeight, 0.5, 120);

        glMatrixMode(GL_MODELVIEW);
        glLoadIdentity();
        glTranslatef(scene.panX, scene.panY, -scene.distance);
        glRotatef(scene.bank, 0, 0, 1);
        glRotatef(rotateX, 1, 0, 0);
        glRotatef(rotateY, 0, 1, 0);
        glTranslatef(0, -RollingAnimation::cameraY(), -RollingAnimation::cameraZ());

        setLights();
        drawFloor();
        if (scene.shadows)
            for (const Light& light : scene.lights)
                if (light.enabled) drawShadow(light, seconds);
        drawModel(seconds);
    }

    void display(float seconds, int width, int height)
    {
        glClearColor(0.085f, 0.095f, 0.125f, 1);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT);
        glEnable(GL_DEPTH_TEST);
        if (scene.view == 3 && width >= 4)
        {
            const int split = width / 2;
            drawView(seconds, 0, split - 1, height, false);
            drawView(seconds, split + 1, width - split - 1, height, true);
        }
        else
            drawView(seconds, 0, width, height, scene.view == 2);
    }
}

static void updateTitle(HWND window)
{
    const char* modes[] = { "Orthographic", "Perspective", "Ortho | Perspective" };
    const Light& light = scene.lights[scene.selected];
    char title[256];
    std::snprintf(title, sizeof(title),
        "LunZha   |   %s   |  Polygons: %d  |    Light %d %s  (%.1f, %.1f, %.1f)   |   Shadows %s   |   F1 / F2 / F3 views",
        modes[scene.view - 1], polygonCount, scene.selected + 1, light.enabled ? "on" : "off",
        light.position[0], light.position[1], light.position[2], scene.shadows ? "on" : "off");
    SetWindowTextA(window, title);
}

LRESULT CALLBACK WindowProcedure(HWND window, UINT message, WPARAM key, LPARAM data)
{
    switch (message)
    {
    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    case WM_KEYDOWN:
    {
        Light& light = scene.lights[scene.selected];
        float* pos = light.position;
        const bool first = !(data & (1L << 30));
        const bool pan = (GetKeyState(VK_SHIFT) & 0x8000) != 0;

        switch (key)
        {
        // ------------------------------------------------- SYSTEM & VIEWS -----------------------------------------------------
        case VK_ESCAPE: PostQuitMessage(0); break;
        case 'R': resetPose(); break;
        case VK_F1: scene.view = 1; break;
        case VK_F2: scene.view = 2; break;
        case VK_F3: scene.view = 3; break;

        // ------------------------------------------------ SPIKE AURA (FIRE) CONTROLS -------------------------------------------
        case VK_F4: if (first) showFire = !showFire; break;
        case VK_F5: //red
            fireColor[0] = 1.0f; fireColor[1] = 0.08f; fireColor[2] = 0.02f;
            break;
        case VK_F6: //blue
            fireColor[0] = 0.15f; fireColor[1] = 0.65f; fireColor[2] = 1.0f;
            break;
        case VK_F7: //green
            fireColor[0] = 0.2f; fireColor[1] = 1.0f; fireColor[2] = 0.25f;
            break;
        case VK_F8: //purple
            fireColor[0] = 0.8f; fireColor[1] = 0.2f; fireColor[2] = 1.0f;
            break;
        case VK_F9: // Toggle smooth rainbow/elemental aura cycle
            if (first) cycleFireColor = !cycleFireColor;
            break;

        // ---------------------------------------------------- ANIMATIONS & ACTIONS ----------------------------------------------
        case VK_SPACE:
            if (first) RollingAnimation::toggleRoll();
            break;
        case 'P':
            if (first) SpearAnimation::triggerAttack();
            break;
        case 'T': rotation -= 5; break;
        case 'G': rotation += 5; break;

        // -------------------------------- CHARACTER LIMBS (Left Hand: Q/A & Z/X | Right Hand: E/D & C/V) -----------------------
        // ---------------- LEFT ARM ----------------
        case 'Q':
            leftShoulder = limit(leftShoulder + 5, -45, 120);
            break;

        case 'A':
            leftShoulder = limit(leftShoulder - 5, -45, 120);
            break;

        case 'Z':
            leftElbow = limit(leftElbow + 5, 0, 135);
            break;

        case 'X':
            leftElbow = limit(leftElbow - 5, 0, 135);
            break;

            // ---------------- RIGHT ARM ----------------
        case 'E':
            rightShoulder = limit(rightShoulder + 5, -45, 120);
            break;

        case 'D':
            rightShoulder = limit(rightShoulder - 5, -45, 120);
            break;

        case 'C':
            rightElbow = limit(rightElbow + 5, 0, 135);
            break;

        case 'V':
            rightElbow = limit(rightElbow - 5, 0, 135);
            break;

        // ---------------------------- CAMERA (Arrows + Shift to Pan, +/- Zoom, PgUp/PgDn Distance, ,/. Bank) --------------------
        case VK_LEFT:
            if (pan) scene.panX -= 0.25f;
            else rotateY -= 5;
            break;
        case VK_RIGHT:
            if (pan) scene.panX += 0.25f;
            else rotateY += 5;
            break;
        case VK_UP:
            if (pan) scene.panY += 0.25f;
            else rotateX = limit(rotateX - 5, 3, 88);
            break;
        case VK_DOWN:
            if (pan) scene.panY -= 0.25f;
            else rotateX = limit(rotateX + 5, 3, 88);
            break;
        case VK_ADD:
        case VK_OEM_PLUS: scene.zoom = limit(scene.zoom * 1.1f, 0.55f, 3); break;
        case VK_SUBTRACT:
        case VK_OEM_MINUS: scene.zoom = limit(scene.zoom / 1.1f, 0.55f, 3); break;
        case VK_PRIOR: scene.distance = limit(scene.distance - 0.5f, 11, 40); break;
        case VK_NEXT: scene.distance = limit(scene.distance + 0.5f, 11, 40); break;
        case VK_OEM_COMMA: scene.bank -= 5; break;  // '<' key (replaces O)
        case VK_OEM_PERIOD: scene.bank += 5; break; // '>' key (replaces Y)

        // ------------------------------- LIGHTING & SHADOWS (1/2 Select, L Toggle, H Shadows, I/K/J/L/U/O Move) ----------------
        case '1': scene.selected = 0; break;
        case '2': scene.selected = 1; break;
        case 'L': if (first) light.enabled = !light.enabled; break;
        case 'H': if (first) scene.shadows = !scene.shadows; break;
        case 'F': pos[0] = limit(pos[0] - 0.5f, -24, 24); break;
        case 'B': pos[0] = limit(pos[0] + 0.5f, -24, 24); break;
        case 'W': pos[1] = limit(pos[1] + 0.5f, 8, 30); break;
        case 'S': pos[1] = limit(pos[1] - 0.5f, 8, 30); break;
        case 'N': pos[2] = limit(pos[2] - 0.5f, -24, 30); break;
        case 'M': pos[2] = limit(pos[2] + 0.5f, -24, 30); break;

            // ------------------------------- CHANGE OUTFIT (3/4/5 Red, blue, dark) ----------------

        case '7':
            outfitMode = 0;
            break;

        case '8':
            outfitMode = 1;
            break;

        case '9':
            outfitMode = 2;
            break;
        }

    }
    return 0;
    }
    return DefWindowProcA(window, message, key, data);
}

int WINAPI WinMain(HINSTANCE instance, HINSTANCE, LPSTR, int show)
{
    WNDCLASSEXA wc = {};
    wc.cbSize = sizeof(wc);
    wc.style = CS_OWNDC | CS_HREDRAW | CS_VREDRAW;
    wc.hInstance = instance;
    wc.lpfnWndProc = WindowProcedure;
    wc.lpszClassName = "LunZhaCharacter";
    if (!RegisterClassExA(&wc)) return 1;
    HWND window = CreateWindowA(wc.lpszClassName,
        "LunZha  |  Space: roll / stop    R: reset    Arrows: view",
        WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT, 1080, 740,
        nullptr, nullptr, instance, nullptr);
    if (!window) return 1;

    HDC dc = GetDC(window);
    PIXELFORMATDESCRIPTOR format = {};
    format.nSize = sizeof(format);
    format.nVersion = 1;
    format.dwFlags = PFD_DOUBLEBUFFER | PFD_SUPPORT_OPENGL | PFD_DRAW_TO_WINDOW;
    format.iPixelType = PFD_TYPE_RGBA;
    format.cColorBits = 32;
    format.cAlphaBits = 8;
    format.cDepthBits = 24;
    format.cStencilBits = 8;
    format.iLayerType = PFD_MAIN_PLANE;
    int index = ChoosePixelFormat(dc, &format);
    if (!index || !SetPixelFormat(dc, index, &format)) return 1;
    HGLRC context = wglCreateContext(dc);
    if (!context || !wglMakeCurrent(dc, context)) return 1;
    GLint stencilBits = 0;
    glGetIntegerv(GL_STENCIL_BITS, &stencilBits);
    if (stencilBits < 2)
    {
        MessageBoxA(window, "The projected shadows need a stencil buffer.", "OpenGL", MB_ICONERROR);
        return 1;
    }
    updateTitle(window);
    initTyreLighting();
    if (!initLegs()) return 1;
    ShowWindow(window, show);

    using Clock = std::chrono::steady_clock;
    const auto start = Clock::now();
    auto last = start;
    MSG msg = {};
    int lastPolygonCount = -1;

    while (msg.message != WM_QUIT)
    {
        while (PeekMessageA(&msg, nullptr, 0, 0, PM_REMOVE))
        {
            if (msg.message == WM_QUIT) break;
            TranslateMessage(&msg);
            DispatchMessageA(&msg);
        }
        if (msg.message == WM_QUIT) break;
        RECT area = {};
        GetClientRect(window, &area);
        if (area.right <= 0 || area.bottom <= 0)
        {
            WaitMessage();
            last = Clock::now();
            continue;
        }
        auto now = Clock::now();
        float dt = std::chrono::duration<float>(now - last).count();
        last = now;
        RollingAnimation::update((std::min)(dt, 0.1f));
        display(std::chrono::duration<float>(now - start).count(), area.right, area.bottom);
        SwapBuffers(dc);

        if (polygonCount != lastPolygonCount)
        {
            updateTitle(window);
            lastPolygonCount = polygonCount;
        }
        Sleep(1);
    }

    freeLegs();
    wglMakeCurrent(nullptr, nullptr);
    wglDeleteContext(context);
    ReleaseDC(window, dc);
    if (IsWindow(window)) DestroyWindow(window);
    UnregisterClassA(wc.lpszClassName, instance);
    return 0;
}
