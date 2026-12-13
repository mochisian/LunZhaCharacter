extern bool showFire;
extern float fireColor[3];
extern int polygonCount;
#include <Windows.h>
#include <gl/glu.h>
#include <gl/gl.h>
#include "Tyre.h"
#include "Torso.h"
#include <chrono>
#include <cmath>

static void drawRingFire()
{
    using Clock = std::chrono::steady_clock;
    static const auto start = Clock::now();
    const float time = std::chrono::duration<float>(Clock::now() - start).count();
    glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT | GL_LIGHTING_BIT);
    glDisable(GL_TEXTURE_2D);
    glDisable(GL_LIGHTING);
    glDisable(GL_CULL_FACE);
    glShadeModel(GL_SMOOTH);

    for (int i = 0; i < 32; ++i)
    {
        float wave = std::sin(time * 5 + i * 1.7f);
        float flicker = std::sin(time * 8 + i * 2.3f);
        float side = i % 2 ? 1.0f : -1.0f;
        float height = 3 * ((i % 3 ? 0.65f : 0.94f) + 0.14f * wave + 0.07f * flicker);
        glPushMatrix();
        glRotatef(i * 360.0f / 32, 0, 0, 1);
        glTranslatef(2.11f, 0, side * 0.384f);
        for (int layer = 0; layer < 2; ++layer)
        {
            float width = layer ? 0.15f : 0.24f;
            float depth = layer ? 0.14f : 0.26f;
            float corners[4][2] = { { -width,-depth },{ width,-depth },{ width,depth },{ -width,depth } };
            if (layer) glTranslatef(0.025f, 0, side * 0.18f);
            glBegin(GL_TRIANGLES);
            for (int j = 0; j < 4; ++j)
            {
                int next = (j + 1) % 4;
                polygonCount += 1;
                //glColor3f(1, layer ? 1.0f : 0.57f, layer ? 0.72f : 0.025f);
                if (layer)
                    glColor3f(
                        0.4f + 0.6f * fireColor[0],
                        0.4f + 0.6f * fireColor[1],
                        0.4f + 0.6f * fireColor[2]
                    );
                else
                    glColor3f(fireColor[0], fireColor[1], fireColor[2]);
                glVertex3f(0, corners[j][0], corners[j][1]);
                glVertex3f(0, corners[next][0], corners[next][1]);
               
                float tipScale = layer ? 0.85f : 0.55f;
                glColor3f(
                    fireColor[0] * tipScale,
                    fireColor[1] * tipScale,
                    fireColor[2] * tipScale
                );
                //glColor3f(1, layer ? 0.78f : 0.13f, layer ? 0.06f : 0.005f);
               
                glVertex3f(height * (layer ? 0.56f : 1.0f),
                    wave * (layer ? 0.273f : 0.42f),
                    side * (0.87f + 0.33f * flicker) * (layer ? 0.8f : 1.0f));
            }
            glEnd();
        }
        glPopMatrix();
    }
    glPopAttrib();
}


static Tyre* g_tyreInstance = nullptr;

Tyre::Tyre() {
    quad = gluNewQuadric();
}

Tyre::~Tyre() {
    if (quad != nullptr) {
        gluDeleteQuadric(quad);
    }
}

void Tyre::initLighting() {
    glEnable(GL_LIGHTING);
    glEnable(GL_LIGHT0);
    glEnable(GL_NORMALIZE);

    GLfloat lightAmbient[] = { 0.35f, 0.35f, 0.35f, 1.0f };
    GLfloat lightDiffuse[] = { 0.90f, 0.90f, 0.90f, 1.0f };
    GLfloat lightSpecular[] = { 1.00f, 1.00f, 1.00f, 1.0f };

    glLightfv(GL_LIGHT0, GL_AMBIENT, lightAmbient);
    glLightfv(GL_LIGHT0, GL_DIFFUSE, lightDiffuse);
    glLightfv(GL_LIGHT0, GL_SPECULAR, lightSpecular);

    glEnable(GL_COLOR_MATERIAL);
    glColorMaterial(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE);
}

void Tyre::drawRectangle(float r, float g, float b, float w, float h) {
    glColor3f(r, g, b);
    glNormal3f(0.0f, 0.0f, 1.0f);
    glBegin(GL_QUADS);
    glVertex2f(-w / 2.0f, 0.0f);
    glVertex2f(w / 2.0f, 0.0f);
    glVertex2f(w / 2.0f, -h);
    glVertex2f(-w / 2.0f, -h);
    glEnd();
    polygonCount += 1;
}

void Tyre::drawHairBun() {
    glPushMatrix();
    glColor3f(0.0f, 0.0f, 0.0f);
    gluSphere(quad, 0.53, 24, 20);
    polygonCount += 24 * 20;        //480
    glPopMatrix();
}

void Tyre::drawHairBunRibbonBand() {
    glPushMatrix();
    glColor3f(1.0f, 0.0f, 0.0f);
    glRotatef(-90.0f, 1.0f, 0.0f, 0.0f);
    gluCylinder(quad, 0.46, 0.52, 0.14, 30, 5);
    polygonCount += 30 * 5;     //150
    glPopMatrix();
}

void Tyre::drawCompleteHairBun() {
    // 1. black hair bun
    drawHairBun();

    //red ribbon band around the bun
    glPushMatrix();
    glTranslatef(0.0f, -0.28f, 0.0f);
    drawHairBunRibbonBand();
    glPopMatrix();

    //ribbon tails + yellow circular dot on outer side (-z)
    glPushMatrix();
    glTranslatef(0.0f, -0.17f, -0.49f);

    //yellow circular dot
    glPushMatrix();
    glTranslatef(0.0f, 0.0f, -0.04f);
    glScalef(1.0f, 1.0f, 0.45f);
    glColor3f(1.0f, 0.85f, 0.0f);
    gluSphere(quad, 0.12, 20, 20);
    polygonCount += 20 * 20;    //400
    glPopMatrix();

    // ribbon tail 1
    glPushMatrix();
    glTranslatef(-0.06f, 0.0f, 0.0f);
    glRotatef(-14.0f, 0.0f, 0.0f, 1.0f);
    glRotatef(-4.0f, 1.0f, 0.0f, 0.0f);
    drawRectangle(1.0f, 0.0f, 0.0f, 0.13f, 0.70f);
    glPopMatrix();

    // ribbon tail 2
    glPushMatrix();
    glTranslatef(0.06f, 0.0f, 0.0f);
    glRotatef(14.0f, 0.0f, 0.0f, 1.0f);
    glRotatef(-4.0f, 1.0f, 0.0f, 0.0f);
    drawRectangle(1.0f, 0.0f, 0.0f, 0.13f, 0.70f);
    glPopMatrix();

    glPopMatrix();
}

void Tyre::drawShinyRing() {
    GLfloat goldSpecular[] = { 1.0f, 0.95f, 0.65f, 1.0f };
    GLfloat matteReset[] = { 0.0f, 0.0f, 0.0f, 1.0f };

    glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, goldSpecular);
    glMaterialf(GL_FRONT_AND_BACK, GL_SHININESS, 95.0f);

    glColor3f(0.95f, 0.72f, 0.12f);
    glPushMatrix();

    const float ringWidth = 1.60f;
    const float outerRadius = 2.15f;
    const float innerRadius = 1.77f;

    glTranslatef(0.0f, 0.0f, -ringWidth / 2.0f);
    gluCylinder(quad, outerRadius, outerRadius, ringWidth, 48, 12);
    polygonCount += 48 * 12;

    gluQuadricOrientation(quad, GLU_INSIDE);
    gluCylinder(quad, innerRadius, innerRadius, ringWidth, 48, 12);
    polygonCount += 48 * 12;

    // back side disk
    gluDisk(quad, innerRadius, outerRadius, 48, 4);
    polygonCount += 48 * 4;

    // front side disk
    gluQuadricOrientation(quad, GLU_OUTSIDE);
    glTranslatef(0.0f, 0.0f, ringWidth);
    gluDisk(quad, innerRadius, outerRadius, 48, 4);
    polygonCount += 48 * 4;
    glPopMatrix();

    // reset material back to matte
    glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, matteReset);
    glMaterialf(GL_FRONT_AND_BACK, GL_SHININESS, 0.0f);
}

void Tyre::draw(bool lineStyle) {
    if (lineStyle)
        gluQuadricDrawStyle(quad, GLU_LINE);
    else
        gluQuadricDrawStyle(quad, GLU_FILL);

    gluQuadricNormals(quad, GLU_SMOOTH);

    // left hair bun + ribbon (-z side)
    glPushMatrix();
    glTranslatef(0, 1.96f, 0);
    glRotatef(-TOTAL_BEND, 1, 0, 0);
    glRotatef(90.0f, 0.0f, 1.0f, 0.0f);

    glPushMatrix();
    glTranslatef(0, 1.98f, -1.16f);
    glRotatef(22.0f, 1.0f, 0.0f, 0.0f);
    drawCompleteHairBun();
    glPopMatrix();

    // right hair bun + ribbon (+z side, mirrored)
    glPushMatrix();
    glTranslatef(0, 1.98f, 1.16f);
    glScalef(1.0f, 1.0f, -1.0f);
    glRotatef(22.0f, 1.0f, 0.0f, 0.0f);
    drawCompleteHairBun();
    glPopMatrix();

    // shiny gold ring
    drawShinyRing();
    if (showFire) {
        drawRingFire();
    }
    glPopMatrix();
}

void initTyreLighting() {
    if (g_tyreInstance == nullptr) {
        g_tyreInstance = new Tyre();
    }
    g_tyreInstance->initLighting();
}

void drawTyre() {
    if (g_tyreInstance == nullptr) {
        g_tyreInstance = new Tyre();
    }
    g_tyreInstance->draw(false);
}
