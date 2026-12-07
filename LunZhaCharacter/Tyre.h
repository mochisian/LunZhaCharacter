#pragma once

#include <Windows.h>
#include <gl/GL.h>
#include <gl/GLU.h>
const float TYRE_CENTER_Y = 0.55f;
const float TYRE_CENTER_Z = 1.65f;

class Tyre {
public:
    Tyre();
    ~Tyre();

    void initLighting();
    void draw(bool lineStyle = false);

private:
    GLUquadric* quad;

    // Primitive & Part Helpers
    void drawRectangle(float r, float g, float b, float w, float h);
    void drawHairBun();
    void drawHairBunRibbonBand();
    void drawCompleteHairBun();
    void drawShinyRing();
};

void initTyreLighting();
void drawTyre();
