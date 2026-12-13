#include "Fire.h"
#include <cmath>
#include <chrono>
extern int polygonCount;

// draw one flame using four triangles with a shared moving tip
static void drawFlame(float x, float y, float z,
    float width, float height, float wave)
{
    const float corners[4][2] = {
        { -width, -width },
        { width, -width },
        { width,  width },
        { -width,  width }
    };

    glBegin(GL_TRIANGLES);

    for (int i = 0; i < 4; ++i)
    {
        int next = (i + 1) % 4;

        // bright yellow-white base
        glColor3f(1.0f, 1.0f, 0.72f);
        glVertex3f(x + corners[i][0], y, z + corners[i][1]);
        glVertex3f(x + corners[next][0], y, z + corners[next][1]);

        // orange tip sways and changes height
        glColor3f(1.0f, 0.48f, 0.04f);
        glVertex3f(x + 0.09f * wave,
            y + height + 0.10f * wave,
            z);
    }

    glEnd();
    polygonCount += 4;
}

void drawFootFire(GLUquadric* quad, float time)
{
    // orange base around the foot
    glColor3f(1.0f, 0.68f, 0.09f);

    glPushMatrix();
    glTranslatef(0.0f, 0.23f, 0.30f);
    glScalef(0.47f, 0.17f, 0.80f);
    glRotatef(-90.0f, 1, 0, 0);
    gluSphere(quad, 1.0, 24, 18);
    polygonCount += 24 * 18;        //432
    glPopMatrix();

    // flame positions on the toes, sides, heel and top of the foot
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

    for (const auto& position : positions)
    {
        float wave = std::sin(time * 5.0f + i);

        // taller flames near the heel, shorter flames over the toes
        float height = (position[2] < 0.20f) ? 1.16f : 0.78f;

        drawFlame(position[0], position[1], position[2],
            0.19f, height, wave);

        ++i;
    }
}

void drawWristFire(float side)
{
    using Clock = std::chrono::steady_clock;
    static const auto start = Clock::now();

    float time = std::chrono::duration<float>(
        Clock::now() - start
    ).count();

    glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT | GL_LIGHTING_BIT);

    glDisable(GL_TEXTURE_2D);
    glDisable(GL_LIGHTING);
    glShadeModel(GL_SMOOTH);

    // eight flames spaced evenly around the red cuff
    const int flameCount = 8;

    for (int i = 0; i < flameCount; ++i)
    {
        float angle = i * (360.0f / flameCount);
        float wave = std::sin(6.0f * time + i * 1.7f + side);
        float height = 0.48f + 0.09f * std::cos(3.0f * time + i);

        glPushMatrix();

        glRotatef(angle, 0, 1, 0);
        glTranslatef(0.255f, -0.17f, 0.0f);
        glRotatef(-18.0f, 0, 0, 1);  // tilt away from the forearm

        drawFlame(0.0f, 0.0f, 0.0f, 0.08f, height, wave);

        glPopMatrix();
    }

    glPopAttrib();
}