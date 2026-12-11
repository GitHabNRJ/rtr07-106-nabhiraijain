
//Win32 headers
#include<windows.h>
#include<stdio.h>
#include<stdlib.h>    //for exec
#include<math.h>

//OPENGBL Related Header Files
#include<gl/GL.h>
#include<gl/GLU.h>

#include "OGL.h"


//OPENGL Related libraries 
#pragma comment(lib,"opengl32.lib")     //preprocessor dirctories no semicolor
#pragma comment(lib,"glu32.lib")


//Macros  
#define WIN_WIDTH 800
#define WIN_HEIGHT 600
#define M_PI 3.1415926f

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
float gFlameTime = 0.0f;
float gAspect = 1.3333f;

//Active window related variable 
BOOL gbActiveWindow = FALSE;

//Exit Key Press related 
BOOL gbEscapeKeyPressed = FALSE;


//OPENGL Related Global variables 
HDC ghdc = NULL;
HGLRC ghrc = NULL;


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
	void drawFighterPlane();
	void drawCircle(float centerX, float centerY, float radius, int numSegments);
	void drawFlame();
	void drawFilledCircle(float, float, float, int);
	void drawInsignia(float, float, float);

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
		TEXT("Nabhirai Jain OpenGL  DYNAMIC BHARAT "),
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
		gAspect = (float)width / (float)height;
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
		//code
		float i, angle;


		GLint circle_points = 100;
		//gluOrtho2D(-300, 300, -200, 200);
        //Clear OpenGL Buffers
		glClear(GL_COLOR_BUFFER_BIT);
        //SetMatrixToModuleViewMode
		glMatrixMode(GL_PROJECTION);
		
		///Set ToIdentity Matrix 
		glLoadIdentity();
		//glTranslatef(0.0f, -1.0f, 0.0f);
		//Translate triangle backwards by z
	//	glColor3f(0.7, 0.7, 0.7);
		//drawCircle(-0.2f, 0.0f, 0.30f, 1050);
       //glColor3f(1.0f, 1.0f, 0.0f);
		//drawLetterB();
	    //drawLetterH();
		//drawLetterAL();
		//drawLetterR();
		//drawLetterAR();

		//drawLetterT();
		drawFlame();
		drawFighterPlane();
		drawInsignia(0.05f, 0.0f, 0.07f);


		//Swap the buffers
		SwapBuffers(ghdc);

	}

	void drawFighterPlane()
	{

		glBegin(GL_QUADS);

		glColor3f(0.4f, 0.4f, 0.4f);
		glVertex2f(-0.5f, 0.1f);
        glVertex2f(-0.5f, -0.1f);
		glVertex2f(0.5f, -0.1f);
		glVertex2f(0.5f, 0.1f);

		glEnd();

		glBegin(GL_QUADS);  //Outer rect

		glColor3f(0.5f, 0.5f, 0.5f);
		glVertex2f(-0.65f, 0.05f);
		glVertex2f(-0.65f, -0.05f);
		glVertex2f(-0.5f, -0.05f);
		glVertex2f(-0.5f, 0.05f);


		glEnd();

		glBegin(GL_QUADS);  //Small Outer rect

		glColor3f(0.4f, 0.4f, 0.4f);
		glVertex2f(-0.68f, 0.03f);
		glVertex2f(-0.68f, -0.03f);
		glVertex2f(-0.65f, -0.03f);
		glVertex2f(-0.65f, 0.03f);


		glEnd();


		glBegin(GL_QUADS); //Back Top small tail

		glColor3f(0.4f, 0.4f, 0.4f);
		glVertex2f(-0.63f, 0.05f);
		glVertex2f(-0.75f, 0.3f);
		glVertex2f(-0.63f, 0.3f);
		glVertex2f(-0.55f, 0.05f);

		glEnd();

		glBegin(GL_QUADS); //Back Top Big tail

		glColor3f(0.5f, 0.5f, 0.5f);
		glVertex2f(-0.35f, 0.1f);
		glVertex2f(-0.65f, 0.4f);
		glVertex2f(-0.35f, 0.4f);
		glVertex2f(0.20f, 0.1f);

		glEnd();

		glBegin(GL_QUADS); //Indian Flat

		glColor3f(1.0f, 0.6f, 0.0f);   //Saffron
		glVertex2f(0.20f, 0.1f);

		glColor3f(0.0, 1.0, 0.0); // Green
		glVertex2f(-0.58f, 0.38f);
		glVertex2f(-0.50f, 0.30f);

		glColor3f(1.0f, 0.6f, 0.0f);   //Saffron
		glVertex2f(0.20f, 0.1f);

		glEnd();

		


		glBegin(GL_QUADS); //Back Rect on Top Big tail

		glColor3f(0.35f, 0.35f, 0.35f);
		glVertex2f(-0.66f, 0.42f);
		glVertex2f(-0.66f, 0.4f);
		glVertex2f(-0.34f, 0.4f);
		glVertex2f(-0.34f, 0.42f);

		glEnd();

		


		glBegin(GL_QUADS); //Back Rect on Bottom Big tail

		glColor3f(0.35f, 0.35f, 0.35f);
		glVertex2f(-0.66f, -0.4f);
		glVertex2f(-0.66f, -0.42f);
		glVertex2f(-0.34f, -0.42f);
		glVertex2f(-0.34f, -0.40f);

		glEnd();



		glBegin(GL_QUADS); //Back Bottom Big tail

		glColor3f(0.5f, 0.5f, 0.5f);
		glVertex2f(-0.35f, -0.1f);
		glVertex2f(-0.65f, -0.4f);
		glVertex2f(-0.35f, -0.4f);
		glVertex2f(0.20f, -0.1f);

		glEnd();



		glBegin(GL_QUADS); //Bak Bottom small tail 

		glColor3f(0.4f, 0.4f, 0.4f);
		glVertex2f(-0.63f, -0.05f);
		glVertex2f(-0.75f, -0.3f);
		glVertex2f(-0.63f, -0.3f);
		glVertex2f(-0.55f, -0.05f);

		glEnd();



		glBegin(GL_TRIANGLES);
		glColor3f(0.4f, 0.4f, 0.4f);
		glVertex2f(0.5f, 0.1f);
		glVertex2f(0.5f, -0.1f);
        glVertex2f(0.8f, 0.0f);
		glEnd();


		glBegin(GL_TRIANGLES);
		glColor3f(0.7, 0.7, 0.7);
	
		glVertex2f(0.65f, -0.052f);
		glVertex2f(0.65f, 0.052f);
		glVertex2f(0.8f, 0.0f);
		glEnd();

		glBegin(GL_TRIANGLES);

		glColor3f(0.7, 0.7, 0.7);

		glVertex2f(0.45f, 0.025f);
		glVertex2f(0.45f, -0.025f);
		glVertex2f(0.6f, 0.0f);
		glEnd();

		




	}

	void drawCircle(float cx, float cy, float r, int num_segments)
	{
		glBegin(GL_TRIANGLE_FAN);
		int i;



		for (i = 0; i < num_segments; i++)
		{

			float theta = (1.0f * M_PI * i) / num_segments;


			float x = r * cosf(theta); // calculate the x component
			float y = r * sinf(theta); // calculate the y component



			glVertex2f(x + cx, y + cy); // output vertex



		}

		glEnd();

	}


	void drawLetterT()
	{

	
		glBegin(GL_QUADS); //Top Rect 

	
		glVertex2f(1.04f, 0.5f);
		glVertex2f(1.04f, 0.46f);
		glVertex2f(1.44f, 0.46f);
		glVertex2f(1.44f, 0.5f);
		glEnd();



        glBegin(GL_QUADS);

		
		glVertex2f(1.24f, 0.5f);

		
		glVertex2f(1.24f, 0.0f);
		glVertex2f(1.28f, 0.0f);

		glVertex2f(1.28f, 0.5f);
		
      
		glVertex2f(1.24f, 0.0f);

		
		glVertex2f(1.24f, -0.5f);
		glVertex2f(1.28f, -0.5f);

		glVertex2f(1.28f, 0.0f);

		glEnd();



	}
	void drawLetterB() 
	
	{
		glBegin(GL_QUADS); //MiddleRect

		
        glVertex2f(-1.0f, 0.015f);
        glVertex2f(-1.0f, -0.015f);
        glVertex2f(-0.70f, -0.015f);
        glVertex2f(-0.70f, 0.015f);

		glEnd();


		glBegin(GL_QUADS);  //Left Rect
		
		glVertex2f(-1.0f, 0.5f);



		glVertex2f(-1.0f, 0.0f);
		glVertex2f(-0.96f, 0.0f);


	
		glVertex2f(-0.96f, 0.5f);


	
		glVertex2f(-1.0f, 0.0f);


        glVertex2f(-1.0f, -0.5f);
	
        glVertex2f(-0.96f,-0.5f);

		glVertex2f(-0.96f, 0.0f);
		
		glEnd();


		glBegin(GL_QUADS);   //Right Rect

		glVertex2f(-0.70f, 0.5f);


		glVertex2f(-0.70f, 0.0f);

	
		glVertex2f(-0.68f, 0.0f);


		glVertex2f(-0.68f, 0.5f);


	
		glVertex2f(-0.70f, 0.0f);



		glVertex2f(-0.70f, -0.5f);

        glVertex2f(-0.68f, -0.5f);

		glVertex2f(-0.68f, 0.0f);

		
		glEnd();

		

		glBegin(GL_QUADS);   //Top Rect


	

		glVertex2f(-0.68f, 0.50f);
		glVertex2f(-1.05f, 0.50f);
		glVertex2f(-1.05f, 0.48f);
		glVertex2f(-0.68f, 0.48f);
		glEnd();


		glBegin(GL_QUADS);  //Bottom Rect


		glVertex2f(-0.68f, -0.50f);
		glVertex2f(-1.05f, -0.50f);
		glVertex2f(-1.05f, -0.48f);
		glVertex2f(-0.68f, -0.48f);
		glEnd();


	}


	void drawLetterH() 
	{

		glBegin(GL_QUADS); //Middle Rect

	
		glVertex2f(-0.55f, 0.015f);
		glVertex2f(-0.55f, -0.015f);
		glVertex2f(-0.35f, -0.015f);
		glVertex2f(-0.35f, 0.015f);
		glEnd();


		glBegin(GL_QUADS);  //Left Rect

	
		glVertex2f(-0.55f, 0.5f);

		glVertex2f(-0.55f, 0.0f);
		glVertex2f(-0.51f, 0.0f);

	
		glVertex2f(-0.51f, 0.5f);


		glVertex2f(-0.55f, 0.0f);

		glVertex2f(-0.55f, -0.5f);

		glVertex2f(-0.51f, -0.5f);

		glVertex2f(-0.51f, 0.0f);

		glEnd();

		glBegin(GL_QUADS); //Right Rect

	
		glVertex2f(-0.35f, 0.5f);


		glVertex2f(-0.35f, 0.0f);

		glVertex2f(-0.31f, 0.0f);

		glVertex2f(-0.31f, 0.5f);



		glVertex2f(-0.35f, 0.0f);

		glVertex2f(-0.35f, -0.5f);

	
		glVertex2f(-0.31f, -0.5f);

		glVertex2f(-0.31f, 0.0f);


		glEnd();

		

	}

	void drawLetterAL()
	{


		glBegin(GL_QUADS);


		glVertex2f(0.03f, 0.015f);
		glVertex2f(-0.19f, 0.015f);
		glVertex2f(-0.19f, -0.015f);
		glVertex2f(0.03f, -0.015f);
		glEnd();


		glBegin(GL_QUADS);   //Top Rect 

	

		glVertex2f(0.03f, 0.5f);
		glVertex2f(-0.19f, 0.5f);
		glVertex2f(-0.19f, 0.46f);
		glVertex2f(0.03f, 0.46f);
		glEnd();



		glBegin(GL_QUADS);  //Left Rect


		glVertex2f(-0.19f, 0.5f);

	
		glVertex2f(-0.19f, 0.0f);

		glVertex2f(-0.15f, 0.0f);

		glVertex2f(-0.15f, 0.5f);



		glVertex2f(-0.19f, 0.0f);



		glVertex2f(-0.19f, -0.5f);



		glVertex2f(-0.15f, -0.5f);

	
		glVertex2f(-0.15f, 0.0f);

		glEnd();

		glBegin(GL_QUADS); //Right Rect


		glVertex2f(-0.01f, 0.5f);

	
		glVertex2f(-0.01f, 0.0f);

	
		glVertex2f(0.03f, 0.0f);


		glVertex2f(0.03f, 0.5f);


	
		glVertex2f(-0.01f, 0.0f);


		glVertex2f(-0.01f, -0.5f);

        glVertex2f(0.03f, -0.5f);


		glVertex2f(0.03f, 0.0f);

		glEnd();




		


	}
	void drawLetterR()

	{

	


		glBegin(GL_QUADS);  //Left Rect

	
		glVertex2f(0.18f, 0.5f);


		glVertex2f(0.18f, 0.0f);
		

		glVertex2f(0.22f, 0.0f);


		glVertex2f(0.22f, 0.5f);

		glVertex2f(0.18f, 0.0f);



	
		glVertex2f(0.18f, -0.5f);
		glVertex2f(0.22f, -0.5f);


		glVertex2f(0.22f, 0.0f);


		glEnd();

		glBegin(GL_QUADS);  //TOP Rect 

	
		glVertex2f(0.49f, 0.5f);
		glVertex2f(0.16f, 0.5f);
		glVertex2f(0.16f, 0.48f);

		glVertex2f(0.49f, 0.48f);

		glEnd();


		glBegin(GL_QUADS);  //Middle Rect 



		glVertex2f(0.45f, 0.015f);
		glVertex2f(0.18f, 0.015f);
		glVertex2f(0.18f, -0.015f);
		glVertex2f(0.45f, -0.015f);
		glEnd();



		glBegin(GL_QUADS);  //Right rect


		glVertex2f(0.44f, 0.5f);


		glVertex2f(0.44f, -0.015f);
		glVertex2f(0.49f, -0.015);

  
		glVertex2f(0.49f, 0.5f);
		glEnd();


      glBegin(GL_QUADS);


		glVertex2f(0.26f, -0.015f);


		glVertex2f(0.49f, -0.5f);

		glVertex2f(0.45f, -0.5f);

	

		glVertex2f(0.21f, -0.015f);
		glEnd();


}

	void drawLetterAR()
	{

	
		glBegin(GL_QUADS);//Middle Rect

		glVertex2f(0.89f, 0.015f);
		glVertex2f(0.65f, 0.015f);
		glVertex2f(0.65f, -0.015f);
		glVertex2f(0.89f, -0.015f);
		glEnd();


		glBegin(GL_QUADS); //Top Rect 

		glVertex2f(0.89f, 0.5f);
		glVertex2f(0.65f, 0.5f);
		glVertex2f(0.65f, 0.46f);
		glVertex2f(0.89f, 0.46f);
		glEnd();


		glBegin(GL_QUADS);  //Left Rect

		
		glVertex2f(0.65f, 0.5f);

	
		glVertex2f(0.65f, 0.0f);
		glVertex2f(0.69f, 0.0f);

		glVertex2f(0.69f, 0.5f);




		glVertex2f(0.65f, 0.0f);

	
		glVertex2f(0.65f, -0.5f);
		glVertex2f(0.69f, -0.5f);


	
		glVertex2f(0.69f, 0.0f);
		glEnd();





		glBegin(GL_QUADS); //Right Rect 

		glVertex2f(0.84f, 0.5f);

	
		glVertex2f(0.84f, 0.0f);



		glVertex2f(0.89f, 0.0f);


		glVertex2f(0.89f, 0.5f);



		glVertex2f(0.84f, 0.0f);


		glVertex2f(0.84f, -0.5f);
		glVertex2f(0.89f, -0.5f);

	
		glVertex2f(0.89f, 0.0f);
		glEnd();
		
	}

	void drawFlame()
	{
		
		float xStart = -0.68f;
		float len = 0.35f + 0.08f * sinf(gFlameTime) + 0.03f * sinf(gFlameTime * 2.7f);  
		float xEnd = xStart - len;

		
		float n_top = 0.03f, n_up = 0.01f, n_low = -0.01f, n_bot = -0.03f;
		float e_top = 0.07f, e_up = 0.023f, e_low = -0.023f, e_bot = -0.07f;

		// ORANGE (top band)
		glBegin(GL_QUADS);
		glColor3f(1.0f, 0.6f, 0.0f);  
		glVertex2f(xStart, n_top);
		glColor3f(1.0f, 0.6f, 0.0f);   
		glVertex2f(xStart, n_up);
		glColor3f(0.0f, 0.0f, 0.0f);   
		glVertex2f(xEnd, e_up);
		glColor3f(0.0f, 0.0f, 0.0f);  
		glVertex2f(xEnd, e_top);
		glEnd();

		// WHITE (middle band)
		glBegin(GL_QUADS);
		glColor3f(1.0f, 1.0f, 1.0f);   
		glVertex2f(xStart, n_up);
		glColor3f(1.0f, 1.0f, 1.0f);   
		glVertex2f(xStart, n_low);
		glColor3f(0.0f, 0.0f, 0.0f);   
		glVertex2f(xEnd, e_low);
		glColor3f(0.0f, 0.0f, 0.0f);  
		glVertex2f(xEnd, e_up);
		glEnd();

		// GREEN (bottom band)
		glBegin(GL_QUADS);
		glColor3f(0.0f, 0.8f, 0.0f);  
		glVertex2f(xStart, n_low);
		glColor3f(0.0f, 0.8f, 0.0f);  
		glVertex2f(xStart, n_bot);
		glColor3f(0.0f, 0.0f, 0.0f);   
		glVertex2f(xEnd, e_bot);
		glColor3f(0.0f, 0.0f, 0.0f);  
		glVertex2f(xEnd, e_low);
		glEnd();
	}
	

	// IAF roundel: Orange (outer) -> White -> Green (inner)
	void drawInsignia(float cx, float cy, float r)
	{
		glColor3f(1.0f, 0.6f, 0.0f);                         // Orange / Saffron
		drawFilledCircle(cx, cy, r, 100);

		glColor3f(1.0f, 1.0f, 1.0f);                         // White
		drawFilledCircle(cx, cy, r * 0.66f, 100);

		glColor3f(0.0f, 0.6f, 0.0f);                         // Green
		drawFilledCircle(cx, cy, r * 0.33f, 100);
	}

	void drawFilledCircle(float cx, float cy, float r, int num_segments)
	{
		int i;
		glBegin(GL_TRIANGLE_FAN);
		glVertex2f(cx, cy);                              // center
		for (i = 0; i <= num_segments; i++)              // <= to close the fan
		{
			float theta = (2.0f * M_PI * i) / num_segments;
			glVertex2f(cx + (r * cosf(theta)) / gAspect,
				cy + r * sinf(theta));
		}
		glEnd();
	}

	void update(void)
	{
		//code
		gFlameTime += 0.25f;

	}

	void uninitialize(void)
	{
		//Function declaration 
		void togglefullscreen(void);

		//code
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


