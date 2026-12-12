#include "RollingAnimation.h"
#include <Windows.h>
#include <gl/GL.h>
#include <cmath>
#include "Spear.h"

// the leg renderer reads these values when drawing each hip and knee
float rollTuck = 0.0f;
bool resetKnees = false;

namespace RollingAnimation
{
    constexpr float pi = 3.14159265f;
    constexpr float wheelRadius = 2.15f;
    constexpr float turnSeconds = 1.65f;
    constexpr float foldSeconds = 0.55f;
    constexpr float groundY = -4.10f;
    constexpr float travel = 2.0f * pi * wheelRadius;

    float smooth(float t)
    {
        return t * t * (3 - 2 * t);
    }

    float blend(float start, float end)
    {
        return start + (end - start) * rollTuck;
    }

    struct Roll
    {
        bool requested = false;
        bool turning = false;
        bool atFarEnd = false;
        float fold = 0;
        float phase = 0;
        float position = 0;

        void update(float dt)
        {
            // finish the current revolution before standing up
            if (turning)
            {
                phase += dt / turnSeconds;
                if (phase >= 1.0f)
                {
                    atFarEnd = !atFarEnd;
                    phase = 0;
                    turning = requested;
                }
                float progress = smooth(phase);
                position = atFarEnd ? 1.0f - progress : progress;
            }
            else if (requested)
            {
                fold += dt / foldSeconds;
                if (fold >= 1)
                {
                    fold = 1;
                    turning = true;
                }
            }
            else
            {
                fold -= dt / foldSeconds;
                if (fold < 0) fold = 0;
            }
            rollTuck = smooth(fold);
        }
    };

    static Roll roll;

    void toggleRoll()
    {
        roll.requested = !roll.requested;
    }

    void reset()
    {
        roll = Roll();
        rollTuck = 0;
        resetKnees = true;
    }

    void update(float seconds)
    {
        roll.update(seconds);
    }

    float cameraZ()
    {
        const float distance = travel * roll.position;
        return distance + (2.85f - 0.42f * distance) * rollTuck;
    }

    float cameraY()
    {
        return -1.95f * rollTuck;
    }

    void beginRoll(float centreY, float centreZ)
    {
        const float distance = travel * roll.position;
        // same radius for rotation and travel, one circumference per turn
        glPushMatrix();
        glTranslatef(0, blend(centreY, groundY + wheelRadius), distance);
        glRotatef(360 * roll.position, 1, 0, 0);
        glTranslatef(0, -centreY, -centreZ);
    }

    void endRoll(float centreZ)
    {
        glPopMatrix();

        // leave the prop at its starting position
        glPushMatrix();
        glTranslatef(-2.6f, 0.2f, 1.2f - centreZ);
        //drawSpear();
        glPopMatrix();
    }
}
