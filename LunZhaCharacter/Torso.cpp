#include <Windows.h>
#include <gl/GL.h>
#include <gl/GLU.h>
#include <cmath>
#include "Torso.h"

// Defined in drawLegs.cpp
GLuint getPantsFabricTexture();

namespace
{
    constexpr int SEGMENTS = 32;
    constexpr float PI = 3.14159265f;

    float profileRX(float y)
    {
        return 0.90f + 0.35f * (y / 3.0f);
    }

    float profileRZ(float y)
    {
        return 0.60f + 0.15f * (y / 3.0f);
    }

    void setSkin()
    {
        glDisable(GL_TEXTURE_2D);
        glColor3f(0.90f, 0.70f, 0.50f);
    }

    void setGold()
    {
        glDisable(GL_TEXTURE_2D);
        glColor3f(0.85f, 0.65f, 0.15f);
    }

    void useShirtFabric(GLuint texture)
    {
        if (texture)
        {
            glEnable(GL_TEXTURE_2D);
            glBindTexture(GL_TEXTURE_2D, texture);
            glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);
            glColor3f(1, 1, 1);
        }
        else
        {
            glDisable(GL_TEXTURE_2D);
            glColor3f(0.75f, 0.10f, 0.10f);
        }
    }

    void drawFrustum(float height,
        float rx0, float rz0,
        float rx1, float rz1,
        float textureBottom, float textureTop)
    {
        glBegin(GL_QUAD_STRIP);

        for (int i = 0; i <= SEGMENTS; ++i)
        {
            float u = static_cast<float>(i) / SEGMENTS;
            float angle = 2.0f * PI * u;
            float x = std::cos(angle);
            float z = std::sin(angle);

            glNormal3f(x / rx1, 0, z / rz1);
            glTexCoord2f(u, textureTop);
            glVertex3f(rx1 * x, height, rz1 * z);

            glNormal3f(x / rx0, 0, z / rz0);
            glTexCoord2f(u, textureBottom);
            glVertex3f(rx0 * x, 0, rz0 * z);
        }

        glEnd();
    }

    void drawSection(float yStart, float yEnd)
    {
        // The shirt spans profile heights 1 to 3.
        // Both shirt sections use matching texture coordinates at height 2.
        drawFrustum(
            yEnd - yStart,
            profileRX(yStart), profileRZ(yStart),
            profileRX(yEnd), profileRZ(yEnd),
            (yStart - 1.0f) * 0.5f,
            (yEnd - 1.0f) * 0.5f
        );
    }

    void drawBand(float yStart, float yEnd, float localY, float scale)
    {
        glPushMatrix();
        glTranslatef(0, localY, 0);

        drawFrustum(
            yEnd - yStart,
            profileRX(yStart) * scale, profileRZ(yStart) * scale,
            profileRX(yEnd) * scale, profileRZ(yEnd) * scale,
            0.0f, 1.0f
        );

        glPopMatrix();
    }

    void drawCap(float rx, float rz, float y, float normalY)
    {
        glNormal3f(0, normalY, 0);

        glBegin(GL_TRIANGLE_FAN);
        glTexCoord2f(0.5f, 0.5f);
        glVertex3f(0, y, 0);

        for (int i = 0; i <= SEGMENTS; ++i)
        {
            float angle = -normalY * 2.0f * PI * i / SEGMENTS;
            float x = std::cos(angle);
            float z = std::sin(angle);

            glTexCoord2f(0.5f + 0.5f * x, 0.5f + 0.5f * z);
            glVertex3f(rx * x, y, rz * z);
        }

        glEnd();
    }

    void drawJoint(GLUquadric* quad, float rx, float rz)
    {
        glPushMatrix();
        glScalef(rx, rz, rz);
        glRotatef(-90.0f, 1, 0, 0);
        gluSphere(quad, 1.0, 24, 16);
        glPopMatrix();
    }

    void drawMotif(GLUquadric* quad, float x, float zSign)
    {
        const float rx = profileRX(2.5f);
        const float rz = profileRZ(2.5f);

        float k = 1.0f - (x / rx) * (x / rx);
        float z = zSign * rz * std::sqrt(k > 0.0f ? k : 0.0f);

        setGold();

        glPushMatrix();
        glTranslatef(x, 0.50f, z);
        glScalef(0.30f, 0.17f, 0.06f);
        gluSphere(quad, 1.0, 16, 12);
        glPopMatrix();

        float x2 = x * 1.3f;
        float k2 = 1.0f - (x2 / rx) * (x2 / rx);
        float z2 = zSign * rz * std::sqrt(k2 > 0.0f ? k2 : 0.0f);

        glPushMatrix();
        glTranslatef(x2, 0.32f, z2);
        glScalef(0.18f, 0.10f, 0.06f);
        gluSphere(quad, 1.0, 14, 10);
        glPopMatrix();
    }
}

void drawTorso(float lowerBend, float midBend, float upperBend,
    void (*drawUpperBody)())
{
    GLUquadric* quad = gluNewQuadric();
    if (!quad)
        return;

    gluQuadricTexture(quad, GL_TRUE);
    gluQuadricNormals(quad, GLU_SMOOTH);

    const GLuint shirtTexture = getPantsFabricTexture();

    glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT | GL_TEXTURE_BIT);
    glPushMatrix();

    // Lower torso and waistband
    glRotatef(lowerBend, 1, 0, 0);

    setSkin();
    drawSection(0.0f, 1.0f);

    glColor3f(0.55f, 0.05f, 0.05f);
    drawBand(0.0f, 0.18f, 0.0f, 1.04f);
    drawCap(profileRX(0.0f) * 1.04f,
        profileRZ(0.0f) * 1.04f, 0.0f, -1.0f);

    glTranslatef(0, 1.0f, 0);
    setSkin();
    drawJoint(quad, profileRX(1.0f), profileRZ(1.0f));

    // Lower half of the shirt
    glRotatef(midBend, 1, 0, 0);
    useShirtFabric(shirtTexture);
    drawSection(1.0f, 2.0f);

    setGold();
    drawBand(1.0f, 1.1f, 0.0f, 1.04f);

    // Fabric-covered joint between the two shirt sections
    glTranslatef(0, 1.0f, 0);
    useShirtFabric(shirtTexture);
    drawJoint(quad, profileRX(2.0f), profileRZ(2.0f));

    // Upper half of the shirt
    glRotatef(upperBend, 1, 0, 0);
    drawSection(2.0f, 3.0f);
    drawCap(profileRX(3.0f), profileRZ(3.0f), 1.0f, 1.0f);

    // Gold neckline and cloud decorations
    setGold();
    drawBand(2.9f, 3.0f, 0.9f, 1.03f);

    drawMotif(quad, -0.5f, -1.0f);
    drawMotif(quad, 0.5f, -1.0f);
    drawMotif(quad, -0.5f, 1.0f);
    drawMotif(quad, 0.5f, 1.0f);

    if (drawUpperBody)
        drawUpperBody();

    glPopMatrix();
    glPopAttrib();

    gluDeleteQuadric(quad);
}