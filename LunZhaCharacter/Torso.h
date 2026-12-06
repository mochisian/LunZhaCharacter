#pragma once

// ---- Slouch pose (degrees, forward bend about the X axis) ----
const float LOWER_BEND = 30.0f;   // waist / abdomen
const float MID_BEND = 35.0f;   // chest / ribs
const float UPPER_BEND = 40.0f;   // shoulders / upper back
const float TOTAL_BEND = LOWER_BEND + MID_BEND + UPPER_BEND;   // 105 deg (> 90)

// Shoulder height measured inside the UPPER torso's local frame
const float SHOULDER_Y = 0.7f;

// Draws the 3-part torso. drawUpperBody is called while the matrix is at the
// base of the upper torso, so anything drawn there (arms, head...) follows the bend.
void drawTorso(float lowerBend, float midBend, float upperBend,
    void (*drawUpperBody)() = 0);
