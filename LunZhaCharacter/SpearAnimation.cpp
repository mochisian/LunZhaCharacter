#include "SpearAnimation.h"
#include <cmath>

namespace {
    constexpr float pi = 3.14159265f;
    float currentSeconds = 0.0f;
    float attackStartTime = -10.0f; 
    constexpr float attackDuration = 0.6f;
}

namespace SpearAnimation
{
    void reset()
    {
        currentSeconds = 0.0f;
        attackStartTime = -10.0f;
    }

    void update(float seconds)
    {
        currentSeconds = seconds;
    }

    void triggerAttack()
    {
        // Only start a new attack if the previous one has finished
        if (currentSeconds - attackStartTime >= attackDuration)
        {
            attackStartTime = currentSeconds;
        }
    }

    float getAttackProgress()
    {
        float elapsed = currentSeconds - attackStartTime;
        if (elapsed >= 0.0f && elapsed < attackDuration)
        {
            return std::sin((elapsed / attackDuration) * pi);
        }
        return 0.0f;
    }

    void applyTransform()
    {
        float thrustCurve = getAttackProgress();

        if (thrustCurve > 0.0f)
        {
            float progress = (currentSeconds - attackStartTime) / attackDuration;
            float thrustZ = thrustCurve * 2.8f;
            float liftY = thrustCurve * 0.3f;
            float attackPitch = thrustCurve * 85.0f;
            float drillSpin = progress * 360.0f;

            glTranslatef(0.0f, liftY, thrustZ);
            glRotatef(attackPitch, 1.0f, 0.0f, 0.0f);
            glRotatef(drillSpin, 0.0f, 1.0f, 0.0f);
        }
        else
        {
            float hoverY = std::sin(currentSeconds * 2.5f) * 0.18f;
            float tiltX = std::sin(currentSeconds * 1.8f) * 5.0f;
            float spinY = currentSeconds * 45.0f;

            glTranslatef(0.0f, hoverY, 0.0f);
            glRotatef(tiltX, 1.0f, 0.0f, 0.0f);
            glRotatef(spinY, 0.0f, 1.0f, 0.0f);
        }
    }
}