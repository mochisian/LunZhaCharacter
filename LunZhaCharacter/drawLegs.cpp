#include <Windows.h>
#include <gl/GL.h>
#include <gl/GLU.h>
#include <cmath>
#include "drawLegs.h"

// Original embedded textures from FabricPixels.cpp
extern const int pantsWidth, pantsHeight, ringWidth, ringHeight;
extern const unsigned char pantsPixels[], ringPixels[];

// Hip rotation from main.cpp
extern float rotation;

namespace
{
    constexpr float PI = 3.14159265f;
    constexpr float KNEE_Y = 1.55f;
    constexpr float MAX_KNEE_BEND = 85.0f;
    constexpr float KNEE_SPEED = 75.0f;

    GLUquadric* quad = nullptr;
    GLuint pantsTexture = 0;
    GLuint cuffTexture = 0;

    float leftKnee = 0.0f;
    float rightKnee = 0.0f;
    float previousTime = -1.0f;

    bool createTexture(GLuint& texture, int width, int height,
        const unsigned char* pixels)
    {
        glGenTextures(1, &texture);
        if (!texture)
            return false;

        glBindTexture(GL_TEXTURE_2D, texture);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER,
            GL_LINEAR_MIPMAP_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);

        return gluBuild2DMipmaps(
            GL_TEXTURE_2D, GL_RGB, width, height,
            GL_RGB, GL_UNSIGNED_BYTE, pixels
        ) == 0;
    }

    void useTexture(GLuint texture)
    {
        glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, texture);
        glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);
        glColor3f(1, 1, 1);
    }

    bool keyDown(int key)
    {
        return (GetAsyncKeyState(key) & 0x8000) != 0;
    }

    void moveKnee(float& angle, int bendKey, int straightenKey, float dt)
    {
        int direction = static_cast<int>(keyDown(bendKey))
            - static_cast<int>(keyDown(straightenKey));

        angle += direction * KNEE_SPEED * dt;

        if (angle < 0.0f)
            angle = 0.0f;
        if (angle > MAX_KNEE_BEND)
            angle = MAX_KNEE_BEND;
    }

    void updateKnees(float time)
    {
        float dt = previousTime < 0.0f ? 0.0f : time - previousTime;
        previousTime = time;

        // Avoid a jump after pausing in the debugger or moving the window.
        if (dt < 0.0f || dt > 0.1f)
            dt = 0.0f;

        if (!GetActiveWindow())
            return;

        if (keyDown('R'))
        {
            leftKnee = 0.0f;
            rightKnee = 0.0f;
            return;
        }

        moveKnee(leftKnee, 'J', 'K', dt);
        moveKnee(rightKnee, 'U', 'I', dt);
    }

    void drawOval(float x, float y, float z,
        float width, float height, float depth)
    {
        glPushMatrix();
        glTranslatef(x, y, z);
        glScalef(width, height, depth);
        glRotatef(-90.0f, 1, 0, 0);
        gluSphere(quad, 1.0, 28, 20);
        glPopMatrix();
    }

    void drawCylinder(float y, float bottomRadius,
        float topRadius, float height)
    {
        glPushMatrix();
        glTranslatef(0, y, 0);
        glRotatef(-90.0f, 1, 0, 0);

        gluCylinder(quad, bottomRadius, topRadius, height, 28, 1);

        gluQuadricOrientation(quad, GLU_INSIDE);
        gluDisk(quad, 0, bottomRadius, 28, 1);
        gluQuadricOrientation(quad, GLU_OUTSIDE);

        glTranslatef(0, 0, height);
        gluDisk(quad, 0, topRadius, 28, 1);

        glPopMatrix();
    }

    // Draw a slice of the original trouser shape. Both slices use
    // the same fabric coordinates where they meet at the knee.
    void drawTrouserSection(float bottomY, float topY)
    {
        constexpr int slices = 28;
        constexpr int rows = 12;
        constexpr float centreY = 2.10f;
        constexpr float height = 1.90f;
        constexpr float width = 0.73f;
        constexpr float depth = 0.62f;

        for (int row = 0; row < rows; ++row)
        {
            glBegin(GL_QUAD_STRIP);

            for (int i = 0; i <= slices; ++i)
            {
                float u = static_cast<float>(i) / slices;
                float angle = 2.0f * PI * u;
                float c = std::cos(angle);
                float s = std::sin(angle);

                for (int edge = 0; edge < 2; ++edge)
                {
                    float fraction =
                        static_cast<float>(row + 1 - edge) / rows;

                    float y = bottomY + (topY - bottomY) * fraction;
                    float relativeY = (y - centreY) / height;
                    float radiusSquared = 1.0f - relativeY * relativeY;
                    float radius = std::sqrt(
                        radiusSquared > 0.0f ? radiusSquared : 0.0f
                    );

                    glNormal3f(radius * c / width,
                        relativeY / height,
                        radius * s / depth);

                    glTexCoord2f(u, (y - 0.20f) / 3.80f);
                    glVertex3f(width * radius * c,
                        y,
                        depth * radius * s);
                }
            }

            glEnd();
        }
    }

    void drawFlame(float x, float y, float z,
        float width, float height, float wave)
    {
        const float corners[4][2] = {
            { -width, -width },
            { width, -width },
            { width,  width },
            { -width,  width }
        };

        glBegin(GL_TRIANGLES);

        for (int face = 0; face < 4; ++face)
        {
            int next = (face + 1) % 4;

            glColor3f(1.0f, 0.85f, 0.10f);
            glVertex3f(x + corners[face][0], y, z + corners[face][1]);
            glVertex3f(x + corners[next][0], y, z + corners[next][1]);

            glColor3f(1.0f, 0.20f, 0.015f);
            glVertex3f(x + 0.09f * wave,
                y + height + 0.10f * wave, z);
        }

        glEnd();
    }

    void drawFootFire(float time)
    {
        glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT | GL_LIGHTING_BIT);
        glDisable(GL_LIGHTING);
        glDisable(GL_TEXTURE_2D);
        glDisable(GL_CULL_FACE);
        glShadeModel(GL_SMOOTH);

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

        int index = 0;

        for (const auto& p : positions)
        {
            float wave = std::sin(time * 6.0f + index * 1.3f);
            float flicker = std::sin(time * 9.0f + index * 0.8f);
            float height = p[2] < 0.20f ? 1.10f : 0.78f;

            drawFlame(p[0], p[1], p[2], 0.18f,
                height + 0.15f * flicker, wave);
            ++index;
        }

        glPopAttrib();
    }

    void drawLeg(float hipX, float kneeAngle, float time)
    {
        glPushMatrix();

        // Hip joint: the whole leg follows this rotation.
        glTranslatef(hipX, 4.0f, 0);
        glRotatef(hipX < 0.0f ? -6.0f : 6.0f, 0, 0, 1);
        glRotatef(rotation, 0, 1, 0);
        glTranslatef(0, -4.0f, 0);

        useTexture(pantsTexture);
        drawTrouserSection(KNEE_Y, 4.0f);

        // Rounded fabric at the hinge fills the gap as the knee bends.
        drawOval(0, KNEE_Y, 0, 0.69f, 0.58f, 0.58f);

        // Knee joint: everything drawn below this point bends together.
        glTranslatef(0, KNEE_Y, 0);
        glRotatef(kneeAngle, 1, 0, 0);
        glTranslatef(0, -KNEE_Y, 0);

        drawTrouserSection(0.20f, KNEE_Y);
        drawCylinder(0.25f, 0.40f, 0.51f, 0.55f);

        useTexture(cuffTexture);
        drawCylinder(0.15f, 0.42f, 0.44f, 0.25f);

        glDisable(GL_TEXTURE_2D);
        glColor3f(0.95f, 0.65f, 0.43f);
        drawCylinder(-0.90f, 0.23f, 0.28f, 1.65f);
        drawOval(0, -1.00f, 0.30f, 0.42f, 0.30f, 0.75f);

        glTranslatef(0, -1.30f, 0);
        drawFootFire(time);

        glPopMatrix();
    }
}

bool initLegs()
{
    if (quad)
        return true;

    quad = gluNewQuadric();
    if (!quad)
        return false;

    gluQuadricTexture(quad, GL_TRUE);
    gluQuadricNormals(quad, GLU_SMOOTH);

    glPushAttrib(GL_TEXTURE_BIT);
    bool ready =
        createTexture(pantsTexture, pantsWidth, pantsHeight, pantsPixels) &&
        createTexture(cuffTexture, ringWidth, ringHeight, ringPixels);
    glPopAttrib();

    if (!ready)
        freeLegs();

    return ready;
}

// Torso.cpp calls this before drawing the shirt.
// The shirt and pants share one OpenGL texture.
GLuint getPantsFabricTexture()
{
    return initLegs() ? pantsTexture : 0;
}

void drawLegs(float time)
{
    if (!initLegs())
        return;

    updateKnees(time);

    glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT | GL_TEXTURE_BIT);
    glPushMatrix();

    glTranslatef(0, -2.60f, 0);
    glScalef(0.68f, 0.68f, 0.68f);

    // Shared pants seat under the waistband
    useTexture(pantsTexture);
    drawOval(0, 3.45f, 0, 1.48f, 0.86f, 0.84f);

    drawLeg(-1.04f, leftKnee, time);
    drawLeg(1.04f, rightKnee, time + 0.40f);

    glPopMatrix();
    glPopAttrib();
}

void freeLegs()
{
    if (pantsTexture)
        glDeleteTextures(1, &pantsTexture);

    if (cuffTexture)
        glDeleteTextures(1, &cuffTexture);

    if (quad)
        gluDeleteQuadric(quad);

    quad = nullptr;
    pantsTexture = 0;
    cuffTexture = 0;
    previousTime = -1.0f;
}