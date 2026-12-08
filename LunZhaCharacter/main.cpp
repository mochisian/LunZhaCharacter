#include <Windows.h>
#include <gl/GL.h>
#include <gl/GLU.h>
#include <chrono>
#include <cmath>

#include "Torso.h"
#include "Arms.h"
#include "Tyre.h"
#include "Spear.h"
#include "drawLegs.h"

#pragma comment(lib, "OpenGL32.lib")
#pragma comment(lib, "GLU32.lib")

#define WINDOW_TITLE "LunZha Character"

constexpr float PI = 3.14159265f;
constexpr float START_ROTATE_Y = 90.0f;
constexpr float TORSO_SCALE = 0.82f;
constexpr float LEG_LENGTH_SCALE = 1.18f;
constexpr float HIP_Y = 0.12f;

// These dimensions match the gold ring in Tyre.cpp.
constexpr float RING_MIDDLE_RADIUS = 2.15f - 0.38f * 0.5f;
constexpr float LOWER_RING_Y = -1.75f;
constexpr float LOWER_RING_Z = 0.0f;

float rotateX = 0.0f;
float rotateY = START_ROTATE_Y;
float leftShoulder = 0.0f;
float rightShoulder = 0.0f;
float leftElbow = 0.0f;
float rightElbow = 0.0f;

float rotation = 0.0f;
bool running = true;

LRESULT WINAPI WindowProcedure(HWND hWnd, UINT msg,
    WPARAM wParam, LPARAM lParam)
{
    switch (msg)
    {
    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;

    case WM_KEYDOWN:
        switch (wParam)
        {
        case VK_ESCAPE:
            PostQuitMessage(0);
            break;

        case VK_LEFT:  rotateY -= 5.0f; break;
        case VK_RIGHT: rotateY += 5.0f; break;
        case VK_UP:    rotateX -= 5.0f; break;
        case VK_DOWN:  rotateX += 5.0f; break;

        case 'Q': leftShoulder += 5.0f; break;
        case 'A': leftShoulder -= 5.0f; break;
        case 'E': rightShoulder += 5.0f; break;
        case 'D': rightShoulder -= 5.0f; break;

        case 'Z': leftElbow += 5.0f; break;
        case 'X': leftElbow -= 5.0f; break;
        case 'C': rightElbow += 5.0f; break;
        case 'V': rightElbow -= 5.0f; break;

        case 'T': rotation -= 5.0f; break;
        case 'G': rotation += 5.0f; break;

        case 'B':
        case 'Y':
            running = false;
            break;

        case 'R':
            rotateX = 0.0f;
            rotateY = START_ROTATE_Y;
            leftShoulder = rightShoulder = 0.0f;
            leftElbow = rightElbow = 0.0f;
            break;
        }
        return 0;
    }

    return DefWindowProcA(hWnd, msg, wParam, lParam);
}

bool initPixelFormat(HDC hdc)
{
    PIXELFORMATDESCRIPTOR pfd = {};
    pfd.nSize = sizeof(pfd);
    pfd.nVersion = 1;
    pfd.dwFlags = PFD_DOUBLEBUFFER | PFD_SUPPORT_OPENGL | PFD_DRAW_TO_WINDOW;
    pfd.iPixelType = PFD_TYPE_RGBA;
    pfd.cColorBits = 32;
    pfd.cAlphaBits = 8;
    pfd.cDepthBits = 24;
    pfd.iLayerType = PFD_MAIN_PLANE;

    int format = ChoosePixelFormat(hdc, &pfd);
    return format != 0 && SetPixelFormat(hdc, format, &pfd);
}

void drawUpperBody()
{
    glPushMatrix();
    glTranslatef(0, SHOULDER_Y, 0);
    glScalef(1.0f, 1.0f / TORSO_SCALE, 1.0f / TORSO_SCALE);
    glTranslatef(0, -SHOULDER_Y, 0);

    drawLeftArm(leftShoulder - TOTAL_BEND, leftElbow);
    drawRightArm(rightShoulder - TOTAL_BEND, rightElbow);

    glPopMatrix();
}

void drawNeckAndCrotchRing()
{
    const float sectionAngles[] = {
        LOWER_BEND,
        LOWER_BEND + MID_BEND,
        TOTAL_BEND
    };

    float neckY = 0.0f;
    float neckZ = 0.0f;

    for (float degrees : sectionAngles)
    {
        float radians = degrees * PI / 180.0f;
        neckY += TORSO_SCALE * std::cos(radians);
        neckZ += TORSO_SCALE * std::sin(radians);
    }

    // Fit the rim through the neckline and the space between the thighs.
    float deltaY = neckY - LOWER_RING_Y;
    float deltaZ = neckZ - LOWER_RING_Z;
    float distance = std::sqrt(deltaY * deltaY + deltaZ * deltaZ);
    float halfDistance = distance * 0.5f;

    if (distance <= 0.0f || halfDistance > RING_MIDDLE_RADIUS)
        return;

    float offset = std::sqrt(
        RING_MIDDLE_RADIUS * RING_MIDDLE_RADIUS -
        halfDistance * halfDistance
    );

    float centreY = (neckY + LOWER_RING_Y) * 0.5f
        + offset * deltaZ / distance;
    float centreZ = (neckZ + LOWER_RING_Z) * 0.5f
        - offset * deltaY / distance;

    glPushMatrix();
    glTranslatef(0, centreY, centreZ);
    glRotatef(TOTAL_BEND, 1, 0, 0);
    glTranslatef(0, -RING_MIDDLE_RADIUS, 0);
    drawTyre();
    glPopMatrix();
}

void display()
{
    using Clock = std::chrono::steady_clock;
    static const auto start = Clock::now();
    const float fireTime =
        std::chrono::duration<float>(Clock::now() - start).count();

    glClearColor(0.15f, 0.15f, 0.15f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glEnable(GL_DEPTH_TEST);

    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(-6.8, 6.8, -5.1, 5.1, -20.0, 20.0);

    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    glRotatef(rotateX, 1, 0, 0);
    glRotatef(rotateY, 0, 1, 0);
    glTranslatef(0, -0.15f, -1.4f);

    glPushMatrix();
    glScalef(1.0f, TORSO_SCALE, TORSO_SCALE);
    drawTorso(LOWER_BEND, MID_BEND, UPPER_BEND, drawUpperBody);
    glPopMatrix();

    glPushMatrix();
    glTranslatef(0, HIP_Y, 0);
    glScalef(1.0f, LEG_LENGTH_SCALE, 1.0f);
    glTranslatef(0, -HIP_Y, 0);
    drawLegs(fireTime);
    glPopMatrix();

    drawNeckAndCrotchRing();

    glPushMatrix();
    glTranslatef(-2.6f, 0.2f, 1.2f);
    drawSpear();
    glPopMatrix();
}

int WINAPI WinMain(HINSTANCE hInst, HINSTANCE, LPSTR, int nCmdShow)
{
    WNDCLASSEXA wc = {};
    wc.cbSize = sizeof(wc);
    wc.hInstance = hInst;
    wc.lpfnWndProc = WindowProcedure;
    wc.lpszClassName = WINDOW_TITLE;
    wc.style = CS_HREDRAW | CS_VREDRAW | CS_OWNDC;

    if (!RegisterClassExA(&wc))
        return 1;

    HWND hWnd = CreateWindowA(
        WINDOW_TITLE, WINDOW_TITLE, WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT, 800, 600,
        nullptr, nullptr, hInst, nullptr
    );

    if (!hWnd)
        return 1;

    HDC hdc = GetDC(hWnd);
    if (!initPixelFormat(hdc))
        return 1;

    HGLRC hglrc = wglCreateContext(hdc);
    if (!hglrc || !wglMakeCurrent(hdc, hglrc))
        return 1;

    initTyreLighting();
    ShowWindow(hWnd, nCmdShow);

    MSG msg = {};

    while (true)
    {
        if (PeekMessage(&msg, nullptr, 0, 0, PM_REMOVE))
        {
            if (msg.message == WM_QUIT)
                break;

            TranslateMessage(&msg);
            DispatchMessage(&msg);
        }

        display();
        SwapBuffers(hdc);
    }

    wglMakeCurrent(nullptr, nullptr);
    wglDeleteContext(hglrc);
    ReleaseDC(hWnd, hdc);

    if (IsWindow(hWnd))
        DestroyWindow(hWnd);

    UnregisterClassA(WINDOW_TITLE, hInst);
    return 0;
}