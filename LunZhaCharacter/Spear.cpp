#include "Spear.h"
#include "SpearAnimation.h"

static Spear* g_spearInstance = nullptr;
extern int polygonCount;

Spear::Spear() {
    quad = nullptr;
}

Spear::~Spear() {
    if (quad != nullptr) {
        gluDeleteQuadric(quad);
        quad = nullptr;
    }
}

void Spear::drawShaft() {
    // 1. Long crimson pole (y = -3.2 to +2.3)
    glColor3f(0.65f, 0.08f, 0.08f);
    glPushMatrix();
    glTranslatef(0.0f, -3.2f, 0.0f);
    glRotatef(-90.0f, 1.0f, 0.0f, 0.0f);
    gluCylinder(quad, 0.075, 0.075, 5.5, 20, 4);
    polygonCount += 20 * 4;     //80
    glPopMatrix();

    // 2. Simple gold middle grip ring (y = -0.3)
    glColor3f(0.95f, 0.72f, 0.12f);
    glPushMatrix();
    glTranslatef(0.0f, -0.3f, 0.0f);
    glRotatef(-90.0f, 1.0f, 0.0f, 0.0f);
    gluCylinder(quad, 0.09, 0.09, 0.15, 20, 2);
    polygonCount += 20 * 2;     //40
    glPopMatrix();
}

void Spear::drawCollarAndTassel() {
    // 1. Gold guard sphere (y = 2.30)
    glColor3f(0.95f, 0.72f, 0.12f);
    glPushMatrix();
    glTranslatef(0.0f, 2.30f, 0.0f);
    glScalef(1.0f, 0.6f, 1.0f);
    gluSphere(quad, 0.16, 16, 12);
    polygonCount += 16 * 12;        //192
    glPopMatrix();

    // 2. Simple flared red tassel cone hanging below the guard (y = 2.28 down to 1.68)
    glColor3f(0.90f, 0.08f, 0.08f);
    glPushMatrix();
    glTranslatef(0.0f, 2.28f, 0.0f);
    glRotatef(90.0f, 1.0f, 0.0f, 0.0f);
    gluCylinder(quad, 0.09, 0.22, 0.60, 20, 4);
    polygonCount += 20 * 4;     //80
    glPopMatrix();
}

void Spear::drawFlameBlade() {
    // Shiny silver blade made from a flattened cone + base sphere (y = 2.35 to 3.95)
    GLfloat bladeSpec[] = { 1.0f, 1.0f, 1.0f, 1.0f };
    GLfloat matteSpec[] = { 0.0f, 0.0f, 0.0f, 1.0f };
    glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, bladeSpec);
    glMaterialf(GL_FRONT_AND_BACK, GL_SHININESS, 100.0f);

    glColor3f(0.85f, 0.88f, 0.92f);
    glPushMatrix();
    glTranslatef(0.0f, 2.35f, 0.0f);
    glScalef(1.0f, 1.0f, 0.28f); // Flatten along Z into a sharp blade profile
    glRotatef(-90.0f, 1.0f, 0.0f, 0.0f);
    gluCylinder(quad, 0.22, 0.0, 1.60, 20, 4); // Tapered spearhead tip
    polygonCount += 20 * 4;     //80
    glPopMatrix();

    glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, matteSpec);
    glMaterialf(GL_FRONT_AND_BACK, GL_SHININESS, 0.0f);
}

void Spear::drawButtCap() {
    // Pointed gold bottom cap (y = -3.2 down to -3.6)
    glColor3f(0.95f, 0.72f, 0.12f);
    glPushMatrix();
    glTranslatef(0.0f, -3.2f, 0.0f);
    glRotatef(90.0f, 1.0f, 0.0f, 0.0f);
    gluCylinder(quad, 0.09, 0.0, 0.40, 16, 2);
    polygonCount += 16 * 2;     //32
    glPopMatrix();
}

void Spear::draw() {
    if (quad == nullptr) {
        quad = gluNewQuadric();
    }
    gluQuadricDrawStyle(quad, GLU_FILL);
    gluQuadricNormals(quad, GLU_SMOOTH);

    glPushMatrix();
    SpearAnimation::applyTransform(); 
    drawShaft();
    drawCollarAndTassel();
    drawFlameBlade();
    drawButtCap();
    glPopMatrix();
}

void drawSpear() {
    if (g_spearInstance == nullptr) {
        g_spearInstance = new Spear();
    }
    g_spearInstance->draw();
}