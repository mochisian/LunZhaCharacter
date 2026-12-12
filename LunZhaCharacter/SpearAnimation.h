#pragma once
#include <Windows.h>
#include <gl/GL.h>
#include <gl/GLU.h>

namespace SpearAnimation
{
    void reset();
    void update(float seconds);
    void triggerAttack();
    float getAttackProgress();
    void applyTransform();
}