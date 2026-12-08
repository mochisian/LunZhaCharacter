#include <Windows.h>
#include <gl/GL.h>
#include <gl/GLU.h>
#include <cmath>
#include "drawLegs.h"

// FabricPixels.cpp supplies the two embedded images.
extern const int pantsWidth, pantsHeight, ringWidth, ringHeight;
extern const unsigned char pantsPixels[], ringPixels[];

// Keep extern OUTSIDE the anonymous namespace so it matches main.cpp
extern float rotation;
extern bool running;

namespace {
    GLUquadric* quad = nullptr;
    GLuint pantsTexture = 0;
    GLuint ringTexture = 0;

    bool createTexture(GLuint& texture, int width, int height, const GLubyte* pixels)
    {
        glGenTextures(1, &texture);
        glBindTexture(GL_TEXTURE_2D, texture);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
        return gluBuild2DMipmaps(GL_TEXTURE_2D, GL_RGB, width, height,
            GL_RGB, GL_UNSIGNED_BYTE, pixels) == 0;
    }

    void drawOval(float x, float y, float z, float width, float height, float depth)
    {
        glPushMatrix();
        glTranslatef(x, y, z);
        glScalef(width, height, depth);
        glRotatef(-90, 1, 0, 0);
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

        glColor3f(0.95f, 0.65f, 0.43f);
        drawCylinder(0.40f, 0.28f, 0.28f, 1.30f);
        drawOval(0, 0.30f, 0.30f, 0.42f, 0.30f, 0.75f);

        glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, pantsTexture);
        glColor3f(1, 1, 1);
        drawOval(0, 2.70f, 0, 0.80f, 1.30f, 0.70f);
        drawCylinder(1.45f, 0.48f, 0.60f, 0.55f);

        glColor3f(0.55f, 0.55f, 0.55f);
        drawOval(-0.20f, 2.20f, 0.65f, 0.16f, 0.40f, 0.10f);
        drawOval(0.20f, 2.10f, 0.65f, 0.18f, 0.35f, 0.10f);
        glBindTexture(GL_TEXTURE_2D, ringTexture);
        glColor3f(1, 1, 1);
        drawCylinder(1.35f, 0.50f, 0.53f, 0.25f);
        glDisable(GL_TEXTURE_2D);

        drawFootFire(time);
        glPopMatrix();
    }
} 

void drawLegs(float time)
{
    if (!quad)
    {
        quad = gluNewQuadric();
        gluQuadricTexture(quad, GL_TRUE);
        createTexture(pantsTexture, pantsWidth, pantsHeight, pantsPixels);
        createTexture(ringTexture, ringWidth, ringHeight, ringPixels);
    }

    glPushMatrix();

    // 1. Move legs DOWN so the top of the pants (Y ~ 3.8) meets the hips (Y ~ 0)
    // Adjust the -2.6f up/down if there is a gap or overlap at the waist
    glTranslatef(0.0f, -2.6f, 0.0f);

    // 2. Scale down slightly so the leg width/length matches the torso & arms
    glScalef(0.68f, 0.68f, 0.68f);

    glRotatef(rotation, 0, 1, 0);

    // 3. Bring legs closer together (from ±0.90f to ±0.58f) so they sit under the hips
    drawLeg(-0.58f, time);
    drawLeg(0.58f, time + 0.4f);

    glPopMatrix();
}