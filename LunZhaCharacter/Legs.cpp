// Visual Studio: Windows Desktop project, OpenGL 1.x and GLU
#include <Windows.h>
#include <gl/GL.h>
#include <gl/GLU.h>
#include <cmath>
#include <chrono>
extern int outfitMode;

// FabricPixels.cpp supplies the two embedded images.
extern const int pantsWidth, pantsHeight, ringWidth, ringHeight;
extern const unsigned char pantsPixels[], ringPixels[];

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

    // Skin colour
    glDisable(GL_TEXTURE_2D);
    glColor3f(0.95f, 0.65f, 0.43f);

    drawCylinder(0.40f, 0.28f, 0.28f, 1.30f);
    drawOval(0, 0.30f, 0.30f, 0.42f, 0.30f, 0.75f);

    // Pants customization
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

    // Pants geometry
    drawOval(0, 2.70f, 0, 0.80f, 1.30f, 0.70f);
    drawCylinder(1.45f, 0.48f, 0.60f, 0.55f);

    // Pants decoration
    if (outfitMode == 0)
        glColor3f(0.55f, 0.55f, 0.55f);
    else if (outfitMode == 1)
        glColor3f(0.06f, 0.18f, 0.45f);
    else
        glColor3f(0.08f, 0.08f, 0.10f);

    drawOval(-0.20f, 2.20f, 0.65f,
        0.16f, 0.40f, 0.10f);

    drawOval(0.20f, 2.10f, 0.65f,
        0.18f, 0.35f, 0.10f);

    //ankle ring texture
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, ringTexture);
    glColor3f(1, 1, 1);

    drawCylinder(1.35f, 0.50f, 0.53f, 0.25f);

    glDisable(GL_TEXTURE_2D);

    //fire animation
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

//LRESULT CALLBACK WindowProcedure(HWND window, UINT msg, WPARAM key, LPARAM data)
//{
//    switch (msg)
//    {
//    case WM_SIZE:
//        if (wglGetCurrentContext())
//            resizeView(LOWORD(data), HIWORD(data));
//        return 0;
//    case WM_KEYDOWN:
//        if (key == VK_LEFT)  rotation -= 5.0f;
//        if (key == VK_RIGHT) rotation += 5.0f;
//        if (key == VK_ESCAPE) running = false;
//        return 0;
//    case WM_CLOSE:
//        running = false;
//        return 0;
//    case WM_DESTROY:
//        PostQuitMessage(0);
//        return 0;
//    }
//    return DefWindowProcA(window, msg, key, data);
//}
//
