#include <Windows.h>
#include <GL/gl.h>
#include <GL/glu.h>
#include <cmath>
#include "Torso.h"

static const int   SEGMENTS = 32;
static const float PI = 3.14159265f;
extern int polygonCount;
extern int outfitMode;

static void setSkin() { glColor3f(0.90f, 0.70f, 0.50f); }
static void setGold() { glDisable(GL_TEXTURE_2D); glColor3f(0.85f, 0.65f, 0.15f); }
static void setPants()
{
    glDisable(GL_TEXTURE_2D);

    switch (outfitMode)
    {
    case 1:
        glColor3f(0.1f, 0.3f, 0.8f);
        break;

    case 2:
        glColor3f(0.15f, 0.15f, 0.18f);
        break;

    default:
        glColor3f(0.55f, 0.05f, 0.05f);
        break;
    }
}GLuint getPantsFabricTexture();

static void useFabric()
{
    if (outfitMode == 0)
    {
        glEnable(GL_TEXTURE_2D);
        glBindTexture(
            GL_TEXTURE_2D,
            getPantsFabricTexture()
        );

        glTexEnvi(
            GL_TEXTURE_ENV,
            GL_TEXTURE_ENV_MODE,
            GL_MODULATE
        );

        glColor3f(1, 1, 1);
    }
    else
    {
        glDisable(GL_TEXTURE_2D);

        if (outfitMode == 1)
        {
            glColor3f(0.12f, 0.35f, 0.85f);
        }
        else
        {
            glColor3f(0.15f, 0.15f, 0.18f);
        }
    }
}

// Radius profile of the (unbent) torso: y = 0 (waist) .. 3 (shoulders)
static float profileRX(float y) { return 0.9f + 0.35f * (y / 3.0f); }
static float profileRZ(float y) { return 0.6f + 0.15f * (y / 3.0f); }

// Elliptical frustum, base at local y = 0, top at local y = h
static void drawFrustum(float h, float rx0, float rz0, float rx1, float rz1,
    float v0 = 0, float v1 = 1)
{
    glBegin(GL_QUAD_STRIP);
    for (int i = 0; i <= SEGMENTS; i++)
    {
        float a = 2.0f * PI * i / SEGMENTS;
        float x = cosf(a);
        float z = sinf(a);

        float u = static_cast<float>(i) / SEGMENTS;
        glNormal3f(x / rx1, 0, z / rz1);
        glTexCoord2f(u, v1);
        glVertex3f(rx1 * x, h, rz1 * z);
        glNormal3f(x / rx0, 0, z / rz0);
        glTexCoord2f(u, v0);
        glVertex3f(rx0 * x, 0.0f, rz0 * z);
    }
    glEnd();
    polygonCount += SEGMENTS;       //32
}

// One torso part: profile from yStart to yEnd, local base at y = 0
static void drawSection(float yStart, float yEnd)
{
    drawFrustum(yEnd - yStart,
        profileRX(yStart), profileRZ(yStart),
        profileRX(yEnd), profileRZ(yEnd),
        (yStart - 1) * 0.5f, (yEnd - 1) * 0.5f);
}

// Thin band (trim / waistband) slightly wider than the torso.
// Profile range yStart..yEnd, placed at local height localY.
static void drawBand(float yStart, float yEnd, float localY, float grow)
{
    glPushMatrix();
    glTranslatef(0, localY, 0);
    drawFrustum(yEnd - yStart,
        profileRX(yStart) * grow, profileRZ(yStart) * grow,
        profileRX(yEnd) * grow, profileRZ(yEnd) * grow);
    glPopMatrix();
}

// Flat cover for an open end
static void drawCap(float rx, float rz, float y)
{
    glBegin(GL_TRIANGLE_FAN);
    glNormal3f(0, y > 0 ? 1.0f : -1.0f, 0);
    glTexCoord2f(0.5f, 0.5f);
    glVertex3f(0.0f, y, 0.0f);
    for (int i = 0; i <= SEGMENTS; i++)
    {
        float a = 2.0f * PI * i / SEGMENTS;
        glTexCoord2f(0.5f + 0.5f * cosf(a), 0.5f + 0.5f * sinf(a));
        glVertex3f(rx * cosf(a), y, rz * sinf(a));
    }
    glEnd();
    polygonCount += SEGMENTS;       //32
}

// Ellipsoid (rx, rz, rz) at a hinge: fills the wedge gap on the outside of the bend
static void drawJoint(float rx, float rz)
{
    GLUquadric* q = gluNewQuadric();

    glPushMatrix();
    gluQuadricTexture(q, GL_TRUE);
    glScalef(rx, rz, rz);
    glRotatef(-90, 1, 0, 0);
    gluSphere(q, 1.0, 24, 16);
    polygonCount += 24 * 16;        //384
    glPopMatrix();

    gluDeleteQuadric(q);
}

// Gold cloud-like pattern on the tank top (upper torso frame).
// zSign = -1 back, +1 front. Sits on the surface at the given x.
static void drawMotif(float x, float zSign)
{
    const float globalY = 2.5f;                 // profile height of the motif
    float rx = profileRX(globalY);
    float rz = profileRZ(globalY);

    GLUquadric* q = gluNewQuadric();
    setGold();

    // big cloud
    float k = 1.0f - (x / rx) * (x / rx);
    float z = zSign * rz * sqrtf(k > 0 ? k : 0);

    glPushMatrix();
    glTranslatef(x, 0.50f, z);
    glScalef(0.30f, 0.17f, 0.06f);
    gluSphere(q, 1.0, 16, 12);
    polygonCount += 16 * 12;        //192
    glPopMatrix();

    // small cloud
    float x2 = x * 1.3f;
    float k2 = 1.0f - (x2 / rx) * (x2 / rx);
    float z2 = zSign * rz * sqrtf(k2 > 0 ? k2 : 0);

    glPushMatrix();
    glTranslatef(x2, 0.32f, z2);
    glScalef(0.18f, 0.10f, 0.06f);
    gluSphere(q, 1.0, 14, 10);
    polygonCount += 14 * 10;        //140
    glPopMatrix();

    gluDeleteQuadric(q);
}

void drawTorso(float lowerBend, float midBend, float upperBend,
    void (*drawUpperBody)())
{
    glPushMatrix();

    // ================= Part 1: LOWER torso = bare waist (skin) =================
    glRotatef(lowerBend, 1, 0, 0);          // hinge at the hip

    setSkin();
    drawSection(0.0f, 1.0f);

    // pants waistband (red) at the bottom
    setPants();
    drawBand(0.0f, 0.18f, 0.0f, 1.04f);
    drawCap(profileRX(0.0f) * 1.04f, profileRZ(0.0f) * 1.04f, 0.0f);

    // ---- Joint 1 (skin, between waist and crop top) ----
    glTranslatef(0, 1.0f, 0);
    setSkin();
    drawJoint(profileRX(1.0f), profileRZ(1.0f));

    // ================= Part 2: MID torso = cropped tank top (lower half) =================
    glRotatef(midBend, 1, 0, 0);

    useFabric();
    drawSection(1.0f, 2.0f);

    // gold hem along the crop edge
    setGold();
    drawBand(1.0f, 1.1f, 0.0f, 1.04f);

    // ---- Joint 2 (red) ----
    glTranslatef(0, 1.0f, 0);
    useFabric();
    drawJoint(profileRX(2.0f), profileRZ(2.0f));

    // ================= Part 3: UPPER torso = cropped tank top (chest / shoulders) =================
    glRotatef(upperBend, 1, 0, 0);

    useFabric();
    drawSection(2.0f, 3.0f);
    drawCap(profileRX(3.0f), profileRZ(3.0f), 1.0f);

    // gold trim along the neckline / top edge
    setGold();
    drawBand(2.9f, 3.0f, 0.9f, 1.03f);

    // gold cloud patterns: back and front
    drawMotif(-0.5f, -1.0f);
    drawMotif(0.5f, -1.0f);
    drawMotif(-0.5f, 1.0f);
    drawMotif(0.5f, 1.0f);

    // Everything attached to the upper body (arms...) inherits all 3 bends
    if (drawUpperBody)
        drawUpperBody();

    glPopMatrix();
}