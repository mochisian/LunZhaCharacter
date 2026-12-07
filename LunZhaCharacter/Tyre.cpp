#include <Windows.h>
#include <gl/glu.h>
#include <gl/gl.h>
#include "Tyre.h"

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
}

void Tyre::drawHairBun() {
    glPushMatrix();
    glColor3f(0.0f, 0.0f, 0.0f);
    gluSphere(quad, 0.45, 20, 20);
    glPopMatrix();
}

void Tyre::drawHairBunRibbonBand() {
    glPushMatrix();
    glColor3f(1.0f, 0.0f, 0.0f);
    glRotatef(-90.0f, 1.0f, 0.0f, 0.0f);
    gluCylinder(quad, 0.43, 0.37, 0.18, 30, 5);
    glPopMatrix();
}

void Tyre::drawCompleteHairBun() {
    // 1. Black Hair Bun
    drawHairBun();

    // 2. Red Ribbon Band around the bun
    glPushMatrix();
    glTranslatef(0.0f, -0.26f, 0.0f);
    drawHairBunRibbonBand();
    glPopMatrix();

    // 3. Ribbon Tails + Yellow Circular Dot on outer side (-Z)
    glPushMatrix();
    glTranslatef(0.0f, -0.17f, -0.43f);

    // Yellow Circular Dot
    glPushMatrix();
    glTranslatef(0.0f, 0.0f, -0.04f);
    glScalef(1.0f, 1.0f, 0.45f);
    glColor3f(1.0f, 0.85f, 0.0f);
    gluSphere(quad, 0.12, 20, 20);
    glPopMatrix();

    // Ribbon Tail 1
    glPushMatrix();
    glTranslatef(-0.06f, 0.0f, 0.0f);
    glRotatef(-14.0f, 0.0f, 0.0f, 1.0f);
    glRotatef(-4.0f, 1.0f, 0.0f, 0.0f);
    drawRectangle(1.0f, 0.0f, 0.0f, 0.13f, 0.70f);
    glPopMatrix();

    // Ribbon Tail 2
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
    GLfloat matteReset[]   = { 0.0f, 0.0f, 0.0f, 1.0f };

    glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, goldSpecular);
    glMaterialf(GL_FRONT_AND_BACK, GL_SHININESS, 95.0f);

    glColor3f(0.95f, 0.72f, 0.12f);
    glPushMatrix();

    float ringWidth = 1.80f;
    float outerRadius = 2.50f;
    float innerRadius = 1.55f;

    glTranslatef(0.0f, 0.0f, -ringWidth/ 2.0f);
    gluCylinder(quad, outerRadius, outerRadius, ringWidth, 48, 12);

    gluQuadricOrientation(quad, GLU_INSIDE);
    gluCylinder(quad, innerRadius, innerRadius, ringWidth, 48, 12);

    // Back side disk
    gluDisk(quad, innerRadius, outerRadius, 48, 4);

    // Front side disk
    gluQuadricOrientation(quad, GLU_OUTSIDE);
    glTranslatef(0.0f, 0.0f, ringWidth);
    gluDisk(quad, innerRadius, outerRadius, 48, 4);
    glPopMatrix();

    // Reset material back to matte
    glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, matteReset);
    glMaterialf(GL_FRONT_AND_BACK, GL_SHININESS, 0.0f);
}

void Tyre::draw(bool lineStyle) {
    if (lineStyle)
        gluQuadricDrawStyle(quad, GLU_LINE);
    else
        gluQuadricDrawStyle(quad, GLU_FILL);

    gluQuadricNormals(quad, GLU_SMOOTH);

    // LEFT HAIR BUN + RIBBON (-Z side)
    glPushMatrix();
    glTranslatef(0.0f, TYRE_CENTER_Y, TYRE_CENTER_Z);
    glRotatef(90.0f, 0.0f, 1.0f, 0.0f);

    glPushMatrix();
    glTranslatef(-1.25f, 2.45f, -0.85f);
    glRotatef(22.0f, 1.0f, 0.0f, 0.0f);
    drawCompleteHairBun();
    glPopMatrix();

    // RIGHT HAIR BUN + RIBBON (+Z side, mirrored)
    glPushMatrix();
    glTranslatef(-1.25f, 2.45f, 0.85f);
    glScalef(1.0f, 1.0f, -1.0f);
    glRotatef(22.0f, 1.0f, 0.0f, 0.0f);
    drawCompleteHairBun();
    glPopMatrix();

    // SHINY GOLD RING
    drawShinyRing();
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
