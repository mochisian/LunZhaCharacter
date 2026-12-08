#include <Windows.h>
#include <gl/GL.h>
#include <gl/GLU.h>
#include <chrono>
#include <cmath>

#include "Tyre.h"
#include "Torso.h"

namespace
{
    constexpr float PI = 3.14159265f;

    constexpr float OUTER_RADIUS = 2.15f;
    constexpr float RIM_THICKNESS = 0.38f;
    constexpr float RING_WIDTH = 1.60f;

    constexpr float BUN_SIDE_OFFSET = 1.16f;
    constexpr float BUN_HEIGHT = 1.98f;
    constexpr float BUN_RADIUS = 0.53f;

    // Increase this number if you want even larger ring flames.
    constexpr float FIRE_SIZE = 3.0f;

    // Called inside glBegin(GL_TRIANGLES).
    void drawFlameLayer(float angle, float baseRadius, float baseZ,
        float halfWidth, float halfDepth,
        float height, float sway, float sideReach,
        const float baseColour[3],
        const float tipColour[3])
    {
        const float nx = std::cos(angle);
        const float ny = std::sin(angle);
        const float tx = -ny;
        const float ty = nx;

        const float baseX = baseRadius * nx;
        const float baseY = baseRadius * ny;

        const float tipX = baseX + height * nx + sway * tx;
        const float tipY = baseY + height * ny + sway * ty;
        const float tipZ = baseZ + sideReach;

        const float corners[4][3] = {
            { baseX - halfWidth * tx, baseY - halfWidth * ty, baseZ - halfDepth },
            { baseX + halfWidth * tx, baseY + halfWidth * ty, baseZ - halfDepth },
            { baseX + halfWidth * tx, baseY + halfWidth * ty, baseZ + halfDepth },
            { baseX - halfWidth * tx, baseY - halfWidth * ty, baseZ + halfDepth }
        };

        for (int face = 0; face < 4; ++face)
        {
            glColor3fv(baseColour);
            glVertex3fv(corners[face]);
            glVertex3fv(corners[(face + 1) % 4]);

            glColor3fv(tipColour);
            glVertex3f(tipX, tipY, tipZ);
        }
    }

    void drawRingFire()
    {
        using Clock = std::chrono::steady_clock;
        static const auto start = Clock::now();
        const float time =
            std::chrono::duration<float>(Clock::now() - start).count();

        constexpr int flameCount = 32;

        const float orangeBase[] = { 1.00f, 0.57f, 0.025f };
        const float orangeTip[] = { 1.00f, 0.13f, 0.005f };
        const float yellowBase[] = { 1.00f, 1.00f, 0.72f };
        const float yellowTip[] = { 1.00f, 0.78f, 0.06f };

        glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT | GL_LIGHTING_BIT);
        glDisable(GL_LIGHTING);
        glDisable(GL_TEXTURE_2D);
        glDisable(GL_CULL_FACE);
        glShadeModel(GL_SMOOTH);

        glBegin(GL_TRIANGLES);

        for (int i = 0; i < flameCount; ++i)
        {
            const float angle = 2.0f * PI * i / flameCount;
            const float wave = std::sin(time * 5.0f + i * 1.7f);
            const float flicker = std::sin(time * 8.0f + i * 2.3f);

            const float side = (i % 2 == 0) ? -1.0f : 1.0f;
            const float baseZ = side * RING_WIDTH * 0.24f;

            // Tall flames alternate with medium flames around the rim.
            const float baseHeight = (i % 3 == 0) ? 0.94f : 0.65f;
            const float height =
                FIRE_SIZE * (baseHeight + 0.14f * wave + 0.07f * flicker);

            const float sway = FIRE_SIZE * 0.14f * wave;
            const float sideReach =
                side * FIRE_SIZE * (0.29f + 0.11f * flicker);

            // Large orange flame
            drawFlameLayer(
                angle, OUTER_RADIUS - 0.04f, baseZ,
                0.24f, 0.26f,
                height, sway, sideReach,
                orangeBase, orangeTip
            );

            // Short, bright core on the outward-facing side
            drawFlameLayer(
                angle, OUTER_RADIUS - 0.015f, baseZ + side * 0.18f,
                0.15f, 0.14f,
                height * 0.56f, sway * 0.65f, sideReach * 0.80f,
                yellowBase, yellowTip
            );
        }

        glEnd();
        glPopAttrib();
    }
}

static Tyre* g_tyreInstance = nullptr;

Tyre::Tyre()
{
    quad = gluNewQuadric();
}

Tyre::~Tyre()
{
    if (quad)
        gluDeleteQuadric(quad);
}

void Tyre::initLighting()
{
    glEnable(GL_LIGHTING);
    glEnable(GL_LIGHT0);
    glEnable(GL_NORMALIZE);

    const GLfloat ambient[] = { 0.35f, 0.35f, 0.35f, 1.0f };
    const GLfloat diffuse[] = { 0.90f, 0.90f, 0.90f, 1.0f };
    const GLfloat specular[] = { 1.00f, 1.00f, 1.00f, 1.0f };

    glLightfv(GL_LIGHT0, GL_AMBIENT, ambient);
    glLightfv(GL_LIGHT0, GL_DIFFUSE, diffuse);
    glLightfv(GL_LIGHT0, GL_SPECULAR, specular);

    glEnable(GL_COLOR_MATERIAL);
    glColorMaterial(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE);
}

void Tyre::drawRectangle(float r, float g, float b, float w, float h)
{
    glColor3f(r, g, b);
    glNormal3f(0, 0, 1);

    glBegin(GL_QUADS);
    glVertex2f(-w / 2.0f, 0);
    glVertex2f(w / 2.0f, 0);
    glVertex2f(w / 2.0f, -h);
    glVertex2f(-w / 2.0f, -h);
    glEnd();
}

void Tyre::drawHairBun()
{
    glColor3f(0.025f, 0.020f, 0.025f);
    gluSphere(quad, BUN_RADIUS, 24, 20);
}

void Tyre::drawHairBunRibbonBand()
{
    glPushMatrix();
    glColor3f(0.90f, 0.03f, 0.05f);
    glRotatef(-90.0f, 1, 0, 0);
    gluCylinder(quad, 0.46, 0.52, 0.14, 28, 3);
    glPopMatrix();
}

void Tyre::drawCompleteHairBun()
{
    drawHairBun();

    glPushMatrix();
    glTranslatef(0, -0.28f, 0);
    drawHairBunRibbonBand();
    glPopMatrix();

    glPushMatrix();
    glTranslatef(0, -0.17f, -0.49f);

    // Gold ribbon knot
    glPushMatrix();
    glTranslatef(0, 0, -0.04f);
    glScalef(1.0f, 1.0f, 0.45f);
    glColor3f(1.0f, 0.85f, 0.0f);
    gluSphere(quad, 0.12, 18, 16);
    glPopMatrix();

    // Left ribbon tail
    glPushMatrix();
    glTranslatef(-0.06f, 0, 0);
    glRotatef(-14.0f, 0, 0, 1);
    glRotatef(-4.0f, 1, 0, 0);
    drawRectangle(1, 0, 0, 0.13f, 0.70f);
    glPopMatrix();

    // Right ribbon tail
    glPushMatrix();
    glTranslatef(0.06f, 0, 0);
    glRotatef(14.0f, 0, 0, 1);
    glRotatef(-4.0f, 1, 0, 0);
    drawRectangle(1, 0, 0, 0.13f, 0.70f);
    glPopMatrix();

    glPopMatrix();
}

void Tyre::drawShinyRing()
{
    const float innerRadius = OUTER_RADIUS - RIM_THICKNESS;
    const GLfloat goldSpecular[] = { 1.0f, 0.95f, 0.65f, 1.0f };
    const GLfloat matte[] = { 0, 0, 0, 1 };

    glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, goldSpecular);
    glMaterialf(GL_FRONT_AND_BACK, GL_SHININESS, 95.0f);
    glColor3f(0.95f, 0.72f, 0.12f);

    glPushMatrix();
    glTranslatef(0, 0, -RING_WIDTH * 0.5f);

    gluQuadricOrientation(quad, GLU_OUTSIDE);
    gluCylinder(quad, OUTER_RADIUS, OUTER_RADIUS, RING_WIDTH, 64, 1);

    gluQuadricOrientation(quad, GLU_INSIDE);
    gluCylinder(quad, innerRadius, innerRadius, RING_WIDTH, 64, 1);
    gluDisk(quad, innerRadius, OUTER_RADIUS, 64, 1);

    gluQuadricOrientation(quad, GLU_OUTSIDE);
    glTranslatef(0, 0, RING_WIDTH);
    gluDisk(quad, innerRadius, OUTER_RADIUS, 64, 1);

    glPopMatrix();

    glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, matte);
    glMaterialf(GL_FRONT_AND_BACK, GL_SHININESS, 0.0f);
}

void Tyre::draw(bool lineStyle)
{
    if (!quad)
        return;

    gluQuadricDrawStyle(quad, lineStyle ? GLU_LINE : GLU_FILL);
    gluQuadricNormals(quad, GLU_SMOOTH);

    glPushMatrix();
    glTranslatef(0, OUTER_RADIUS - RIM_THICKNESS * 0.5f, 0);
    glRotatef(-TOTAL_BEND, 1, 0, 0);
    glRotatef(90.0f, 0, 1, 0);

    drawShinyRing();
    drawRingFire();

    glPushMatrix();
    glTranslatef(0, BUN_HEIGHT, -BUN_SIDE_OFFSET);
    glRotatef(22.0f, 1, 0, 0);
    drawCompleteHairBun();
    glPopMatrix();

    glPushMatrix();
    glTranslatef(0, BUN_HEIGHT, BUN_SIDE_OFFSET);
    glScalef(1, 1, -1);
    glRotatef(22.0f, 1, 0, 0);
    drawCompleteHairBun();
    glPopMatrix();

    glPopMatrix();
}

void initTyreLighting()
{
    if (!g_tyreInstance)
        g_tyreInstance = new Tyre();

    g_tyreInstance->initLighting();
}

void drawTyre()
{
    if (!g_tyreInstance)
        g_tyreInstance = new Tyre();

    g_tyreInstance->draw(false);
}