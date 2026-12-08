#include <Windows.h>
#include <gl/GL.h>
#include <gl/GLU.h>
#include "Torso.h"
#include "Arms.h"
#include "Tyre.h"
#include "Spear.h"
#include "drawLegs.h"
#include "Fire.h"

#pragma comment (lib, "OpenGL32.lib")
#pragma comment (lib, "GLU32.lib")

#define WINDOW_TITLE "LunZha Character"

// Start in side view so the slouch is visible (character faces right)
const float START_ROTATE_Y = 90.0f;

float rotateX = 0.0f;
float rotateY = START_ROTATE_Y;

float leftShoulder = 0.0f;
float rightShoulder = 0.0f;

float leftElbow = 0.0f;
float rightElbow = 0.0f;

float rotation = 0.0f; 
bool running = true;

LRESULT WINAPI WindowProcedure(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
	switch (msg)
	{
	case WM_DESTROY:
		PostQuitMessage(0);
		break;

	case WM_KEYDOWN:

		if (wParam == VK_ESCAPE)
			PostQuitMessage(0);

		// Rotate character view
		if (wParam == VK_LEFT)
			rotateY -= 5.0f;

		if (wParam == VK_RIGHT)
			rotateY += 5.0f;

		if (wParam == VK_UP)
			rotateX -= 5.0f;

		if (wParam == VK_DOWN)
			rotateX += 5.0f;

		// Left shoulder (offset from the "hanging down" pose)
		if (wParam == 'Q')
			leftShoulder += 5.0f;

		if (wParam == 'A')
			leftShoulder -= 5.0f;

		// Right shoulder
		if (wParam == 'E')
			rightShoulder += 5.0f;

		if (wParam == 'D')
			rightShoulder -= 5.0f;

		// Left elbow
		if (wParam == 'Z')
			leftElbow += 5.0f;

		if (wParam == 'X')
			leftElbow -= 5.0f;

		// Right elbow
		if (wParam == 'C')
			rightElbow += 5.0f;

		if (wParam == 'V')
			rightElbow -= 5.0f;

		// Reset
		if (wParam == 'R')
		{
			rotateX = 0;
			rotateY = START_ROTATE_Y;
			leftShoulder = rightShoulder = 0;
			leftElbow = rightElbow = 0;
		}
		if (wParam == 'T')
			rotation -= 5.0f;

		if (wParam == 'G')
			rotation += 5.0f;

		if(wParam == 'B')
			running = false;

		if(wParam == 'Y')
			running = false;
			return 0;	

		break;
	}

	return DefWindowProc(hWnd, msg, wParam, lParam);
}
//--------------------------------------------------------------------

bool initPixelFormat(HDC hdc)
{
	PIXELFORMATDESCRIPTOR pfd;
	ZeroMemory(&pfd, sizeof(PIXELFORMATDESCRIPTOR));

	pfd.cAlphaBits = 8;
	pfd.cColorBits = 32;
	pfd.cDepthBits = 24;
	pfd.cStencilBits = 0;

	pfd.dwFlags = PFD_DOUBLEBUFFER | PFD_SUPPORT_OPENGL | PFD_DRAW_TO_WINDOW;

	pfd.iLayerType = PFD_MAIN_PLANE;
	pfd.iPixelType = PFD_TYPE_RGBA;
	pfd.nSize = sizeof(PIXELFORMATDESCRIPTOR);
	pfd.nVersion = 1;

	// choose pixel format returns the number most similar pixel format available
	int n = ChoosePixelFormat(hdc, &pfd);

	// set pixel format returns whether it sucessfully set the pixel format
	if (SetPixelFormat(hdc, n, &pfd))
	{
		return true;
	}
	else
	{
		return false;
	}
}
//--------------------------------------------------------------------

// Called from inside drawTorso(), at the base of the UPPER torso.
// The arms therefore inherit all three torso bends.
// Subtracting TOTAL_BEND cancels the bend so the arms hang straight down
// (gravity); the Q/A/E/D keys then add on top of that.
void drawUpperBody()
{
	drawLeftArm(leftShoulder - TOTAL_BEND, leftElbow);
	drawRightArm(rightShoulder - TOTAL_BEND, rightElbow);
}
//--------------------------------------------------------------------

void display()
{
	//--------------------------------
	//	OpenGL drawing
	//--------------------------------
	// Clear background
	glClearColor(0.15f, 0.15f, 0.15f, 1.0f);
	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

	glEnable(GL_DEPTH_TEST);

	// Projection
	glMatrixMode(GL_PROJECTION);
	glLoadIdentity();

	glOrtho(-6.0, 6.0, -4.5, 4.5, -20.0, 20.0);

	// Model View
	glMatrixMode(GL_MODELVIEW);
	glLoadIdentity();

	// Rotate character view
	glRotatef(rotateX, 1, 0, 0);
	glRotatef(rotateY, 0, 1, 0);

	// Centre the model on the screen (applied before the rotations)
	glTranslatef(0.0f, -0.3f, -1.4f);

	// Tyre: fixed in the hip frame, the slouched back leans against it
	glPushMatrix();
	//glTranslatef(0.0f, TYRE_CENTER_Y, TYRE_CENTER_Z);
	drawTyre();
	glPopMatrix();

	// 3-part slouching torso (+ arms through the callback)
	drawTorso(LOWER_BEND, MID_BEND, UPPER_BEND, drawUpperBody);

	glPushMatrix();
	glTranslatef(-2.6f, 0.2f, 1.2f);   
	drawSpear();
	glPopMatrix();

	drawLegs(1.0f);

	//--------------------------------
	//	End of OpenGL drawing
	//--------------------------------
}
//--------------------------------------------------------------------

int WINAPI WinMain(HINSTANCE hInst, HINSTANCE, LPSTR, int nCmdShow)
{
	WNDCLASSEX wc;
	ZeroMemory(&wc, sizeof(WNDCLASSEX));

	wc.cbSize = sizeof(WNDCLASSEX);
	wc.hInstance = GetModuleHandle(NULL);
	wc.lpfnWndProc = WindowProcedure;
	wc.lpszClassName = WINDOW_TITLE;
	wc.style = CS_HREDRAW | CS_VREDRAW;

	if (!RegisterClassEx(&wc)) return false;

	HWND hWnd = CreateWindow(WINDOW_TITLE, WINDOW_TITLE, WS_OVERLAPPEDWINDOW,
		CW_USEDEFAULT, CW_USEDEFAULT, 800, 600,
		NULL, NULL, wc.hInstance, NULL);

	//--------------------------------
	//	Initialize window for OpenGL
	//--------------------------------

	HDC hdc = GetDC(hWnd);

	//	initialize pixel format for the window
	initPixelFormat(hdc);

	//	get an openGL context
	HGLRC hglrc = wglCreateContext(hdc);

	//	make context current
	if (!wglMakeCurrent(hdc, hglrc)) return false;
	initTyreLighting();

	//--------------------------------
	//	End initialization
	//--------------------------------

	ShowWindow(hWnd, nCmdShow);

	MSG msg;
	ZeroMemory(&msg, sizeof(msg));

	while (true)
	{
		if (PeekMessage(&msg, NULL, 0, 0, PM_REMOVE))
		{
			if (msg.message == WM_QUIT) break;

			TranslateMessage(&msg);
			DispatchMessage(&msg);
		}

		display();

		SwapBuffers(hdc);
	}

	UnregisterClass(WINDOW_TITLE, wc.hInstance);

	return true;
}
//--------------------------------------------------------------------