#pragma once

namespace RollingAnimation
{
    void toggleRoll();
    void reset();
    void update(float seconds);
    float blend(float standing, float tucked);
    float cameraZ();
    float cameraY();
    void beginRoll(float centreY, float centreZ);
    void endRoll(float centreZ);
}
