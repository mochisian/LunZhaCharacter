#pragma once

// Call once after making the OpenGL context current.
bool initLegs();

// Call each frame with elapsed time in seconds and the model-view matrix active.
void drawLegs(float seconds);

// Call before releasing the OpenGL context.
void freeLegs();
