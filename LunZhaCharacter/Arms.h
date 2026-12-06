#pragma once

// side: -1 = left arm (x < 0), +1 = right arm (x > 0). Used so the fingers curl towards the body.
void drawArm(float shoulderAngle,
    float elbowAngle,
    float side);

void drawLeftArm(float shoulderAngle,
    float elbowAngle);

void drawRightArm(float shoulderAngle,
    float elbowAngle);

void drawHand(float side);
void drawBracelet();