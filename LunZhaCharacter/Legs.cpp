// Visual Studio: Windows Desktop project, OpenGL 1.x and GLU
#include <Windows.h>
#include <gl/GL.h>
#include <gl/GLU.h>
#include <cmath>
#include <chrono>
// FabricPixels.cpp supplies the two embedded images.
extern const int pantsWidth, pantsHeight, ringWidth, ringHeight;
extern const unsigned char pantsPixels[], ringPixels[];

#pragma comment(lib, "OpenGL32.lib")
#pragma comment(lib, "Glu32.lib")

const char WINDOW_TITLE[] = "Nezha - Foot Fire";
GLUquadric* quad = nullptr;
GLuint pantsTexture = 0;
GLuint ringTexture = 0;

// Chapter 7: upload RGB pixels once and filter the pattern at smaller sizes.
bool createTexture(GLuint& texture, int width, int height, const GLubyte* pixels)
{
    glGenTextures(1, &texture);
    glBindTexture(GL_TEXTURE_2D, texture);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    return gluBuild2DMipmaps(GL_TEXTURE_2D, GL_RGB, width, height,
        GL_RGB, GL_UNSIGNED_BYTE, pixels) == 0;
}

float rotation = 0.0f;
bool running = true;

void drawOval(float x, float y, float z, float width, float height, float depth)
{
    glPushMatrix();
    glTranslatef(x, y, z);
    glScalef(width, height, depth);
    glRotatef(-90, 1, 0, 0); // Put the texture poles at the top and bottom.
    gluSphere(quad, 1.0, 24, 18);
    glPopMatrix();
}

void drawCylinder(float y, float bottom, float top, float height)
{
    glPushMatrix();
    glTranslatef(0, y, 0);
    glRotatef(-90, 1, 0, 0);
    gluCylinder(quad, bottom, top, height, 24, 1);
    gluDisk(quad, 0, bottom, 24, 1);
    glTranslatef(0, 0, height);
    gluDisk(quad, 0, top, 24, 1);
    glPopMatrix();
}

// One flame is a small pyramid. All four triangles share a moving tip.
void drawFlame(float x, float y, float z, float width, float height, float wave)
{
    const float corners[4][2] = {
        { -width, -width },{ width, -width },
        { width, width },{ -width, width }
    };

    glBegin(GL_TRIANGLES);
    for (int side = 0; side < 4; ++side)
    {
        int next = (side + 1) % 4;
        glColor3f(1.0f, 0.80f, 0.08f);
        glVertex3f(x + corners[side][0], y, z + corners[side][1]);
        glVertex3f(x + corners[next][0], y, z + corners[next][1]);
        glColor3f(1.0f, 0.16f, 0.01f);
        glVertex3f(x + 0.09f * wave, y + height + 0.10f * wave, z);
    }
    glEnd();
}

void drawFootFire(float time)
{
    // X goes across the foot, positive Z points towards the toes.
    // This thin orange oval joins the flames around the lower foot.
    glColor3f(1.0f, 0.42f, 0.03f);
    drawOval(0, 0.23f, 0.30f, 0.47f, 0.17f, 0.80f);

    const float positions[][3] = {
        // X, Y, Z
        { 0.00f, 0.25f,  1.01f },  // toes
        { -0.23f, 0.27f,  0.87f },
        { 0.23f, 0.27f,  0.87f },
        { -0.38f, 0.27f,  0.53f },  // sides
        { 0.38f, 0.27f,  0.53f },
        { -0.39f, 0.27f,  0.12f },
        { 0.39f, 0.27f,  0.12f },
        { -0.24f, 0.25f, -0.23f },  // heel
        { 0.24f, 0.25f, -0.23f },
        { 0.00f, 0.25f, -0.39f },
        { -0.16f, 0.49f,  0.59f },  // top of the foot
        { 0.16f, 0.49f,  0.59f },
        { 0.00f, 0.49f,  0.78f }
    };

    int i = 0;
    for (const auto& p : positions)
    {
        float wave = std::sin(time * 5.0f + i);
        float height = (p[2] < 0.20f) ? 0.85f : 0.52f;
        drawFlame(p[0], p[1], p[2], 0.13f, height, wave);
        ++i;
    }
}

void drawLeg(float x, float time)
{
    glPushMatrix();
    glTranslatef(x, 0, 0);

    glColor3f(0.95f, 0.65f, 0.43f); // Skin
    drawCylinder(0.40f, 0.28f, 0.28f, 1.30f);
    drawOval(0, 0.30f, 0.30f, 0.42f, 0.30f, 0.75f);

    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, pantsTexture);
    glColor3f(1, 1, 1); // Show the original fabric colours.
    drawOval(0, 2.70f, 0, 0.80f, 1.30f, 0.70f);
    drawCylinder(1.45f, 0.48f, 0.60f, 0.55f);

    glColor3f(0.55f, 0.55f, 0.55f); // Darken the same fabric on the ovals.
    drawOval(-0.20f, 2.20f, 0.65f, 0.16f, 0.40f, 0.10f);
    drawOval(0.20f, 2.10f, 0.65f, 0.18f, 0.35f, 0.10f);
    glBindTexture(GL_TEXTURE_2D, ringTexture);
    glColor3f(1, 1, 1);
    drawCylinder(1.35f, 0.50f, 0.53f, 0.25f); // Fit over the flared cuff.
    glDisable(GL_TEXTURE_2D);

    drawFootFire(time);
    glPopMatrix();
}

void resizeView(int width, int height)
{
    if (width <= 0 || height <= 0) return;
    glViewport(0, 0, width, height);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluPerspective(36.0, static_cast<double>(width) / height, 1.0, 100.0);
    glMatrixMode(GL_MODELVIEW);
}

void display(float time)
{
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glLoadIdentity();
    glTranslatef(0, -2.0f, -9.0f);
    glRotatef(15.0f, 1, 0, 0);
    glRotatef(rotation, 0, 1, 0);

    drawLeg(-0.90f, time);
    drawLeg(0.90f, time + 0.4f);
}

LRESULT CALLBACK WindowProcedure(HWND window, UINT msg, WPARAM key, LPARAM data)
{
    switch (msg)
    {
    case WM_SIZE:
        if (wglGetCurrentContext())
            resizeView(LOWORD(data), HIWORD(data));
        return 0;
    case WM_KEYDOWN:
        if (key == VK_LEFT)  rotation -= 5.0f;
        if (key == VK_RIGHT) rotation += 5.0f;
        if (key == VK_ESCAPE) running = false;
        return 0;
    case WM_CLOSE:
        running = false;
        return 0;
    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcA(window, msg, key, data);
}

bool setPixelFormat(HDC dc)
{
    PIXELFORMATDESCRIPTOR pfd = {};
    pfd.nSize = sizeof(pfd);
    pfd.nVersion = 1;
    pfd.dwFlags = PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER;
    pfd.iPixelType = PFD_TYPE_RGBA;
    pfd.cColorBits = 32;
    pfd.cDepthBits = 24;
    pfd.iLayerType = PFD_MAIN_PLANE;
    int format = ChoosePixelFormat(dc, &pfd);
    return format && SetPixelFormat(dc, format, &pfd);
}

int WINAPI WinMain(HINSTANCE instance, HINSTANCE, LPSTR, int show)
{
    WNDCLASSA wc = {};
    wc.style = CS_OWNDC;
    wc.lpfnWndProc = WindowProcedure;
    wc.hInstance = instance;
    wc.lpszClassName = WINDOW_TITLE;
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    if (!RegisterClassA(&wc)) return 1;

    HWND window = CreateWindowA(WINDOW_TITLE, WINDOW_TITLE, WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT, 800, 600, nullptr, nullptr, instance, nullptr);
    if (!window) return 1;

    HDC dc = GetDC(window);
    HGLRC context = nullptr;
    if (dc && setPixelFormat(dc))
        context = wglCreateContext(dc);
    if (context && wglMakeCurrent(dc, context))
        quad = gluNewQuadric();

    int result = 0;
    if (quad && createTexture(pantsTexture, pantsWidth, pantsHeight, pantsPixels)
        && createTexture(ringTexture, ringWidth, ringHeight, ringPixels))
    {
        gluQuadricTexture(quad, GL_TRUE); // GLU generates texture coordinates.
        glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);
        glEnable(GL_DEPTH_TEST);
        glShadeModel(GL_SMOOTH);
        glClearColor(0.85f, 0.85f, 0.85f, 1.0f);

        RECT rect = {};
        GetClientRect(window, &rect);
        resizeView(rect.right, rect.bottom);
        ShowWindow(window, show);

        using Clock = std::chrono::steady_clock;
        auto start = Clock::now();
        MSG msg = {};
        while (running)
        {
            while (PeekMessageA(&msg, nullptr, 0, 0, PM_REMOVE))
            {
                if (msg.message == WM_QUIT) running = false;
                TranslateMessage(&msg);
                DispatchMessageA(&msg);
            }
            if (!running) break;
            if (IsIconic(window))
            {
                WaitMessage();
                continue;
            }
            float time = std::chrono::duration<float>(Clock::now() - start).count();
            display(time);
            SwapBuffers(dc);
            Sleep(10);
        }

    }
    else
    {
        MessageBoxA(window, "Could not initialize OpenGL or the fabric textures.", WINDOW_TITLE, MB_OK);
        result = 1;
    }

    if (pantsTexture) glDeleteTextures(1, &pantsTexture);
    if (ringTexture) glDeleteTextures(1, &ringTexture);
    if (quad) gluDeleteQuadric(quad);
    wglMakeCurrent(nullptr, nullptr);
    if (context) wglDeleteContext(context);
    if (dc) ReleaseDC(window, dc);
    DestroyWindow(window);
    UnregisterClassA(WINDOW_TITLE, instance);
    return result;
}
