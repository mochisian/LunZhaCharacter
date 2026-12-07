#pragma once

#include <Windows.h>
#include <gl/GL.h>
#include <gl/GLU.h>

class Spear {
public:
    Spear();
    ~Spear();

    void draw();

private:
    GLUquadric* quad;

    void drawShaft();
    void drawCollarAndTassel();
    void drawFlameBlade();
    void drawButtCap();
};

void drawSpear();
