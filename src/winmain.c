#include <windows.h>
#include <gl/GL.h>
#include "utilities.h"

HWND hWnd;
HDC hDC;
HGLRC hRC;
HINSTANCE hInstance;

#ifndef TITLE
const char fsTitle[] = "Chicken up";
#else
const char fsTitle[] = TITLE;
#endif

#ifdef USE_MOUSE
#define LOWORD(l)           ((WORD)(((DWORD_PTR)(l)) & 0xffff))
#define HIWORD(l)           ((WORD)((((DWORD_PTR)(l)) >> 16) & 0xffff))

#define GET_X_LPARAM(lp)                        ((int)(short)LOWORD(lp))
#define GET_Y_LPARAM(lp)                        ((int)(short)HIWORD(lp))

void (*intro_mouse_moved)(ivec2) = NULL;
void (*intro_mouse_clicked)(bool) = NULL;

int top_mouse_y_shift;
#endif

BOOL done = FALSE;

LRESULT	CALLBACK WndProc(HWND, UINT, WPARAM, LPARAM);

GLvoid ReSizeGLScene(GLsizei width, GLsizei height) {
	extern ivec2 intro_resolution;
	if (height == 0)										// Prevent A Divide By Zero By
		height = 1;										// Making Height Equal One

	intro_resolution.x = width;
	intro_resolution.y = height;
}

int InitGL(GLvoid) {
	glShadeModel(GL_SMOOTH);							// Enable Smooth Shading
	glClearColor(0.0f, 0.0f, 0.0f, 1.f);				// Black Background
	glClearDepth(1.0f);									// Depth Buffer Setup
	glEnable(GL_BLEND);
	glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);  // imo the best "transparent" blending function.
	glHint(GL_PERSPECTIVE_CORRECTION_HINT, GL_NICEST);	// Really Nice Perspective Calculations
	glEnable(GL_DEPTH_TEST);
	glDepthFunc(GL_LEQUAL);
	glEnable(GL_MULTISAMPLE);
	initUtilities();									// init utilities and loads extensions
	initIntro();										// inits intro 
	wglSwapIntervalEXT(1);	
	return TRUE;										// Initialization Went OK
}

GLvoid KillGLWindow(GLvoid) {
	extern bool intro_fullscreen;
	if (intro_fullscreen) {
		ChangeDisplaySettings(NULL, 0);					// If So Switch Back To The Desktop
		ShowCursor(TRUE);								// Show Mouse Pointer
	}

	if (hRC) {
		wglMakeCurrent(NULL, NULL);
		wglDeleteContext(hRC);
		hRC = NULL;										// Set RC To NULL
	}

	if (hDC && !ReleaseDC(hWnd, hDC))					// Are We Able To Release The DC
		hDC = NULL;										// Set DC To NULL

	if (hWnd && !DestroyWindow(hWnd))					// Are We Able To Destroy The Window?
		hWnd = NULL;										// Set hWnd To NULL

	if (!UnregisterClass("knurz", hInstance))			// Are We Able To Unregister Class
		hInstance = NULL;									// Set hInstance To NULL
}

bool CreateGLWindow(char* title, int width, int height, int bits, bool fullscreenflag) {
	GLuint		PixelFormat;			// Holds The Results After Searching For A Match
	WNDCLASS	wc;						// Windows Class Structure
	DWORD		dwExStyle;				// Window Extended Style
	DWORD		dwStyle;				// Window Style
	RECT		WindowRect;				// Grabs Rectangle Upper Left / Lower Right Values
	long    retv;
	extern bool intro_fullscreen;
	extern ivec2 intro_resolution;

	(void)fullscreenflag;

	static	PIXELFORMATDESCRIPTOR pfd = {				// pfd Tells Windows How We Want Things To Be
		sizeof(PIXELFORMATDESCRIPTOR),				// Size Of This Pixel Format Descriptor
		1,											// Version Number
		PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER,							// Must Support Double Buffering
		PFD_TYPE_RGBA,								// Request An RGBA Format
		0,										// Select Our Color Depth
		0, 0, 0, 0, 0, 0,							// Color Bits Ignored
		0,											// No Alpha Buffer
		0,											// Shift Bit Ignored
		0,											// No Accumulation Buffer
		0, 0, 0, 0,									// Accumulation Bits Ignored
		32,											// 16Bit Z-Buffer (Depth Buffer)
		0,											// No Stencil Buffer
		0,											// No Auxiliary Buffer
		PFD_MAIN_PLANE,								// Main Drawing Layer
		0,											// Reserved
		0, 0, 0										// Layer Masks Ignored
	};

	WindowRect.left = (long)0;			// Set Left Value To 0
	WindowRect.right = (long)width;		// Set Right Value To Requested Width
	WindowRect.top = (long)0;				// Set Top Value To 0
	WindowRect.bottom = (long)height;		// Set Bottom Value To Requested Height


//	intro_fullscreen = fullscreenflag;			// Set The Global Fullscreen Flag

	hInstance = GetModuleHandle(NULL);				// Grab An Instance For Our Window
	wc.style = CS_HREDRAW | CS_VREDRAW | CS_OWNDC;	// Redraw On Size, And Own DC For Window.
	wc.lpfnWndProc = (WNDPROC)WndProc;					// WndProc Handles Messages
	wc.cbClsExtra = 0;									// No Extra Window Data
	wc.cbWndExtra = 0;									// No Extra Window Data
	wc.hInstance = hInstance;							// Set The Instance
	wc.hIcon = LoadIcon(NULL, IDI_WINLOGO);			// Load The Default Icon
	wc.hCursor = LoadCursor(NULL, IDC_ARROW);			// Load The Arrow Pointer
	wc.hbrBackground = NULL;									// No Background Required For GL
	wc.lpszMenuName = NULL;									// We Don't Want A Menu
	wc.lpszClassName = "knurz";								// Set The Class Name

	if (!RegisterClass(&wc))									// Attempt To Register The Window Class
		return FALSE;											// Return FALSE

	if (intro_fullscreen) {

		DEVMODE dmScreenSettings;								// Device Mode
		memset(&dmScreenSettings, 0, sizeof(dmScreenSettings));	// Makes Sure Memory's Cleared
		dmScreenSettings.dmSize = sizeof(DEVMODE);		// Size Of The Devmode Structure
		dmScreenSettings.dmPelsWidth = GetSystemMetrics(SM_CXSCREEN);
		dmScreenSettings.dmPelsHeight = GetSystemMetrics(SM_CYSCREEN);
		dmScreenSettings.dmBitsPerPel = bits;					// Selected Bits Per Pixel
		dmScreenSettings.dmFields = DM_BITSPERPEL | DM_PELSWIDTH | DM_PELSHEIGHT;

		WindowRect.right = (long)GetSystemMetrics(SM_CXSCREEN);
		WindowRect.bottom = (long)GetSystemMetrics(SM_CYSCREEN);
		// Try To Set Selected Mode And Get Results.  NOTE: CDS_FULLSCREEN Gets Rid Of Start Bar.
		if ((retv = ChangeDisplaySettings(&dmScreenSettings, CDS_FULLSCREEN)) != DISP_CHANGE_SUCCESSFUL) {
			switch (retv)
			{
			case DISP_CHANGE_BADDUALVIEW:
				MessageBoxA(NULL, "DISP_CHANGE_BADDUALVIEW", "ERROR", MB_OK | MB_ICONEXCLAMATION);
				break;
			case DISP_CHANGE_BADFLAGS:
				MessageBoxA(NULL, "DISP_CHANGE_BADFLAGS", "ERROR", MB_OK | MB_ICONEXCLAMATION);
				break;
			case DISP_CHANGE_BADMODE:
				MessageBoxA(NULL, "DISP_CHANGE_BADMODE", "ERROR", MB_OK | MB_ICONEXCLAMATION);
				break;
			case DISP_CHANGE_BADPARAM:
				MessageBoxA(NULL, "DISP_CHANGE_BADPARAM", "ERROR", MB_OK | MB_ICONEXCLAMATION);
				break;
			case DISP_CHANGE_FAILED:
				MessageBoxA(NULL, "DISP_CHANGE_FAILED", "ERROR", MB_OK | MB_ICONEXCLAMATION);
				break;
			case DISP_CHANGE_NOTUPDATED:
				MessageBoxA(NULL, "DISP_CHANGE_NOTUPDATED", "ERROR", MB_OK | MB_ICONEXCLAMATION);
				break;
			case DISP_CHANGE_RESTART:
				MessageBoxA(NULL, "DISP_CHANGE_RESTART", "ERROR", MB_OK | MB_ICONEXCLAMATION);
				break;
			}
			return FALSE;
		}

	}

	if (intro_fullscreen) {
		dwExStyle = WS_EX_APPWINDOW;								// Window Extended Style
		dwStyle = WS_POPUP | WS_CLIPSIBLINGS | WS_CLIPCHILDREN;
		ShowCursor(FALSE);										// Hide Mouse Pointer
	}
	else {
		dwExStyle = WS_EX_APPWINDOW | WS_EX_WINDOWEDGE;			// Window Extended Style
		dwStyle = WS_BORDER | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX;							// Windows Style
	}

	AdjustWindowRectEx(&WindowRect, dwStyle, FALSE, dwExStyle);		// Adjust Window To True Requested Size

																	// Create The Window
	if (!(hWnd = CreateWindowEx(dwExStyle,							// Extended Style For The Window
		"knurz",							// Class Name
		title,								// Window Title
		dwStyle |							// Defined Window Style
		WS_CLIPSIBLINGS |					// Required Window Style
		WS_CLIPCHILDREN,					// Required Window Style
		0, 0,								// Window Position
		WindowRect.right - WindowRect.left,	// Calculate Window Width
		WindowRect.bottom - WindowRect.top,	// Calculate Window Height
		NULL,								// No Parent Window
		NULL,								// No Menu
		hInstance,							// Instance
		NULL)))								// Dont Pass Anything To WM_CREATE
	{
		KillGLWindow();								// Reset The Display
		return FALSE;								// Return FALSE
	}

	if (!(hDC = GetDC(hWnd))) {
		KillGLWindow();								// Reset The Display
		return FALSE;								// Return FALSE
	}

	if (!(PixelFormat = ChoosePixelFormat(hDC, &pfd))) {
		KillGLWindow();								// Reset The Display
		return FALSE;								// Return FALSE
	}

	if (!SetPixelFormat(hDC, PixelFormat, &pfd)) {
		KillGLWindow();								// Reset The Display
		return FALSE;								// Return FALSE
	}

	if (!(hRC = wglCreateContext(hDC))) {
		KillGLWindow();								// Reset The Display
		return FALSE;								// Return FALSE
	}

	if (!wglMakeCurrent(hDC, hRC))					// Try To Activate The Rendering Context
		return FALSE;								// Return FALSE

	ShowWindow(hWnd, SW_SHOW);						// Show The Window
	SetForegroundWindow(hWnd);						// Slightly Higher Priority
	SetFocus(hWnd);									// Sets Keyboard Focus To The Window
	if (!intro_fullscreen)
		MoveWindow(hWnd, GetSystemMetrics(SM_CXSCREEN) / 2 - intro_resolution.width / 2, GetSystemMetrics(SM_CYSCREEN) / 2 - intro_resolution.height / 2, intro_resolution.width, intro_resolution.height, FALSE);
	ReSizeGLScene(width, height);					// Set Up Our Perspective GL Screen

	if (!InitGL()) {
		KillGLWindow();								// Reset The Display
		MessageBoxA(NULL, "OpenGL initalization failure. Check your gfx-driver.", "ERROR", MB_OK | MB_ICONEXCLAMATION);
		return FALSE;								// Return FALSE
	}

	return TRUE;									// Success
													// Success
}

LRESULT CALLBACK WndProc(HWND lhWnd,	UINT uMsg, WPARAM wParam, LPARAM lParam) {
	switch (uMsg)									// Check For Windows Messages
	{
#ifdef USE_MOUSE		
		case WM_MOUSEMOVE:
			intro_mouse_moved((ivec2){ .x = GET_X_LPARAM(lParam), .y = GET_Y_LPARAM(lParam) + top_mouse_y_shift });
			break;
		case WM_LBUTTONUP:
			intro_mouse_clicked(true);
			break;
		case WM_RBUTTONUP:
			intro_mouse_clicked(false);
			break;
#endif		
		case WM_SYSCOMMAND:
		{
			switch (wParam)
			{
			case SC_SCREENSAVE:
			case SC_MONITORPOWER:
				return 0;
			}
			break;
		}

		case WM_CLOSE:								// Did We Receive A Close Message?
		{
			PostQuitMessage(0);						// Send A Quit Message
			return 0;								// Jump Back
		}

		case WM_KEYDOWN:							// Is A Key Being Held Down?
		{
			if (wParam == VK_ESCAPE)
				done = true;
		}

		case WM_SIZE:								// Resize The OpenGL Window
		{
			ReSizeGLScene(LOWORD(lParam), HIWORD(lParam));  // LoWord=Width, HiWord=Height
			return 0;								// Jump Back
		}
	}

	// Pass All Unhandled Messages To DefWindowProc
	return DefWindowProc(lhWnd, uMsg, wParam, lParam);
}


int WINAPI WinMain(HINSTANCE lhInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow) {
    MSG msg;
    ULARGE_INTEGER liconvert;
	GLint gl_major, gl_minor;
	uint16_t	openGL_version = 0;
	double liCurrent, li_oldTime;
    FILETIME	ftCurrent;
	extern bool intro_fullscreen;
	extern ivec2 intro_resolution;
	extern double intro_seconds;

	hDC = NULL;
	hWnd = NULL;
	hRC = NULL;
	hInstance = lhInstance;

	(void)nCmdShow;
	(void)lpCmdLine;
	(void)hPrevInstance;

#ifdef NDEBUG
#ifndef FIXED_RESOLUTION
	// Ask The User Which Screen Mode They Prefer
	if (MessageBoxA(NULL, "Would You Like To Run In Fullscreen Mode?", "Start FullScreen?", MB_YESNO | MB_ICONQUESTION) == IDNO) {
		intro_fullscreen = false;							// Windowed Mode
	}
	else {
		intro_fullscreen = true;
		intro_resolution.x = GetSystemMetrics(SM_CXSCREEN);
		intro_resolution.y = GetSystemMetrics(SM_CYSCREEN);
	}
#endif
#endif	

	intro_fullscreen = false;

	// Create Our OpenGL Window
	if (!CreateGLWindow((char*)fsTitle, intro_resolution.x, intro_resolution.y, 32, intro_fullscreen))
		return 0;

	glGetIntegerv(GL_MAJOR_VERSION, &gl_major);
	glGetIntegerv(GL_MINOR_VERSION, &gl_minor);

	openGL_version = (uint16_t)(gl_major << 8) + (uint16_t)gl_minor;

	if (openGL_version < 0x0300) {
		MessageBoxA(NULL, "openGL3 or higher not found!\nCome on man, this is 10+ years old...", "6502 CPU detected!", MB_ICONEXCLAMATION);
		ExitProcess(1);
	}

	// SetTimer(hWnd, 1, 1000, NULL);                 // just to reset FPS Counter

	GetSystemTimeAsFileTime(&ftCurrent);
	liconvert.LowPart = ftCurrent.dwLowDateTime;
	liconvert.HighPart = ftCurrent.dwHighDateTime;
	li_oldTime = (double)liconvert.QuadPart / 10000;

	top_mouse_y_shift = GetSystemMetrics(SM_CYCAPTION) + GetSystemMetrics(SM_CYFRAME) + GetSystemMetrics(SM_CYBORDER);

	while (!done)									// Loop That Runs While done=FALSE
	{
		if (PeekMessage(&msg, NULL, 0, 0, PM_REMOVE))	// Is There A Message Waiting?
		{
			if (msg.message == WM_QUIT)				// Have We Received A Quit Message?
			{
				done = TRUE;							// If So done=TRUE
			}
			else									// If Not, Deal With Window Messages
			{
				TranslateMessage(&msg);				// Translate The Message
				DispatchMessage(&msg);				// Dispatch The Message
			}
		}
		else										// If There Are No Messages
		{
			GetSystemTimeAsFileTime(&ftCurrent);
			liconvert.LowPart = ftCurrent.dwLowDateTime;
			liconvert.HighPart = ftCurrent.dwHighDateTime;
			liCurrent = (double)liconvert.QuadPart / 10000;
			if (liCurrent - li_oldTime > 16) {
				glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
				renderIntro();
				Sleep(1);
				SwapBuffers(hDC);
				intro_seconds += (liCurrent - li_oldTime) / 1000.f;
				li_oldTime = liCurrent;
			}
		}
	}

	// Shutdown
	KillGLWindow();									// Kill The Window
	return (0);							// Exit The Program
}

void WinMainCRTStartup()
{
	ExitProcess(WinMain(GetModuleHandle(0), 0, 0, 0));
}
