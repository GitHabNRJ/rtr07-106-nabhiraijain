
//Win32 headers
#include<windows.h>
#include<mmsystem.h>   // MUSIC: MCI (mciSendString) - plays mp3
#include<string.h>
#include<stdio.h>
#include<stdlib.h>    //for exec

//OPENGBL Related Header Files
#include<gl/GL.h>
#include<gl/GLU.h>

#include "OGL.h"


//OPENGL Related libraries 
#pragma comment(lib,"opengl32.lib")     //preprocessor dirctories no semicolor
#pragma comment(lib,"glu32.lib")
#pragma comment(lib,"winmm.lib")        // MUSIC: mciSendString


//Macros  
#define WIN_WIDTH 800
#define WIN_HEIGHT 600


//Global function declaration
LRESULT CALLBACK WndProc(HWND, UINT, WPARAM, LPARAM);

// FullScreen Global  Variable declaration

BOOL gbFullScreen = FALSE;
HWND ghwnd = NULL;
DWORD dwstyle;
WINDOWPLACEMENT wpprev;
RECT rect;


//Variables related to File I/O
char gszlogfileName[] = "log.txt";
FILE* gpfile = NULL;

//Active window related variable 
BOOL gbActiveWindow = FALSE;

//Exit Key Press related 
BOOL gbEscapeKeyPressed = FALSE;


//OPENGL Related Global variables 
HDC ghdc = NULL;
HGLRC ghrc = NULL;

//Animation related variables
//gfProgress is the progress of the letter currently being drawn:
//0.0 (outside the screen, grey) to 1.0 (in place, tricolor)
GLfloat gfProgress = 0.0f;

//Time based animation (independent of frame rate)
DWORD gdwStartTime = 0;
float gfElapsed = 0.0f;        //seconds since animation started
#define LETTER_DURATION 5.0f   //seconds each letter takes to travel to its place
#define LETTER_DELAY    3.0f   //seconds between start of one letter and the next

//Progress (0..1, eased) of the letter with the given index (B=0,H=1,A=2,R=3,A=4,T=5)
float letterProgress(int index)
{
	float p = (gfElapsed - index * LETTER_DELAY) / LETTER_DURATION;
	if (p < 0.0f) p = 0.0f;
	if (p > 1.0f) p = 1.0f;
	return p * p * (3.0f - 2.0f * p);   //smooth start and stop
}

//Starting offsets (outside of the screen) of every letter; letters move linearly to (0,0)
#define B_START_X   (-3.0f)
#define B_START_Y   ( 0.0f)
#define H_START_X   (-2.5f)
#define H_START_Y   ( 2.5f)
#define A1_START_X  (-2.5f)
#define A1_START_Y  (-2.5f)
#define R_START_X   ( 2.5f)
#define R_START_Y   ( 2.5f)
#define A2_START_X  ( 2.5f)
#define A2_START_Y  (-2.5f)
#define T_START_X   ( 3.0f)
#define T_START_Y   ( 0.0f)


//MUSIC related functions
//PlaySound only supports .wav, so the .mp3 is played through MCI (mpegvideo).
//The file name is Hindi, so it is written with \u escapes (safe whatever the source encoding is)
//and the wide (W) MCI API is used. Keep the .mp3 in the same folder as the .exe.
#define MUSIC_FILE_NAME L"अब तुम्हारे हवाले वतन साथियों पेट्रोटिक गीत.mp3"

BOOL gbMusicOpened = FALSE;

void initMusic(void)
{
	wchar_t szPath[MAX_PATH + 1];
	wchar_t szCmd[MAX_PATH + 128];
	wchar_t* pSlash = NULL;

	//Folder of the running exe (so it works wherever the program is started from)
	if (GetModuleFileNameW(NULL, szPath, MAX_PATH) == 0)
	{
		return;
	}
	pSlash = wcsrchr(szPath, L'\\');
	if (pSlash == NULL)
	{
		return;
	}
	*(pSlash + 1) = L'\0';

	if (wcslen(szPath) + wcslen(MUSIC_FILE_NAME) >= MAX_PATH)
	{
		return;
	}
	wcscat(szPath, MUSIC_FILE_NAME);

	//Open the file
	swprintf(szCmd, MAX_PATH + 128, L"open \"%s\" type mpegvideo alias bgmusic", szPath);
	if (mciSendStringW(szCmd, NULL, 0, NULL) != 0)
	{
		if (gpfile)
			fprintf(gpfile, "MUSIC: could not open mp3 file\n");
		return;
	}
	gbMusicOpened = TRUE;

	//Play in a loop; returns immediately
	if (mciSendStringW(L"play bgmusic repeat", NULL, 0, NULL) != 0 && gpfile)
	{
		fprintf(gpfile, "MUSIC: could not play mp3 file\n");
	}
}

void stopMusic(void)
{
	if (gbMusicOpened == TRUE)
	{
		mciSendStringW(L"stop bgmusic", NULL, 0, NULL);
		mciSendStringW(L"close bgmusic", NULL, 0, NULL);
		gbMusicOpened = FALSE;
	}
}


//Entry Point Function
int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpszCmdLine, int iCmdShow)
{
	
	//Function delcaration 
	int initialize(void);
	void display(void);
	void update(void);
	void uninitialize();
	void drawLetterB();
	void drawLetterH();
	void drawLetterAL();
	void drawLetterR();
	void drawLetterAR();
	void drawLetterT();

	//variable declarations
	WNDCLASSEX wndclass;
	HWND hwnd;
	MSG msg;
	TCHAR szAppName[] = TEXT("RTR6.0");
	BOOL bdone = FALSE;





	//code
    //Create Log File 
	gpfile = fopen(gszlogfileName, "w");

	if (gpfile == NULL)
	{
		MessageBox(HWND_DESKTOP,TEXT("lOG File Creation Failed"),TEXT("File I/O Error"),MB_OK);
		exit(0);      
	}
	else
	{
		fprintf(gpfile,"Program Started Successfully:\n");
        
	}

	//int xPos = (GetSystemMetrics(SM_CXSCREEN) - rect.right) / 2;
	//int yPos = (GetSystemMetrics(SM_CYSCREEN) - rect.bottom) / 2;

	wndclass.cbSize = sizeof(WNDCLASSEX);
	wndclass.style = CS_HREDRAW | CS_VREDRAW| CS_OWNDC;

	wndclass.cbClsExtra = 0;
	wndclass.cbWndExtra = 0;
	wndclass.lpfnWndProc = WndProc;


	wndclass.hInstance = hInstance;
	wndclass.hbrBackground =(HBRUSH)GetStockObject(WHITE_BRUSH);
	wndclass.hIcon = LoadIcon(hInstance, MAKEINTRESOURCE(MYICON));
    wndclass.hCursor = LoadCursor(NULL, IDC_ARROW);
	wndclass.lpszClassName = szAppName;
	wndclass.lpszMenuName = NULL;
	wndclass.hIconSm =LoadIcon(hInstance, MAKEINTRESOURCE(MYICON));

	//Registration of window class
	RegisterClassEx(&wndclass);

	//Create window
	hwnd = CreateWindowEx(
		WS_EX_APPWINDOW,
		szAppName,
		TEXT("Nabhirai Jain OpenGL  Dynamic BHARAT"),
		WS_OVERLAPPEDWINDOW|WS_CLIPCHILDREN|WS_CLIPSIBLINGS|WS_VISIBLE,
        //X-coordinate 
		//Y-Coordinate
	
		CW_USEDEFAULT,
		CW_USEDEFAULT,
		

		WIN_WIDTH,
        WIN_HEIGHT,
		NULL,
		NULL,
		hInstance,
		NULL);

	ghwnd = hwnd;

	//if (NULL == hwnd) {
		//MessageBox(NULL,Text"Window Not Created"),Text("Error"),0);
		//exit(0);
	//}//end of if block

	ShowWindow(hwnd,iCmdShow);

	//Paint the backgrount of the window 

	UpdateWindow(hwnd);

	


  //Initialize 
	int result =initialize();
	if (result != 0)
	{
		fprintf(gpfile, "Innitialize function failed:\n");
		DestroyWindow(hwnd);
		hwnd = NULL;

	}
	else
	{
		fprintf(gpfile, "Initialize funtion() completed successfully:\n");
	}
	
	//Set this window as Forgrount & Active window 
	SetForegroundWindow(hwnd);
	SetFocus(hwnd);



//Game Loop 
	while (bdone == FALSE)
	{
		if (PeekMessage(&msg, NULL, 0, 0,PM_REMOVE))
		{
			if (msg.message == WM_QUIT)
			{
				bdone = TRUE;
			}
			else
			{
				TranslateMessage(&msg);
				DispatchMessage(&msg);
			}//else closed
		
		}//end of if peakMesage

		else
		{
			
			if (gbActiveWindow == TRUE)
			{
				if (gbEscapeKeyPressed == TRUE)
				{
					bdone = TRUE;
				}
				display();
				update();
			}
			//Render

	

		}//end of else 

	}//end of While Game loop

	//uninitialize 

	uninitialize();

return((int)msg.wParam);

}//end of WinMain
	
	//callback Function
	//WINDOW Procedure

	LRESULT CALLBACK WndProc(HWND hwnd, UINT iMsg, WPARAM wParam, LPARAM lParam)
	{
	//function prototype declaration 
		void togglefullscreen(void);
		void resize(int, int);
		void uninitialize(void);


		switch (iMsg)
		{
		case WM_CREATE:
			ZeroMemory((void*)&wpprev, sizeof(WINDOWPLACEMENT));
			wpprev.length = sizeof(WINDOWPLACEMENT);
			break;
		case WM_SETFOCUS:
			gbActiveWindow = TRUE;
			break;

		case WM_KILLFOCUS:
			gbActiveWindow = FALSE;
			break;
		
		case WM_ERASEBKGND:
			return(0);

		case WM_SIZE:
		
			resize(
				LOWORD(lParam),
				HIWORD(lParam)
			);

			break;

		case WM_KEYDOWN:
			switch (wParam)
			{
			case VK_ESCAPE:
				gbEscapeKeyPressed = TRUE;
				break;

			default:
				break;
			}
			break;



		case WM_CHAR:
			switch (wParam)
			{
			case 'F':
			case 'f':
				
				if (gbFullScreen == FALSE)
				{
					togglefullscreen();
					gbFullScreen = TRUE;
				}
				else
				{
					togglefullscreen();
					gbFullScreen = FALSE;
				}


				break;

			default:
				break;

			}
			break;

		case WM_CLOSE:
			uninitialize();
			break;

		case WM_DESTROY:
			PostQuitMessage(0);
			break;

		default:
			break;
		}
	return(DefWindowProc(hwnd, iMsg, wParam, lParam));
}//end of WndProc

	
	//Stub functions
	void togglefullscreen(void)  //camel Notation
	{

		//Local Variable declarations 
		MONITORINFO mi;

		//code
		if (gbFullScreen == FALSE)
		{
			dwstyle = GetWindowLong(ghwnd, GWL_STYLE);

			if (dwstyle & WS_OVERLAPPEDWINDOW)
			{

				ZeroMemory((void*)&mi, sizeof(MONITORINFO));
				mi.cbSize = sizeof(MONITORINFO);
				
				if (GetWindowPlacement(ghwnd, &wpprev) && GetMonitorInfo(MonitorFromWindow(ghwnd,MONITORINFOF_PRIMARY), &mi))
				{
					SetWindowLong(ghwnd,GWL_STYLE,dwstyle & ~WS_OVERLAPPEDWINDOW);
					
					SetWindowPos(ghwnd, HWND_TOP, mi.rcMonitor.left, mi.rcMonitor.top, mi.rcMonitor.right - mi.rcMonitor.left, mi.rcMonitor.bottom - mi.rcMonitor.top,SWP_NOZORDER | SWP_FRAMECHANGED);


				}
			}
			ShowCursor(FALSE);
		}
		else
		{
			SetWindowPlacement(ghwnd,&wpprev);
			SetWindowLong(ghwnd,GWL_STYLE,dwstyle | WS_OVERLAPPEDWINDOW);    // | matlab add karte ho
			SetWindowPos(ghwnd, HWND_TOP, 0, 0, 0, 0,SWP_NOMOVE|SWP_NOSIZE|SWP_NOOWNERZORDER|SWP_NOZORDER|SWP_FRAMECHANGED);

			ShowCursor(TRUE);
		}


    }//end of ToggleFullScreen



	int initialize(void)

	{
		//variable declarations 
		PIXELFORMATDESCRIPTOR pfd;
		int iPixedlFormatIndex = 0;

		//function declaration
		void printGLInfo(void);
		void resize(int, int);

		//code
	   //PIXELFORMATDESCRIPTOR INNITIALIZATION 
		ZeroMemory((void*)&pfd, sizeof(PIXELFORMATDESCRIPTOR));
		pfd.nSize = sizeof(PIXELFORMATDESCRIPTOR);
		pfd.nVersion = 1;
		pfd.dwFlags = PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER;
		pfd.iPixelType = PFD_TYPE_RGBA;
		pfd.cColorBits = 32;
		pfd.cRedBits = 8; 
		pfd.cGreenBits = 8;
		pfd.cBlueBits = 8;
		pfd.cAlphaBits = 8;
		
		//Get DC 
		ghdc = GetDC(ghwnd);
		if (ghdc == NULL)
		{
			fprintf(gpfile, "Get DC Function Failed:\n");
			return(-1);
        }

//Get Matching pixel format index using hdc & pfd 

		iPixedlFormatIndex = ChoosePixelFormat(ghdc, &pfd);
		if (iPixedlFormatIndex == 0)
		{
			fprintf(gpfile, "ChoosePixelFormat Failed:\n");
			return(-2);
		}

		//Select the pixel format of foundIndex 
		if (SetPixelFormat(ghdc, iPixedlFormatIndex, &pfd) == FALSE)
		{
			fprintf(gpfile, "SetPixelFormat Failed:\n");
			return(-3);
		}



		//Create Rendering Context using hdc,pfd and PixelFormatIndex & choosen pixel format index 
		ghrc = wglCreateContext(ghdc);
		if (ghrc == NULL)
		{
            fprintf(gpfile, "wglCreateContext Failed:\n");
			return(-4);
        }
		//make this rendering Context as Current Context 
		if (wglMakeCurrent(ghdc, ghrc) == FALSE)
		{
			fprintf(gpfile, "wglMakeCurrent Failed:\n");
			return(-5);
        }

		//Print GL Info
		printGLInfo();

		//From Here Onwards OpenGL Code starts 
		//Tell OPENGL to choose the colour to clear the screen 
		glClearColor(0.0f, 0.0f, 0.0f, 1.0f);


		//WarmUp resize 
		resize(WIN_WIDTH, WIN_HEIGHT);

		//MUSIC: start background music (loops until stopMusic)
		initMusic();

		return 0;

	}

	void printGLInfo(void)
	{

		//code
		//print Open GL Information 

		fprintf(gpfile,"OPENGL Information: \n");
		fprintf(gpfile,"**********************\n");
		
		fprintf(gpfile, "OpenGL Vender : %s\n",glGetString(GL_RENDER));
		fprintf(gpfile, "OpenGL Renderer : %s\n", glGetString(GL_RENDERER));
		fprintf(gpfile, "OpenGL Version : %s\n", glGetString(GL_VERSION));

		
	    fprintf(gpfile, "**********************\n");


      }

	void resize(int width, int height)
	{
		//code

		//if height by accident become 0 or less than 0 then make height 1
		if (height <= 0)
		{
			height = 1;
		}

		//set the ViewPort
		glViewport(0, 0, (GLsizei)width, (GLsizei)height);
		//Set Matrix Projection Mode 
		glMatrixMode(GL_PROJECTION);
		//Set ToIdentity Matrix 
		glLoadIdentity();


		//Do Perspective Projection 
		gluPerspective(45.0f,
			(GLfloat)width /
			(GLfloat)height,
			0.1f,
			100.0f);
		
	} 

	void display(void)
	{
		//variable declarations
		GLfloat rem = 0.0f;

		//code
	   
		//Clear OpenGL Buffers
		glClear(GL_COLOR_BUFFER_BIT);


		


		//SetMatrixToModuleViewMode
		glMatrixMode(GL_MODELVIEW);

		///Set ToIdentity Matrix 
		glLoadIdentity();

		//Translate triangle backwards by z
		glTranslatef(0.0f, 0.0f, -3.0f);

	

		//B : Left to Right (center)
		glPushMatrix();
		gfProgress = letterProgress(0); rem = 1.0f - gfProgress;
		glTranslatef(B_START_X * rem, B_START_Y * rem, 0.0f);
		drawLetterB();
		glPopMatrix();

		//H : Left Top corner to center
		glPushMatrix();
		gfProgress = letterProgress(1); rem = 1.0f - gfProgress;
		glTranslatef(H_START_X * rem, H_START_Y * rem, 0.0f);
		drawLetterH();
		glPopMatrix();

		//A : Left Bottom corner to center
		glPushMatrix();
		gfProgress = letterProgress(2); rem = 1.0f - gfProgress;
		glTranslatef(A1_START_X * rem, A1_START_Y * rem, 0.0f);
		drawLetterAL();
		glPopMatrix();

		//R : Right Top corner to center
		glPushMatrix();
		gfProgress = letterProgress(3); rem = 1.0f - gfProgress;
		glTranslatef(R_START_X * rem, R_START_Y * rem, 0.0f);
		drawLetterR();
		glPopMatrix();

		//A : Right Bottom corner to center
		glPushMatrix();
		gfProgress = letterProgress(4); rem = 1.0f - gfProgress;
		glTranslatef(A2_START_X * rem, A2_START_Y * rem, 0.0f);
		drawLetterAR();
		glPopMatrix();

		//T : Right to Left (center)
		glPushMatrix();
		gfProgress = letterProgress(5); rem = 1.0f - gfProgress;
		glTranslatef(T_START_X * rem, T_START_Y * rem, 0.0f);
		drawLetterT();
		glPopMatrix();



		//Swap the buffers
		SwapBuffers(ghdc);

	}

	//Letters start in Grey and blend to their real colors as they reach their place.
	//All glColor3f calls inside the drawLetterX() functions are routed through letterColor().
	void letterColor(float r, float g, float b)
	{
		const float grey = 0.5f;
		glColor3f(grey + (r - grey) * gfProgress,
				  grey + (g - grey) * gfProgress,
				  grey + (b - grey) * gfProgress);
	}
	#define glColor3f(r, g, b) letterColor((float)(r), (float)(g), (float)(b))

	void drawLetterT()
	{

	
		glBegin(GL_QUADS); //Top Rect 

		glColor3f(1.0f, 0.6f, 0.0f);   //Saffron
		glVertex2f(1.04f, 0.5f);
		glVertex2f(1.04f, 0.46f);
		glVertex2f(1.44f, 0.46f);
		glVertex2f(1.44f, 0.5f);
		glEnd();


		glBegin(GL_QUADS); //Right Bottom small rect 

		glColor3f(0.0, 1.0, 0.0); // Green color
		glVertex2f(1.22f, -0.5);
		glVertex2f(1.22f, -0.51);
		glVertex2f(1.30f, -0.51f);
		glVertex2f(1.30f, -0.5f);
		glEnd();



        glBegin(GL_QUADS);

		glColor3f(1.0f, 0.6f, 0.0f);   //Saffron
		glVertex2f(1.24f, 0.5f);

		glColor3f(1.0, 1.0, 1.0); // White
		glVertex2f(1.24f, 0.0f);
		glVertex2f(1.28f, 0.0f);

		glColor3f(1.0f, 0.6f, 0.0f);   //Saffron
		glVertex2f(1.28f, 0.5f);
		
        glColor3f(1.0, 1.0, 1.0); // White color
		
		glVertex2f(1.24f, 0.0f);

		glColor3f(0.0, 1.0, 0.0); // Green
		glVertex2f(1.24f, -0.5f);
		glVertex2f(1.28f, -0.5f);

		glColor3f(1.0, 1.0, 1.0); // White color
		glVertex2f(1.28f, 0.0f);

		glEnd();



	}
	void drawLetterB() 
	
	{
		glBegin(GL_QUADS); //MiddleRect

		glColor3f(1.0, 1.0, 1.0); // White color
        glVertex2f(-1.0f, 0.015f);
        glVertex2f(-1.0f, -0.015f);
        glVertex2f(-0.70f, -0.015f);
        glVertex2f(-0.70f, 0.015f);

		glEnd();


		glBegin(GL_QUADS);  //Left Rect
		
		glColor3f(1.0f, 0.6f, 0.0f);   //Saffron
		glVertex2f(-1.0f, 0.5f);


		glColor3f(1.0, 1.0, 1.0); // White color
		glVertex2f(-1.0f, 0.0f);
		glVertex2f(-0.96f, 0.0f);


		glColor3f(1.0f, 0.6f, 0.0f);   //Saffron
		glVertex2f(-0.96f, 0.5f);


		glColor3f(1.0, 1.0, 1.0); // White color
		glVertex2f(-1.0f, 0.0f);


        glColor3f(0.0, 1.0, 0.0); // Green color
        glVertex2f(-1.0f, -0.5f);
		
		glColor3f(0.0, 1.0, 0.0); // Green color
        glVertex2f(-0.96f,-0.5f);

		glColor3f(1.0, 1.0, 1.0); // White color
		glVertex2f(-0.96f, 0.0f);
		
		glEnd();


		glBegin(GL_QUADS);   //Right Rect
		
		glColor3f(1.0f, 0.6f, 0.0f);   //Saffron
		glVertex2f(-0.70f, 0.5f);

		glColor3f(1.0, 1.0, 1.0); // White color
		glVertex2f(-0.70f, 0.0f);

		glColor3f(1.0, 1.0, 1.0); // White color
		glVertex2f(-0.68f, 0.0f);


		glColor3f(1.0f, 0.6f, 0.0f);   //Saffron
		glVertex2f(-0.68f, 0.5f);


		glColor3f(1.0, 1.0, 1.0); // White color
		glVertex2f(-0.70f, 0.0f);


		glColor3f(0.0, 1.0, 0.0); // Green color
		glVertex2f(-0.70f, -0.5f);

		glColor3f(0.0, 1.0, 0.0); // Green color
        glVertex2f(-0.68f, -0.5f);

		glColor3f(1.0, 1.0, 1.0); // White color
		glVertex2f(-0.68f, 0.0f);

		
		glEnd();

		

		glBegin(GL_QUADS);   //Top Rect


		glColor3f(1.0f, 0.6f, 0.0f);   //Saffron

		glVertex2f(-0.68f, 0.50f);
		glVertex2f(-1.05f, 0.50f);
		glVertex2f(-1.05f, 0.48f);
		glVertex2f(-0.68f, 0.48f);
		glEnd();


		glBegin(GL_QUADS);  //Bottom Rect

		glColor3f(0.0, 1.0, 0.0); // Green color

		glVertex2f(-0.68f, -0.50f);
		glVertex2f(-1.05f, -0.50f);
		glVertex2f(-1.05f, -0.48f);
		glVertex2f(-0.68f, -0.48f);
		glEnd();


	}


	void drawLetterH() 
	{

		glBegin(GL_QUADS); //Middle Rect

		glColor3f(1.0, 1.0, 1.0); // White color
		glVertex2f(-0.55f, 0.015f);
		glVertex2f(-0.55f, -0.015f);
		glVertex2f(-0.35f, -0.015f);
		glVertex2f(-0.35f, 0.015f);
		glEnd();


		glBegin(GL_QUADS); //Left Top small rect 

		glColor3f(1.0f, 0.6f, 0.0f);   //Saffron
		glVertex2f(-0.56f, 0.5);
		glVertex2f(-0.56f, 0.51);
		glVertex2f(-0.50f, 0.51f);
		glVertex2f(-0.50f, 0.5f);
		glEnd();

		glBegin(GL_QUADS); //Left Bottom small rect 

		glColor3f(0.0, 1.0, 0.0); // Green color
		glVertex2f(-0.56f, -0.5);
		glVertex2f(-0.56f, -0.51);
		glVertex2f(-0.50f, -0.51f);
		glVertex2f(-0.50f, -0.5f);
		glEnd();



		glBegin(GL_QUADS);  //Left Rect

		glColor3f(1.0f, 0.6f, 0.0f);   //Saffron
		glVertex2f(-0.55f,0.5f);

		glColor3f(1.0, 1.0, 1.0); // White color
		glVertex2f(-0.55f, 0.0f);
		glVertex2f(-0.51f, 0.0f);
	
		glColor3f(1.0f, 0.6f, 0.0f);   //Saffron
		glVertex2f(-0.51f,0.5f);


		glColor3f(1.0, 1.0, 1.0); // White color
		glVertex2f(-0.55f, 0.0f);

		glColor3f(0.0, 1.0, 0.0); // Green color
		glVertex2f(-0.55f, -0.5f);

		glColor3f(0.0, 1.0, 0.0); // Green color
		glVertex2f(-0.51f, -0.5f);

		glColor3f(1.0, 1.0, 1.0); // White color
		glVertex2f(-0.51f, 0.0f);

		glEnd();


		glBegin(GL_QUADS); //Right Top small rect 

		glColor3f(1.0f, 0.6f, 0.0f);   //Saffron
		glVertex2f(-0.36f, 0.5);
		glVertex2f(-0.36f, 0.51);
		glVertex2f(-0.30f, 0.51f);
		glVertex2f(-0.30f, 0.5f);
		glEnd();

		glBegin(GL_QUADS); //Right Bottom small rect 

		glColor3f(0.0, 1.0, 0.0); // Green color
		glVertex2f(-0.36f, -0.5);
		glVertex2f(-0.36f, -0.51);
		glVertex2f(-0.30f, -0.51f);
		glVertex2f(-0.30f, -0.5f);
		glEnd();


		glBegin(GL_QUADS); //Right Rect

		glColor3f(1.0f, 0.6f, 0.0f);   //Saffron
		glVertex2f(-0.35f,0.5f);

	
		glColor3f(1.0, 1.0, 1.0); // White color
		glVertex2f(-0.35f, 0.0f);
		
		glColor3f(1.0, 1.0, 1.0); // White color
		glVertex2f(-0.31f, 0.0f);

		glColor3f(1.0f, 0.6f, 0.0f);   //Saffron
		glVertex2f(-0.31f,0.5f);


		glColor3f(1.0, 1.0, 1.0); // White color
		glVertex2f(-0.35f, 0.0f);

		glColor3f(0.0, 1.0, 0.0); // Green color
		glVertex2f(-0.35f, -0.5f);

		glColor3f(0.0, 1.0, 0.0); // Green color
		glVertex2f(-0.31f, -0.5f);

		glColor3f(1.0, 1.0, 1.0); // White color
		glVertex2f(-0.31f, 0.0f);


		glEnd();

		

	}

	void drawLetterAL()
	{


		glBegin(GL_QUADS);

		glColor3f(1.0, 1.0, 1.0); // White color
		glVertex2f(0.03f, 0.015f);
		glVertex2f(-0.19f, 0.015f);
		glVertex2f(-0.19f, -0.015f);
		glVertex2f(0.03f, -0.015f);
		glEnd();


		glBegin(GL_QUADS);   //Top Rect 

		glColor3f(1.0f, 0.6f, 0.0f);   //Saffron

		glVertex2f(0.03f, 0.5f);
		glVertex2f(-0.19f, 0.5f);
		glVertex2f(-0.19f, 0.46f);
		glVertex2f(0.03f, 0.46f);
		glEnd();


		glBegin(GL_QUADS); //Left Bottom small rect 

		glColor3f(0.0, 1.0, 0.0); // Green color
		glVertex2f(-0.20f, -0.5);
		glVertex2f(-0.20f, -0.51);
		glVertex2f(-0.14f, -0.51f);
		glVertex2f(-0.14f, -0.5f);
		glEnd();



		glBegin(GL_QUADS);  //Left Rect

		glColor3f(1.0f, 0.6f, 0.0f);   //Saffron
		glVertex2f(-0.19f, 0.5f);

		glColor3f(1.0, 1.0, 1.0); // White color
		glVertex2f(-0.19f, 0.0f);

		glColor3f(1.0, 1.0, 1.0); // White color
		glVertex2f(-0.15f, 0.0f);

		glColor3f(1.0f, 0.6f, 0.0f);   //Saffron
		glVertex2f(-0.15f, 0.5f);


		glColor3f(1.0, 1.0, 1.0); // White color
		glVertex2f(-0.19f, 0.0f);


		glColor3f(0.0, 1.0, 0.0); // Green color
		glVertex2f(-0.19f, -0.5f);


		glColor3f(0.0, 1.0, 0.0); // Green color
		glVertex2f(-0.15f, -0.5f);

		glColor3f(1.0, 1.0, 1.0); // White color
		glVertex2f(-0.15f, 0.0f);

		glEnd();

		glBegin(GL_QUADS); //Right Bottom small rect 

		glColor3f(0.0, 1.0, 0.0); // Green color
		glVertex2f(-0.02f, -0.5);
		glVertex2f(-0.02f, -0.51);
		glVertex2f(0.04f, -0.51f);
		glVertex2f(0.04f, -0.5f);
		glEnd();


		glBegin(GL_QUADS); //Right Rect

		glColor3f(1.0f, 0.6f, 0.0f);   //Saffron
		glVertex2f(-0.01f, 0.5f);

		glColor3f(1.0, 1.0, 1.0); // White color
		glVertex2f(-0.01f, 0.0f);

		glColor3f(1.0, 1.0, 1.0); // White color
		glVertex2f(0.03f, 0.0f);


		glColor3f(1.0f, 0.6f, 0.0f);   //Saffron
		glVertex2f(0.03f, 0.5f);


		glColor3f(1.0, 1.0, 1.0); // White color
		glVertex2f(-0.01f, 0.0f);

		glColor3f(0.0, 1.0, 0.0); // Green color
		glVertex2f(-0.01f, -0.5f);

		glColor3f(0.0, 1.0, 0.0); // Green color
        glVertex2f(0.03f, -0.5f);

		
		glColor3f(1.0, 1.0, 1.0); // White color
		glVertex2f(0.03f, 0.0f);

		glEnd();




		


	}
	void drawLetterR()

	{

		glBegin(GL_QUADS); //Left Bottom small rect 

		glColor3f(0.0, 1.0, 0.0); // Green color
		glVertex2f(0.16f, -0.5);
		glVertex2f(0.16f, -0.51);
		glVertex2f(0.24f, -0.51f);
		glVertex2f(0.24f, -0.5f);
		glEnd();


		glBegin(GL_QUADS);  //Left Rect

		glColor3f(1.0f, 0.6f, 0.0f);   //Saffron
		glVertex2f(0.18f, 0.5f);

		glColor3f(1.0, 1.0, 1.0); // White color
		glVertex2f(0.18f, 0.0f);
		
		glColor3f(1.0, 1.0, 1.0); // White color
		glVertex2f(0.22f, 0.0f);

		glColor3f(1.0f, 0.6f, 0.0f);   //Saffron
		glVertex2f(0.22f, 0.5f);

		glColor3f(1.0, 1.0, 1.0); // White color
		glVertex2f(0.18f, 0.0f);



		glColor3f(0.0, 1.0, 0.0); // Green color
		glVertex2f(0.18f, -0.5f);
		glVertex2f(0.22f, -0.5f);

		glColor3f(1.0, 1.0, 1.0); // White color
		glVertex2f(0.22f, 0.0f);


		glEnd();

		glBegin(GL_QUADS);  //TOP Rect 

		glColor3f(1.0f, 0.6f, 0.0f);   //Saffron
		glVertex2f(0.49f, 0.5f);
		glVertex2f(0.16f, 0.5f);
		glVertex2f(0.16f, 0.48f);

		glVertex2f(0.49f, 0.48f);

		glEnd();


		glBegin(GL_QUADS);  //Middle Rect 

		glColor3f(1.0, 1.0, 1.0); // White color

		glVertex2f(0.45f, 0.015f);
		glVertex2f(0.18f, 0.015f);
		glVertex2f(0.18f, -0.015f);
		glVertex2f(0.45f, -0.015f);
		glEnd();



		glBegin(GL_QUADS);  //Right rect

		glColor3f(1.0f, 0.6f, 0.0f);   //Saffron
		glVertex2f(0.44f, 0.5f);

		glColor3f(1.0, 1.0, 1.0); // White color
		glVertex2f(0.44f, -0.015f);
		glVertex2f(0.49f, -0.015);

        glColor3f(1.0f, 0.6f, 0.0f);   //Saffron
		glVertex2f(0.49f, 0.5f);
		glEnd();


		glBegin(GL_QUADS); //Right Bottom small rect 

		glColor3f(0.0, 1.0, 0.0); // Green color
		glVertex2f(0.43f, -0.5);
		glVertex2f(0.43f, -0.51);
		glVertex2f(0.51f, -0.51f);
		glVertex2f(0.51f, -0.5f);
		glEnd();

      glBegin(GL_QUADS);

		glColor3f(1.0, 1.0, 1.0); // White color
		glVertex2f(0.26f, -0.015f);

		glColor3f(0.0, 1.0, 0.0); // Green color
		glVertex2f(0.49f, -0.5f);

		glColor3f(0.0, 1.0, 0.0); // Green color
		glVertex2f(0.45f, -0.5f);

		glColor3f(1.0, 1.0, 1.0); // White color

		glVertex2f(0.21f, -0.015f);
		glEnd();


}

	void drawLetterAR()
	{

		glColor3f(1.0, 1.0, 1.0); // White color
		glBegin(GL_QUADS);//Middle Rect

		glVertex2f(0.89f, 0.015f);
		glVertex2f(0.65f, 0.015f);
		glVertex2f(0.65f, -0.015f);
		glVertex2f(0.89f, -0.015f);
		glEnd();


		glBegin(GL_QUADS); //Top Rect 
		glColor3f(1.0f, 0.6f, 0.0f);   //Saffron
		glVertex2f(0.89f, 0.5f);
		glVertex2f(0.65f, 0.5f);
		glVertex2f(0.65f, 0.46f);
		glVertex2f(0.89f, 0.46f);
		glEnd();

		glBegin(GL_QUADS); //Left Bottom small rect 

		glColor3f(0.0, 1.0, 0.0); // Green color
		glVertex2f(0.64f, -0.5);
		glVertex2f(0.64f, -0.51);
		glVertex2f(0.70f, -0.51f);
		glVertex2f(0.70f, -0.5f);
		glEnd();


		glBegin(GL_QUADS);  //Left Rect

		glColor3f(1.0f, 0.6f, 0.0f);   //Saffron
		glVertex2f(0.65f, 0.5f);

		glColor3f(1.0, 1.0, 1.0); // White color
		glVertex2f(0.65f, 0.0f);
		glVertex2f(0.69f, 0.0f);

		glColor3f(1.0f, 0.6f, 0.0f);   //Saffron
		glVertex2f(0.69f, 0.5f);




		glColor3f(1.0, 1.0, 1.0); // White color
		glVertex2f(0.65f, 0.0f);

		glColor3f(0.0, 1.0, 0.0); // Green color
		glVertex2f(0.65f, -0.5f);
		glVertex2f(0.69f, -0.5f);


		glColor3f(1.0, 1.0, 1.0); // White color
		glVertex2f(0.69f, 0.0f);
		glEnd();



		glBegin(GL_QUADS); //Right Bottom small rect 

		glColor3f(0.0, 1.0, 0.0); // Green color
		glVertex2f(0.83f, -0.5);
		glVertex2f(0.83f, -0.51);
		glVertex2f(0.90f, -0.51f);
		glVertex2f(0.90f, -0.5f);
		glEnd();

		glBegin(GL_QUADS); //Right Rect 

		glColor3f(1.0f, 0.6f, 0.0f);   //Saffron
		glVertex2f(0.84f, 0.5f);

		glColor3f(1.0, 1.0, 1.0); // White color
		glVertex2f(0.84f, 0.0f);


		glColor3f(1.0, 1.0, 1.0); // White color
		glVertex2f(0.89f, 0.0f);


		glColor3f(1.0f, 0.6f, 0.0f);   //Saffron
		glVertex2f(0.89f, 0.5f);


		glColor3f(1.0, 1.0, 1.0); // White color
		glVertex2f(0.84f, 0.0f);

		glColor3f(0.0, 1.0, 0.0); // Green color
		glVertex2f(0.84f, -0.5f);
		glVertex2f(0.89f, -0.5f);

		glColor3f(1.0, 1.0, 1.0); // White color
		glVertex2f(0.89f, 0.0f);
		glEnd();








	

	
	


	


		
	}

	


	#undef glColor3f   //end of letter drawing section

	void update(void)
	{
		//code
		if (gdwStartTime == 0)
		{
			gdwStartTime = GetTickCount();
		}
		gfElapsed = (GetTickCount() - gdwStartTime) / 1000.0f;

	}

	void uninitialize(void)
	{
		//Function declaration 
		void togglefullscreen(void);

		//code
		//MUSIC: stop background music
		stopMusic();

		//If User is exiting in FullScreent than restore the FullScreen back to Normal 

		if (gbFullScreen == TRUE)
		{
			togglefullscreen();
			gbFullScreen = FALSE;
		}


		//make hdc as current context by Releasing Rendering context as Current Context 
		if (wglGetCurrentContext()==ghrc)
		{
			wglMakeCurrent(NULL, NULL);
		}

		//Delete the Rendering Context
		if (ghrc)
		{
			wglDeleteContext(ghrc);
			ghrc = NULL;
		}

		//Release the DC 
		
			if (ghdc)
			{
				ReleaseDC(ghwnd, ghdc);
				ghdc = NULL;
			}

			//Destroy Window
			if (ghwnd)
			{
				DestroyWindow(ghwnd);
			}
		//close the file 
		if (gpfile)
		{
			fprintf(gpfile, "Program Terminated Successfully:\n");

			fclose(gpfile);
			gpfile = NULL;

		}
	
	
	}


