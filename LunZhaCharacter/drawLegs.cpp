extern bool showFire;
#include <Windows.h>
#include <gl/GL.h>
#include <gl/GLU.h>
#include <cmath>
#include "drawLegs.h"

#include <string>
#include <vector>
#include <algorithm>

extern float rotation;
extern float rollTuck;
extern bool resetKnees;
extern int polygonCount;
extern int outfitMode;

namespace
{
    GLUquadric* quad = nullptr;
    GLuint pantsTexture = 0;
    GLuint cuffTexture = 0;

    HBITMAP readBitmap(const wchar_t* filename)
    {
        const UINT flags = LR_LOADFROMFILE | LR_CREATEDIBSECTION;
        // visual studio normally runs the program from the project folder.
        HBITMAP bitmap = static_cast<HBITMAP>(
            LoadImageW(nullptr, filename, IMAGE_BITMAP, 0, 0, flags));
        if (bitmap)
            return bitmap;

        // also allow the images to travel with a standalone executable.
        wchar_t path[32768];
        DWORD length = GetModuleFileNameW(nullptr, path, 32768);
        if (!length || length >= 32768)
            return nullptr;

        std::wstring fullPath(path, length);
        fullPath.resize(fullPath.find_last_of(L"\\/") + 1);
        fullPath += filename;
        return static_cast<HBITMAP>(
            LoadImageW(nullptr, fullPath.c_str(), IMAGE_BITMAP, 0, 0, flags));
    }

    bool loadBitmapTexture(const wchar_t* filename, GLuint& texture)
    {
        HBITMAP bitmap = readBitmap(filename);
        if (!bitmap)
        {
            std::wstring message = L"Cannot open ";
            message += filename;
            message += L". Place both BMP files beside the .exe or in the project working folder.";
            MessageBoxW(nullptr, message.c_str(), L"LunZha Character", MB_ICONERROR);
            return false;
        }

        DIBSECTION image = {};
        if (GetObjectW(bitmap, sizeof(image), &image) != sizeof(image) ||
            !image.dsBm.bmBits || image.dsBm.bmBitsPixel != 24 ||
            image.dsBmih.biCompression != BI_RGB)
        {
            DeleteObject(bitmap);
            return false;
        }

        // bmp stores bgr pixels. skip each row's padding and make row 0 the bottom.
        const BITMAP& bm = image.dsBm;
        const auto* bits = static_cast<const GLubyte*>(bm.bmBits);
        const int width = bm.bmWidth;
        const int height = bm.bmHeight;
        std::vector<GLubyte> rgb(static_cast<size_t>(width) * height * 3);
        for (int y = 0; y < height; ++y)
        {
            int sourceY = image.dsBmih.biHeight < 0 ? height - 1 - y : y;
            const GLubyte* row = bits + sourceY * bm.bmWidthBytes;
            GLubyte* output = rgb.data() + y * width * 3;
            for (int x = 0; x < width; ++x)
            {
                output[3 * x] = row[3 * x + 2];
                output[3 * x + 1] = row[3 * x + 1];
                output[3 * x + 2] = row[3 * x];
            }
        }
        DeleteObject(bitmap);

        glGenTextures(1, &texture);
        if (!texture)
            return false;
        glBindTexture(GL_TEXTURE_2D, texture);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
        glPushClientAttrib(GL_CLIENT_PIXEL_STORE_BIT);
        glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
        int result = gluBuild2DMipmaps(GL_TEXTURE_2D, GL_RGB, width, height,
            GL_RGB, GL_UNSIGNED_BYTE, rgb.data());
        glPopClientAttrib();
        return result == 0;
    }

    float leftKnee = 0, rightKnee = 0;
    float leftHip = 0, rightHip = 0;
    float previousTime = -1;
    constexpr float kneeY = 1.55f;

    bool keyDown(int key)
    {
        return (GetAsyncKeyState(key) & 0x8000) != 0;
    }

    void updateKnees(float time)
    {
        float dt = time - previousTime;
        previousTime = time;
        if (resetKnees || keyDown('R'))
        {
            leftHip = rightHip = 0;
            resetKnees = false;
            leftKnee = rightKnee = 0;
            return;
        }
        if (rollTuck > 0 || !GetActiveWindow() || dt < 0 || dt > 0.1f)
            return;
        leftHip += (keyDown('3') - keyDown('4')) * 60.0f * dt;
        rightHip += (keyDown('5') - keyDown('6')) * 60.0f * dt;
        leftHip = (std::max)(-35.0f, (std::min)(90.0f, leftHip));
        rightHip = (std::max)(-35.0f, (std::min)(90.0f, rightHip));
        leftKnee += (keyDown('J') - keyDown('K')) * 75.0f * dt;
        rightKnee += (keyDown('U') - keyDown('I')) * 75.0f * dt;
        leftKnee = (std::max)(0.0f, (std::min)(85.0f, leftKnee));
        rightKnee = (std::max)(0.0f, (std::min)(85.0f, rightKnee));
    }

    void drawTrouserSection(float bottom, float top)
    {
        for (int row = 0; row < 12; ++row)
        {
            glBegin(GL_QUAD_STRIP);
            for (int i = 0; i <= 28; ++i)
            {
                float u = i / 28.0f;
                float c = std::cos(6.2831853f * u);
                float s = std::sin(6.2831853f * u);
                for (int edge = 0; edge < 2; ++edge)
                {
                    float y = bottom + (top - bottom) * (row + edge) / 12.0f;
                    float v = (y - 2.1f) / 1.9f;
                    float radius = std::sqrt((std::max)(0.0f, 1.0f - v * v));
                    glNormal3f(radius * c / 0.73f, v / 1.9f, radius * s / 0.62f);
                    glTexCoord2f(u, (v + 1.0f) * 0.5f);
                    glVertex3f(0.73f * radius * c, y, 0.62f * radius * s);
                }
            }
            glEnd();
        }
        polygonCount += 12 * 28;    //336
    }

    void drawOval(float x, float y, float z, float width, float height, float depth)
    {
        glPushMatrix();
        glTranslatef(x, y, z);
        glScalef(width, height, depth);
        glRotatef(-90, 1, 0, 0);
        gluSphere(quad, 1.0, 24, 18);
        polygonCount += 24 * 18;    //432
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
        polygonCount += 24 * 3;     //72
        glPopMatrix();
    }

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
        polygonCount += 4;
    }

    void drawFootFire(float time)
    {
        glDisable(GL_LIGHTING);
        glColor3f(1.0f, 0.42f, 0.03f);
        drawOval(0, 0.23f, 0.30f, 0.47f, 0.17f, 0.80f);

        const float positions[][3] = {
            { 0.00f, 0.25f,  1.01f },
            { -0.23f, 0.27f,  0.87f },
            { 0.23f, 0.27f,  0.87f },
            { -0.38f, 0.27f,  0.53f },
            { 0.38f, 0.27f,  0.53f },
            { -0.39f, 0.27f,  0.12f },
            { 0.39f, 0.27f,  0.12f },
            { -0.24f, 0.25f, -0.23f },
            { 0.24f, 0.25f, -0.23f },
            { 0.00f, 0.25f, -0.39f },
            { -0.16f, 0.49f,  0.59f },
            { 0.16f, 0.49f,  0.59f },
            { 0.00f, 0.49f,  0.78f }
        };

        int i = 0;
        for (const auto& p : positions)
        {
            float wave = std::sin(time * 6.0f + i * 1.3f);
            float height = (p[2] < 0.20f) ? 1.10f : 0.78f;
            drawFlame(p[0], p[1], p[2], 0.18f, height + 0.15f * std::sin(time * 9 + i * 0.8f), wave);
            ++i;
        }
    }

    void drawLeg(float x, float kneeAngle, float time)
    {
        glPushMatrix();
        // pivot at the top of the trousers. twist each leg about its own hip.
        glTranslatef(x, 4.0f, 0);
        glRotatef(x < 0 ? -6.0f : 6.0f, 0, 0, 1);
        // lift the thighs and fold the shins back towards the hips
        glRotatef(rotation * (1.0f - rollTuck), 0, 1, 0);
        float hip = x < 0 ? leftHip : rightHip;
        glRotatef(-hip * (1 - rollTuck) - 100.0f * rollTuck, 1, 0, 0);
        kneeAngle += (152.0f - kneeAngle) * rollTuck;
        glTranslatef(0, -4.0f, 0);

        // Pants colour customization
        if (outfitMode == 0)
        {
            glEnable(GL_TEXTURE_2D);
            glBindTexture(GL_TEXTURE_2D, pantsTexture);
            glColor3f(1, 1, 1);
        }
        else if (outfitMode == 1)
        {
            glDisable(GL_TEXTURE_2D);
            glColor3f(0.12f, 0.35f, 0.85f);
        }
        else
        {
            glDisable(GL_TEXTURE_2D);
            glColor3f(0.15f, 0.15f, 0.18f);
        }
        drawTrouserSection(kneeY, 4.0f);
        drawOval(0, kneeY, 0, 0.69f, 0.58f, 0.58f);

        glTranslatef(0, kneeY, 0);
        glRotatef(kneeAngle, 1, 0, 0);
        glTranslatef(0, -kneeY, 0);
        drawTrouserSection(0.20f, kneeY);
        drawCylinder(0.25f, 0.40f, 0.51f, 0.55f);
        glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, cuffTexture);
        glColor3f(1, 1, 1);

        drawCylinder(0.15f, 0.42f, 0.44f, 0.25f);

        glDisable(GL_TEXTURE_2D);
        glColor3f(0.95f, 0.65f, 0.43f);
        drawCylinder(-0.90f, 0.23f, 0.28f, 1.65f);
        drawOval(0, -1.00f, 0.30f, 0.42f, 0.30f, 0.75f);
        glTranslatef(0, -1.30f, 0);
        glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT);
        if (showFire) drawFootFire(time);
        glPopAttrib();
        glPopMatrix();
    }
}

bool initLegs()
{
    static bool loadFailed = false;
    if (quad)
        return true;
    if (loadFailed)
        return false;
    quad = gluNewQuadric();
    if (!quad)
        return false;
    gluQuadricTexture(quad, GL_TRUE);
    glPushAttrib(GL_TEXTURE_BIT);
    bool loaded = loadBitmapTexture(L"Nezha.bmp", pantsTexture) &&
        loadBitmapTexture(L"GoldCuff.bmp", cuffTexture);
    glPopAttrib();
    if (!loaded)
    {
        loadFailed = true;
        freeLegs();
    }
    return loaded;
}

GLuint getPantsFabricTexture()
{
    return initLegs() ? pantsTexture : 0;
}

void drawLegs(float time)
{
    if (!initLegs())
        return;

    if (time != previousTime)
        updateKnees(time);

    glPushAttrib(GL_ENABLE_BIT |
        GL_CURRENT_BIT |
        GL_TEXTURE_BIT);

    glPushMatrix();

    glTranslatef(0, -2.60f, 0);
    glScalef(0.68f, 0.68f, 0.68f);

    // Hip clothing customization
    if (outfitMode == 0)
    {
        glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, pantsTexture);
        glColor3f(1, 1, 1);
    }
    else if (outfitMode == 1)
    {
        glDisable(GL_TEXTURE_2D);
        glColor3f(0.12f, 0.35f, 0.85f);
    }
    else
    {
        glDisable(GL_TEXTURE_2D);
        glColor3f(0.15f, 0.15f, 0.18f);
    }

    drawOval(0, 3.45f, 0, 1.48f, 0.86f, 0.84f);

    drawLeg(-1.04f, leftKnee, time);
    drawLeg(1.04f, rightKnee, time + 0.40f);

    glPopMatrix();
    glPopAttrib();
}

void freeLegs()
{
    if (pantsTexture) glDeleteTextures(1, &pantsTexture);
    if (cuffTexture) glDeleteTextures(1, &cuffTexture);
    if (quad) gluDeleteQuadric(quad);
    quad = nullptr;
    pantsTexture = cuffTexture = 0;
    previousTime = -1;
}
