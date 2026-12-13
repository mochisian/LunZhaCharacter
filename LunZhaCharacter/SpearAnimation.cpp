#include "SpearAnimation.h"
#include <cmath>

namespace {
    constexpr float pi = 3.14159265f;
    float currentSeconds = 0.0f;
    float attackStartTime = -10.0f; 
    constexpr float attackDuration = 0.75f;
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
        if (elapsed < 0.0f || elapsed >= attackDuration)
            return 0.0f;

        float p = elapsed / attackDuration; // 0.0 to 1.0

        if (p < 0.25f)
        {
            //pull back
            float t = p / 0.25f;
            return -0.35f * std::sin(t * pi);
        }
        else if (p < 0.55f)
        {
            //lunge
            float t = (p - 0.25f) / 0.30f;
            return std::sin(t * (pi * 0.5f));
        }
        else
        {
            //recovery
            float t = (p - 0.55f) / 0.45f;
            return std::cos(t * (pi * 0.5f));
        }
    }

    void applyTransform()
    {
        float elapsed = currentSeconds - attackStartTime;
        if (elapsed >= 0.0f && elapsed < attackDuration)
        {
            float progress = elapsed / attackDuration;
            float strike = getAttackProgress(); //negative on pull back

            float thrustZ = (strike < 0.0f) ? (strike * 2.5f) : (strike * 3.4f);        //pull back slight
            float liftY = std::abs(strike) * 0.35f;
            float attackPitch = (strike < 0.0f) ? (strike * 35.0f) : (strike * 88.0f);
            float drillSpin = progress * 720.0f; //double up the speed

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