extern bool showFire;
extern int polygonCount;
#include <Windows.h>
#include <GL/gl.h>
#include <GL/glu.h>
#include <cmath>
#include "Arms.h"
#include "Fire.h"
#include "Torso.h"      // shoulder_y
extern int outfitMode;

static const float PI = 3.14159265f;

static void setSkin() { glColor3f(0.90f, 0.70f, 0.50f); }
static void setGold() { glColor3f(0.85f, 0.65f, 0.15f); }
static void setRed()
{
    glDisable(GL_TEXTURE_2D);

    switch (outfitMode)
    {
    case 1:
        glColor3f(0.12f, 0.35f, 0.85f);
        break;

    case 2:
        glColor3f(0.15f, 0.15f, 0.18f);
        break;

    default:
        glColor3f(0.70f, 0.10f, 0.10f);
        break;
    }
}
// torus around the z axis (major radius r, tube radius r)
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

            glNormal3f(cosf(p) * cosf(t0), cosf(p) * sinf(t0), sinf(p));
            glVertex3f(rr * cosf(t0), rr * sinf(t0), z);
            glNormal3f(cosf(p) * cosf(t1), cosf(p) * sinf(t1), sinf(p));
            glVertex3f(rr * cosf(t1), rr * sinf(t1), z);
        }
        glEnd();
    }
    polygonCount += MAJOR * MINOR;      //280
}

// tapered cylinder hanging down the -y axis
static void drawLimb(GLUquadric* q, float r0, float r1, float len)
{
    glPushMatrix();
    glRotatef(90, 1, 0, 0);
    gluCylinder(q, r0, r1, len, 20, 4);
    polygonCount += 20 * 4;     //80
    glPopMatrix();
}

// gold ring around the upper arm (flat band, axis = y)
static void drawArmlet()
{
    glPushMatrix();
    glRotatef(90, 1, 0, 0);
    glScalef(1.0f, 1.0f, 1.8f);     // stretch along the arm -> flat band
    drawTorusZ(0.29f, 0.045f);
    glPopMatrix();
}

// red wrist guard with gold edges. starts at the origin and runs 0.3 down -y.
void drawBracelet()
{
    GLUquadric* q = gluNewQuadric();

    glPushMatrix();
    glRotatef(90, 1, 0, 0);

    setRed();
    gluCylinder(q, 0.215, 0.19, 0.28, 20, 1);
    polygonCount += 20 * 1;     //20

    setGold();
    drawTorusZ(0.215f, 0.025f);          // upper edge
    glTranslatef(0, 0, 0.28f);
    drawTorusZ(0.19f, 0.025f);          // lower edge

    glPopMatrix();

    gluDeleteQuadric(q);
}

// one finger hanging down -y: 3 phalanges, each joint curls a little towards 'dir' (+-1 in x)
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
    polygonCount += (10 * 8 + 10 * 1) * 3 + (10 * 8);       //350 per finger
    glPopMatrix();
}

// hand, origin = wrist, fingers hang down -y.
// palm faces the body, thumb points forward (+z).
void drawHand(float side)
{
    GLUquadric* q = gluNewQuadric();
    float m = -side;                // direction towards the body (x)

    setSkin();

    glPushMatrix();
    glRotatef(side * 24.0f, 0, 1, 0);
    glScalef(0.95f, 0.75f, 0.95f);

    // a flattened palm overlaps the wrist and the four finger roots.
    glPushMatrix();
    glTranslatef(0, -0.18f, 0);
    glScalef(0.16f, 0.31f, 0.27f);
    gluSphere(q, 1.0, 20, 16);
    polygonCount += 20 * 16;    //320
    glPopMatrix();

    const float fingerZ[] = { 0.165f, 0.055f, -0.055f, -0.165f };
    const float length[] = { 0.33f, 0.37f, 0.34f, 0.27f };
    for (int i = 0; i < 4; ++i)
    {
        glPushMatrix();
        glTranslatef(0, -0.37f, fingerZ[i]);
        drawFinger(q, length[i], 0.058f, 23.0f, m);
        glPopMatrix();
    }

    glPushMatrix();
    glTranslatef(m * 0.065f, -0.17f, 0.195f);
    glRotatef(-32.0f, 1, 0, 0);
    drawFinger(q, 0.26f, 0.073f, 19.0f, m);
    glPopMatrix();
    glPopMatrix();

    gluDeleteQuadric(q);
}

void drawArm(float shoulderAngle,
    float elbowAngle,
    float side)     
{
    GLUquadric* q = gluNewQuadric();

    glPushMatrix();

    // ---- shoulder ----
    glRotatef(shoulderAngle, 1, 0, 0);

    setSkin();
    glPushMatrix();
    glScalef(1.0f, 1.1f, 1.0f);
    gluSphere(q, 0.35, 20, 20);
    polygonCount += 20 * 20;    //400
    glPopMatrix();

    // ---- upper arm (1.75 long) ----
    drawLimb(q, 0.30f, 0.245f, 1.75f);

    // gold armlet on the upper arm
    setGold();
    glPushMatrix();
    glTranslatef(0, -0.8f, 0);
    drawArmlet();
    glPopMatrix();

    // ---- elbow ----
    setSkin();
    glTranslatef(0, -1.75f, 0);
    glRotatef(-elbowAngle, 1, 0, 0);    // positive key = elbow bends forward
    gluSphere(q, 0.245, 20, 20);
    polygonCount += 20 * 20;        //400

    // ---- lower arm (1.48 long) ----
    drawLimb(q, 0.245f, 0.165f, 1.48f);

    // wrist guard
    glPushMatrix();
    glTranslatef(0, -1.16f, 0);
    drawBracelet();
    glScalef(0.95f, 1.45f, 0.95f);
    if (showFire) drawWristFire(side);
    glPopMatrix();

    // ---- hand + fingers ----
    glTranslatef(0, -1.48f, 0);
    drawHand(side);

    glPopMatrix();

    gluDeleteQuadric(q);
}

// called from inside the upper torso's frame (see drawtorso)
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