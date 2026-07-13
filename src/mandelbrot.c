#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <stdbool.h>

#include "raylib.h"


#define SCREEN_WIDTH 600
#define SCREEN_HEIGHT 400
#define MAX_ITER 512
#define GLSL_VERSION 410

void computeMandelbrot(unsigned int* mat, double* zmat,double rs, double re, double is, double ie);
void DrawMandelbrot(unsigned int* mat, double* zmat);
Color getSimpleGradient(unsigned int value);
Color getSmoothGradient(unsigned int value, double zn);
float quadraticZoom(float value);

//------------------------------------------------------------------------------------
// Program main entry point
//------------------------------------------------------------------------------------
int main(void)
{
    // Initialization
    //--------------------------------------------------------------------------------------
    const int screenWidth = SCREEN_WIDTH;
    const int screenHeight = SCREEN_HEIGHT;

    InitWindow(screenWidth, screenHeight, "Mandelbrot Set");

    SetTargetFPS(60);               // Set our game to run at 60 frames-per-second

    unsigned int* mat = (unsigned int*)malloc(screenWidth * screenHeight*sizeof(unsigned int));
    double* zmat = (double*)malloc(screenWidth * screenHeight*sizeof(double));

    double centerX=-0.5;
    double centerY=0.0;

    float zoom=1;
    int mouseWheelX=0;
    int mouseWheelY=0;
    double windowX=3;
    double windowY=2;
    double windowRatio=1.5;

    double rStart=centerX-windowX/(2*zoom);
    double rEnd=centerX+windowX/(2*zoom);


    double iStart=centerY-windowY/(2*zoom);
    double iEnd=centerY+windowY/(2*zoom);

    int CPU=false;
    int GPU=true;

    //setup shader
    Shader shader=LoadShader(0,TextFormat("shaders/mandelbrot.frag",GLSL_VERSION));
    // Image imBlank = GenImageColor(1024, 1024, BLANK);
    // Texture2D texture = LoadTextureFromImage(imBlank);  // Load blank texture to fill on shader
    // UnloadImage(imBlank);

    RenderTexture2D target = LoadRenderTexture(GetScreenWidth(), GetScreenHeight());

    float resolution[2]={(float)screenWidth,(float)screenHeight};
    float realRange[2]={(float)rEnd,(float)rStart};
    float imagRange[2]={(float)iEnd,(float)iStart};
    float center[2]={(float)centerX, (float)centerY};
    
    int maxIter=MAX_ITER;


    int resLoc=GetShaderLocation(shader,"u_resolution");
    int realRangeLoc=GetShaderLocation(shader,"u_realRange");
    int imagRangeLoc=GetShaderLocation(shader,"u_imagRange");
    int maxIterLoc=GetShaderLocation(shader,"u_maxIter");

    SetShaderValue(shader,resLoc,resolution,SHADER_UNIFORM_VEC2);
    SetShaderValue(shader,realRangeLoc,realRange,SHADER_UNIFORM_VEC2);
    SetShaderValue(shader,imagRangeLoc,imagRange,SHADER_UNIFORM_VEC2);
    SetShaderValue(shader,maxIterLoc,&maxIter,SHADER_UNIFORM_INT);


    const char* text="Press Enter to Toggle CPU/GPU";

                                    
    //--------------------------------------------------------------------------------------

    // Main game loop
    while (!WindowShouldClose())    // Detect window close button or ESC key
    {
        // Update
        //zoom
        float move=GetMouseWheelMove();
        if(move>0){
            mouseWheelY++;
        }
        if(move<0){
            mouseWheelY--;
        }
        
        //change center
        if(IsMouseButtonPressed(MOUSE_BUTTON_LEFT)){
            centerX=rStart+((double)GetMouseX()/SCREEN_WIDTH)*(rEnd-rStart);
            centerY=iStart+((double)GetMouseY()/SCREEN_HEIGHT)*(iEnd-iStart);
            
        }

        if(IsKeyPressed(KEY_ENTER)){
            CPU=!CPU;
            GPU=!GPU;
        }

        zoom=quadraticZoom(mouseWheelY);


        rStart=centerX-windowX/(2*zoom);
        rEnd=centerX+windowX/(2*zoom);

        iStart=centerY-windowY/(2*zoom);
        iEnd=centerY+windowY/(2*zoom);

        if(CPU){
            computeMandelbrot(mat,zmat,rStart,rEnd,iStart,iEnd);

            // Draw
            //----------------------------------------------------------------------------------
            BeginDrawing();

                DrawFPS(20, 20);
                ClearBackground(BLACK);
                DrawMandelbrot(mat,zmat);
                DrawText(text, 20, 40, 16, RAYWHITE);
                DrawText("CPU", 20, 60, 16, RAYWHITE);


            EndDrawing();
        }
        else if(GPU){
            realRange[0]=(float)rEnd;
            realRange[1]=(float)rStart;
            imagRange[0]=(float)iEnd;
            imagRange[1]=(float)iStart;
            SetShaderValue(shader,realRangeLoc,realRange,SHADER_UNIFORM_VEC2);
            SetShaderValue(shader,imagRangeLoc,imagRange,SHADER_UNIFORM_VEC2);
            


            BeginTextureMode(target);
                ClearBackground(RAYWHITE);

                DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(), BLACK);
            EndTextureMode();
            BeginDrawing();
                ClearBackground(RAYWHITE);


                BeginShaderMode(shader);
                    DrawTexture(target.texture, 0,0, WHITE);
                EndShaderMode();

                DrawFPS(20, 20);
                DrawText(text, 20, 40, 16, RAYWHITE);
                DrawText("GPU", 20, 60, 16, RAYWHITE);

            EndDrawing();




        } else {
            BeginDrawing();


                ClearBackground(MAGENTA);
                DrawText(text, 20.0, 40.0, 16, RAYWHITE);



            EndDrawing();
        }
        //----------------------------------------------------------------------------------
    }

    // De-Initialization
    //--------------------------------------------------------------------------------------
    UnloadShader(shader);
    CloseWindow();        // Close window and OpenGL context
    //--------------------------------------------------------------------------------------

    return 0;
}

float quadraticZoom(float value){
    return exp(0.05*value);
}


void computeMandelbrot(unsigned int* mat, double* zmat, double rs, double re, double is, double ie){

    #pragma omp parallel for num_threads(10) schedule(dynamic,1)
    for(int i=0;i<SCREEN_HEIGHT;i++){
        double y0=is+((double)i/SCREEN_HEIGHT)*(ie-is);
        for(int j=0;j<SCREEN_WIDTH;j++){
            double x0=rs+((double)j/SCREEN_WIDTH)*(re-rs);


            double x=0;
            double y=0;

            unsigned int iter=0;

            double sq=0;
            while(iter<MAX_ITER){
                iter++;

                double temp=x*x-y*y+x0;
                y=2*x*y+y0;
                x=temp;

                sq=x*x+y*y;
                if(sq>4){
                    break;
                }

            }

            mat[i*SCREEN_WIDTH+j]=iter;
            zmat[i*SCREEN_WIDTH+j]=sqrt(sq);

        }
    }

}

void DrawMandelbrot(unsigned int* mat, double* zmat){

    //#pragma omp parallel for num_threads(3) schedule(static)
    for(int i=0;i<SCREEN_HEIGHT;i++){
        for(int j=0;j<SCREEN_WIDTH;j++){
            int index=i*SCREEN_WIDTH+j;
            unsigned int value = mat[index];
            double zn=zmat[index];
            Color c = getSmoothGradient(value,zn);
            DrawPixel(j,i,c);

        }

    }


}
Color getSmoothGradient(unsigned int value, double zn){
    double nsmooth = value + 1 - log(log(zn))/log(2);
    return ColorFromHSV((nsmooth/MAX_ITER)*360 ,1.0f,1.0f); //hue arg is [0..360], so norm first then multiply by max
}




