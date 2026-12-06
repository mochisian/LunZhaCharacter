#include <Windows.h>
#include <GL/gl.h>
#include <GL/glu.h>
#include <cmath>
#include "Arms.h"
#include "Torso.h"      // SHOULDER_Y

static const float PI = 3.14159265f;

static void setSkin() { glColor3f(0.90f, 0.70f, 0.50f); }
static void setGold() { glColor3f(0.85f, 0.65f, 0.15f); }
static void setRed() { glColor3f(0.70f, 0.10f, 0.10f); }

// Torus around the Z axis (major radius R, tube radius r)
static void drawTorusZ(float R, float r)
{
    const int MAJOR = 28, MINOR = 10;

    for (int i = 0; i < MAJOR; i++)
    {
        float t0 = 2.0f * PI * i / MAJOR;
        float t1 = 2.0f * PI * (i + 1) / MAJOR;

        glBegin(GL_QUAD_STRIP);
        for (int j = 0; j <= MINOR; j++)
        {
            float p = 2.0f * PI * j / MINOR;
            float rr = R + r * cosf(p);
            float z = r * sinf(p);

            glVertex3f(rr * cosf(t0), rr * sinf(t0), z);
            glVertex3f(rr * cosf(t1), rr * sinf(t1), z);
        }
        glEnd();
    }
}

// Tapered cylinder hanging down the -Y axis
static void drawLimb(GLUquadric* q, float r0, float r1, float len)
{
    glPushMatrix();
    glRotatef(90, 1, 0, 0);
    gluCylinder(q, r0, r1, len, 20, 4);
    glPopMatrix();
}

// Gold ring around the upper arm (flat band, axis = Y)
static void drawArmlet()
{
    glPushMatrix();
    glRotatef(90, 1, 0, 0);
    glScalef(1.0f, 1.0f, 1.8f);     // stretch along the arm -> flat band
    drawTorusZ(0.33f, 0.05f);
    glPopMatrix();
}

// Red wrist guard with gold edges. Starts at the origin and runs 0.3 down -Y.
void drawBracelet()
{
    GLUquadric* q = gluNewQuadric();

    glPushMatrix();
    glRotatef(90, 1, 0, 0);

    setRed();
    gluCylinder(q, 0.245, 0.225, 0.3, 20, 1);

    setGold();
    drawTorusZ(0.245f, 0.03f);          // upper edge
    glTranslatef(0, 0, 0.3f);
    drawTorusZ(0.225f, 0.03f);          // lower edge

    glPopMatrix();

    gluDeleteQuadric(q);
}

// One finger hanging down -Y: 3 phalanges, each joint curls a little towards 'dir' (+-1 in X)
static void drawFinger(GLUquadric* q, float length, float radius, float curl, float dir)
{
    float seg = length / 3.0f;
    float r = radius;

    glPushMatrix();
    for (int k = 0; k < 3; k++)
    {
        gluSphere(q, r, 10, 8);                     // knuckle
        glRotatef(dir * curl, 0, 0, 1);             // curl at this joint

        glPushMatrix();
        glRotatef(90, 1, 0, 0);
        gluCylinder(q, r, r * 0.85f, seg, 10, 1);   // phalanx
        glPopMatrix();

        glTranslatef(0, -seg, 0);
        r *= 0.85f;
    }
    gluSphere(q, r, 10, 8);                         // fingertip
    glPopMatrix();
}

// Hand, origin = wrist, fingers hang down -Y.
// Palm faces the body, thumb points forward (+Z).
void drawHand(float side)
{
    GLUquadric* q = gluNewQuadric();
    float m = -side;                // direction towards the body (X)

    setSkin();

    // Wrist
    gluSphere(q, 0.2, 14, 14);

    // Palm: 0.26 thick (X) x 0.56 long (Y) x 0.5 wide (Z)
    glPushMatrix();
    glTranslatef(0, -0.28f, 0);
    glScalef(0.13f, 0.28f, 0.25f);
    gluSphere(q, 1.0, 16, 14);
    glPopMatrix();

    // Four fingers across the palm (index at the front, pinky at the back)
    const float fz[4] = { 0.15f, 0.05f, -0.05f, -0.15f };
    const float len[4] = { 0.40f, 0.46f,  0.42f,  0.32f };

    for (int i = 0; i < 4; i++)
    {
        glPushMatrix();
        glTranslatef(0, -0.48f, fz[i]);
        drawFinger(q, len[i], 0.045f, 15.0f, m);
        glPopMatrix();
    }

    // Thumb: starts at the top front of the palm, angled forward and down
    glPushMatrix();
    glTranslatef(m * 0.04f, -0.12f, 0.2f);
    glRotatef(-40, 1, 0, 0);
    drawFinger(q, 0.32f, 0.055f, 12.0f, m);
    glPopMatrix();

    gluDeleteQuadric(q);
}

void drawArm(float shoulderAngle,
    float elbowAngle,
    float side)
{
    GLUquadric* q = gluNewQuadric();

    glPushMatrix();

    // ---- Shoulder ----
    glRotatef(shoulderAngle, 1, 0, 0);

    setSkin();
    glPushMatrix();
    glScalef(1.0f, 1.1f, 1.0f);
    gluSphere(q, 0.38, 20, 20);
    glPopMatrix();

    // ---- Upper arm (0.65 wide, 2.0 long) ----
    drawLimb(q, 0.325, 0.275, 2.0);

    // Gold armlet on the upper arm
    setGold();
    glPushMatrix();
    glTranslatef(0, -0.8f, 0);
    drawArmlet();
    glPopMatrix();

    // ---- Elbow ----
    setSkin();
    glTranslatef(0, -2.0f, 0);
    glRotatef(-elbowAngle, 1, 0, 0);    // positive key = elbow bends forward
    gluSphere(q, 0.275, 20, 20);

    // ---- Lower arm (0.55 wide, 1.8 long) ----
    drawLimb(q, 0.275, 0.2, 1.8);

    // Wrist guard
    glPushMatrix();
    glTranslatef(0, -1.4f, 0);
    drawBracelet();
    glPopMatrix();

    // ---- Hand + fingers ----
    glTranslatef(0, -1.8f, 0);
    drawHand(side);

    glPopMatrix();

    gluDeleteQuadric(q);
}

// Called from inside the UPPER torso's frame (see drawTorso)
void drawLeftArm(float shoulderAngle,
    float elbowAngle)
{
    glPushMatrix();

    glTranslatef(-1.45f, SHOULDER_Y, 0);
    drawArm(shoulderAngle, elbowAngle, -1.0f);

    glPopMatrix();
}

void drawRightArm(float shoulderAngle,
    float elbowAngle)
{
    glPushMatrix();

    glTranslatef(1.45f, SHOULDER_Y, 0);
    drawArm(shoulderAngle, elbowAngle, 1.0f);

    glPopMatrix();
}