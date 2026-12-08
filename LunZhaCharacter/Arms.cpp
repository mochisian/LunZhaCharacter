#include <Windows.h>
#include <GL/gl.h>
#include <GL/glu.h>
#include <cmath>
#include "Arms.h"
#include "Torso.h"
#include "Fire.h"

namespace
{
    constexpr float PI = 3.14159265f;
    constexpr float UPPER_ARM_LENGTH = 1.75f;
    constexpr float FOREARM_LENGTH = 1.48f;
    constexpr float BRACELET_LENGTH = 0.28f;

    void setSkin()
    {
        glColor3f(0.90f, 0.70f, 0.50f);
    }

    void setGold()
    {
        glColor3f(0.85f, 0.65f, 0.15f);
    }

    void drawTorusZ(float ringRadius, float tubeRadius)
    {
        constexpr int ringSegments = 28;
        constexpr int tubeSegments = 10;

        for (int i = 0; i < ringSegments; ++i)
        {
            float a0 = 2.0f * PI * i / ringSegments;
            float a1 = 2.0f * PI * (i + 1) / ringSegments;

            glBegin(GL_QUAD_STRIP);

            for (int j = 0; j <= tubeSegments; ++j)
            {
                float angle = 2.0f * PI * j / tubeSegments;
                float outward = std::cos(angle);
                float normalZ = std::sin(angle);
                float radius = ringRadius + tubeRadius * outward;
                float z = tubeRadius * normalZ;

                glNormal3f(outward * std::cos(a0),
                    outward * std::sin(a0), normalZ);
                glVertex3f(radius * std::cos(a0), radius * std::sin(a0), z);

                glNormal3f(outward * std::cos(a1),
                    outward * std::sin(a1), normalZ);
                glVertex3f(radius * std::cos(a1), radius * std::sin(a1), z);
            }

            glEnd();
        }
    }

    void drawLimb(GLUquadric* quad, float startRadius,
        float endRadius, float length)
    {
        glPushMatrix();
        glRotatef(90.0f, 1, 0, 0);
        gluCylinder(quad, startRadius, endRadius, length, 20, 4);
        glPopMatrix();
    }

    void drawFinger(GLUquadric* quad, float length, float radius,
        float curlAngle, float inward)
    {
        float segmentLength = length / 3.0f;

        glPushMatrix();
        for (int joint = 0; joint < 3; ++joint)
        {
            gluSphere(quad, radius, 10, 8);
            glRotatef(inward * curlAngle, 0, 0, 1);
            drawLimb(quad, radius, radius * 0.85f, segmentLength);
            glTranslatef(0, -segmentLength, 0);
            radius *= 0.85f;
        }

        gluSphere(quad, radius, 10, 8);
        glPopMatrix();
    }
}

void drawBracelet()
{
    GLUquadric* quad = gluNewQuadric();
    if (!quad)
        return;

    glPushMatrix();
    glRotatef(90.0f, 1, 0, 0);

    glColor3f(0.70f, 0.10f, 0.10f);
    gluCylinder(quad, 0.215, 0.19, BRACELET_LENGTH, 20, 1);

    setGold();
    drawTorusZ(0.215f, 0.025f);
    glTranslatef(0, 0, BRACELET_LENGTH);
    drawTorusZ(0.19f, 0.025f);

    glPopMatrix();
    gluDeleteQuadric(quad);
}

void drawHand(float side)
{
    GLUquadric* quad = gluNewQuadric();
    if (!quad)
        return;

    float inward = -side;
    setSkin();

    glPushMatrix();
    glRotatef(side * 24.0f, 0, 1, 0);
    glScalef(0.95f, 0.75f, 0.95f);

    glPushMatrix();
    glTranslatef(0, -0.18f, 0);
    glScalef(0.16f, 0.31f, 0.27f);
    gluSphere(quad, 1.0, 20, 16);
    glPopMatrix();

    const float fingerZ[] = { 0.165f, 0.055f, -0.055f, -0.165f };
    const float lengths[] = { 0.33f, 0.37f, 0.34f, 0.27f };

    for (int i = 0; i < 4; ++i)
    {
        glPushMatrix();
        glTranslatef(0, -0.37f, fingerZ[i]);
        drawFinger(quad, lengths[i], 0.058f, 23.0f, inward);
        glPopMatrix();
    }

    glPushMatrix();
    glTranslatef(inward * 0.065f, -0.17f, 0.195f);
    glRotatef(-32.0f, 1, 0, 0);
    drawFinger(quad, 0.26f, 0.073f, 19.0f, inward);
    glPopMatrix();

    glPopMatrix();
    gluDeleteQuadric(quad);
}

void drawArm(float shoulderAngle, float elbowAngle, float side)
{
    GLUquadric* quad = gluNewQuadric();
    if (!quad)
        return;

    glPushMatrix();
    glRotatef(shoulderAngle, 1, 0, 0);

    setSkin();
    glPushMatrix();
    glScalef(1.0f, 1.06f, 1.0f);
    gluSphere(quad, 0.35, 20, 20);
    glPopMatrix();

    drawLimb(quad, 0.30f, 0.245f, UPPER_ARM_LENGTH);

    setGold();
    glPushMatrix();
    glTranslatef(0, -UPPER_ARM_LENGTH * 0.40f, 0);
    glRotatef(90.0f, 1, 0, 0);
    glScalef(1.0f, 1.0f, 1.65f);
    drawTorusZ(0.29f, 0.045f);
    glPopMatrix();

    setSkin();
    glTranslatef(0, -UPPER_ARM_LENGTH, 0);
    glRotatef(-elbowAngle, 1, 0, 0);
    gluSphere(quad, 0.245, 20, 20);
    drawLimb(quad, 0.245f, 0.165f, FOREARM_LENGTH);

    // Both the bracelet and its fire follow the wrist.
    glPushMatrix();
    glTranslatef(0, -FOREARM_LENGTH + BRACELET_LENGTH + 0.04f, 0);
    drawBracelet();
    glScalef(0.95f, 1.45f, 0.95f);
    drawWristFire(side);
    glPopMatrix();

    glTranslatef(0, -FOREARM_LENGTH, 0);
    drawHand(side);

    glPopMatrix();
    gluDeleteQuadric(quad);
}

void drawLeftArm(float shoulderAngle, float elbowAngle)
{
    glPushMatrix();
    glTranslatef(-1.45f, SHOULDER_Y, 0);
    drawArm(shoulderAngle, elbowAngle, -1.0f);
    glPopMatrix();
}

void drawRightArm(float shoulderAngle, float elbowAngle)
{
    glPushMatrix();
    glTranslatef(1.45f, SHOULDER_Y, 0);
    drawArm(shoulderAngle, elbowAngle, 1.0f);
    glPopMatrix();
}