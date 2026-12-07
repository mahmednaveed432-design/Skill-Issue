#include <windows.h>
#include <mmsystem.h> // for sound tracks
#pragma comment(lib, "winmm.lib") // for sound tracks
#include "mygraphics.h"
#include "myconsole.h"

DWORD startTime = GetTickCount();                  // 1. note the clock when the level starts

int seconds = (GetTickCount() - startTime) / 1000; // 2. every frame: now minus start, in seconds

int minute = seconds / 60;    // whole minutes
int n = seconds % 60;   // seconds left over after removing the minutes


int STEP = 20;
int ENTERKEY = 13;

HWND    hwnd = NULL;
HDC     screen = NULL;   // the real window
HDC     bg = NULL;   // saved picture of the finished background
HBITMAP bgBmp = NULL;
HDC     back = NULL;   // hidden canvas we draw on each frame
HBITMAP backBmp = NULL;

COLORREF sky = RGB(150, 240, 245);
COLORREF cloud = RGB(320, 335, 355);
COLORREF ground = RGB(50, 100, 160);
COLORREF sBuildings = RGB(95, 135, 195);
COLORREF titleColor = RGB(25, 45, 85);
COLORREF startColor = RGB(20, 110, 65);
COLORREF exitColor = RGB(175, 35, 45);
COLORREF player = RGB(255, 115, 95);
COLORREF choose = RGB(255, 220, 80);

// level 1 color scheme
COLORREF nSky1 = RGB(7, 20, 13);
COLORREF nSky2 = RGB(9, 25, 15);
COLORREF nSky3 = RGB(11, 32, 20);
COLORREF nStar = RGB(79, 174, 122);
COLORREF nMoon = RGB(215, 255, 229);
COLORREF nCrater = RGB(168, 236, 193);
COLORREF nCloud = RGB(18, 51, 36);
COLORREF nFarHill = RGB(13, 42, 26);
COLORREF nNearHill = RGB(18, 69, 42);
COLORREF nGround = RGB(10, 46, 26);
COLORREF nStrip = RGB(47, 184, 102); 

// player color scheme
// cute player colors
COLORREF pDark = RGB(220, 85, 70);     // feet and antenna stick
COLORREF pBall = RGB(255, 220, 80);    // antenna ball
COLORREF pBlack = RGB(0, 0, 0);         // eyes
COLORREF pWhite = RGB(255, 255, 255);   // eye shine
COLORREF pCheek = RGB(255, 170, 170);   // cheeks
COLORREF pMouth = RGB(120, 40, 40);     // mouth

// Spike color scheme
COLORREF nSpike = RGB(255, 20, 147);   // shocking pink, change it to anything

// start and end door
COLORREF nStartDoor = RGB(75, 0, 130);

int spW = 40, spH = 40;                // spike width and height (we need these for death later)

// Sound effects functions
void playMusic()
{
    PlaySoundA("One_More_Retry.wav", NULL, SND_FILENAME | SND_ASYNC | SND_LOOP);
}
void playDie()
{
    PlaySoundA("die.wav", NULL, SND_FILENAME | SND_ASYNC);
}
void playMenuMusic()
{
    PlaySoundA("music.wav", NULL, SND_FILENAME | SND_ASYNC | SND_LOOP);
}
void playJump()
{
    PlaySoundA("die.wav", NULL, SND_FILENAME | SND_ASYNC);
}
void playClick()
{
    PlaySoundA("click.wav", NULL, SND_FILENAME | SND_ASYNC);
}
void playWin()
{
    PlaySoundA("win.wav", NULL, SND_FILENAME | SND_ASYNC);
}
void playPop()
{
    PlaySoundA("pop.wav", NULL, SND_FILENAME | SND_ASYNC);
}




int floorX1[10], floorX2[10], floorY[10];
int floorCount = 5;
void setupFloor(float right, float bottom)
{
    floorX1[0] = 0;                  floorX2[0] = right * 0.45f;  floorY[0] = bottom * 0.2125f;
    floorX1[1] = floorX2[0] + 100;   floorX2[1] = right - 450;          floorY[1] = bottom * 0.2125f;
    floorX1[2] = right * 0.25f;      floorX2[2] = right;          floorY[2] = bottom * 0.425f;
    floorX1[3] = 0;                  floorX2[3] = right - 200;    floorY[3] = bottom * 0.6375f;
    floorX1[4] = 0;                  floorX2[4] = right;          floorY[4] = bottom * 0.85f;
}

static void setupCanvases(int right, int bottom) 
{
     hwnd = GetConsoleWindow();
     screen = GetDC(hwnd);
     // snapshot of the finished background
     bg = CreateCompatibleDC(screen);
     bgBmp = CreateCompatibleBitmap(screen, right, bottom);
     SelectObject(bg, bgBmp);
     BitBlt(bg, 0, 0, right, bottom, screen, 0, 0, SRCCOPY);
     // hidden canvas
     back = CreateCompatibleDC(screen);
     backBmp = CreateCompatibleBitmap(screen, right, bottom);
     SelectObject(back, backBmp);
}

void intToChar(int num, char arr[])
{
    int i = 0;
    if (num == 0)
    {
        arr[0] = '0';
        arr[1] = '\0';
        return;
    }
    
    // take digits from the right: 135 -> 5, 3, 1
    while (num > 0)
    {
        arr[i] = (num % 10) + '0';   // digit -> character
        i++;
        num = num / 10;
    }
    arr[i] = '\0';

    // Reverse the string so digits are in the right order
    for (int j = 0; j < i / 2; j++)
    {
        char temp = arr[j];
        arr[j] = arr[i - 1 - j];
        arr[i - 1 - j] = temp;
    }
}

static void cleanUp()
{
    DeleteObject(bgBmp);
    DeleteObject(backBmp);
    DeleteDC(bg);
    DeleteDC(back);
    ReleaseDC(hwnd, screen);
    bgBmp = backBmp = NULL;   // so calling cleanUp twice does no harm
    bg = back = screen = NULL;
}

void fillRect(HDC dc, int x1, int y1, int x2, int y2, COLORREF c) {
    HBRUSH b = CreateSolidBrush(c);
    HPEN p = CreatePen(PS_SOLID, 1, c);
    HGDIOBJ ob = SelectObject(dc, b), op = SelectObject(dc, p);
    Rectangle(dc, x1, y1, x2, y2);
    SelectObject(dc, ob); SelectObject(dc, op);
    DeleteObject(b); DeleteObject(p);
}
void fillEllipse(HDC dc, int x1, int y1, int x2, int y2, COLORREF c) {
    HBRUSH b = CreateSolidBrush(c);
    HPEN p = CreatePen(PS_SOLID, 1, c);
    HGDIOBJ ob = SelectObject(dc, b), op = SelectObject(dc, p);
    Ellipse(dc, x1, y1, x2, y2);
    SelectObject(dc, ob); SelectObject(dc, op);
    DeleteObject(b); DeleteObject(p);
}


void drawPlayer(int x, int y, COLORREF bodyCol, int key = LEFTKEY)
{

    int width = 30;
    int height = 50;
    int x1 = x, y1 = y, x2 = x1 + width, y2 = y1 - height;
    COLORREF eyes = RGB(0, 0, 0);
    COLORREF hat = eyes;
    myRect(x1, y1, x2, y2, bodyCol, bodyCol);
    
    // eyes left
    if(key == LEFTKEY){
        //float r = 3.5, c1 = x1 + 6, c2 = x2 - 15, eyeY = y2 + 19;
        //myEllipse(c1 - r, eyeY - r + 2, c1 + r, eyeY + r + 2, eyes, eyes);
        //myEllipse(c2 - r, eyeY - r + 2, c2 + r, eyeY + r + 2, eyes, eyes);
        // eyes right
        float r = 3.5, c1 = x1 + 13, c2 = x2 - 8, eyeY = y2 + 19;
        myEllipse(c1 - r, eyeY - r + 2, c1 + r, eyeY + r + 2, eyes, eyes);
        myEllipse(c2 - r, eyeY - r + 2, c2 + r, eyeY + r + 2, eyes, eyes);

    }
    else if(key == RIGHTKEY)
    {
        // eyes right
        float r = 5, c1 = x1 + 6, c2 = x2 - 15, eyeY = y2 + 19;
        myEllipse(c1 - r, eyeY - r + 2, c1 + r, eyeY + r + 2, eyes, eyes);
        myEllipse(c2 - r, eyeY - r + 2, c2 + r, eyeY + r + 2, eyes, eyes);

    }

    //// making hat
    //x1 = x - 5, y1 = y - height, x2 = x1 + width + 10, y2 = y1 - 10;
    //myRect(x1, y1, x2, y2, hat, hat);
    //x1 = x +2, y1 = y - height - 5, x2 = x1 + width -2, y2 = y1 - 10;
    //myRect(x1, y1, x2, y2, hat, hat);
    
    //// mouth
    //x1 = x + (width / 2) - 5, y1 = y - height + 28, x2 = x1 + 6, y2 = y1;
    //myLine(x1, y1, x2, y2, eyes);

}

void drawCloud(HDC dc, int x, int y, int r1, int r2, int r3, COLORREF col, float size)
{
    COLORREF cloud = col;
    int sr1 = r1 * size, sr2 = r2 * size, sr3 = r3 * size;
    int c1 = x, c2 = x + 20 * size, c3 = x + 45 * size, c4 = x + 70 * size, c5 = x + 90 * size;
    fillEllipse(dc, c1 - sr1, y - 2 * sr1, c1 + sr1, y, cloud);
    fillEllipse(dc, c2 - sr2, y - 2 * sr2, c2 + sr2, y, cloud);
    fillEllipse(dc, c3 - sr3, y - 2 * sr3, c3 + sr3, y, cloud);
    fillEllipse(dc, c4 - sr2, y - 2 * sr2, c4 + sr2, y, cloud);
    fillEllipse(dc, c5 - sr1, y - 2 * sr1, c5 + sr1, y, cloud);
    fillRect(dc, c1, y - sr1, c5, y, cloud);
}

void showScene()
{
    RECT area;
    GetClientRect(GetConsoleWindow(), &area);
    int right = area.right;
    int bottom = area.bottom;

    myRect(0, 0, right, bottom, sky, sky);

    // ground
    int x1 = 0, y1 = 0.85 * bottom, x2 = right, y2 = bottom;
    myRect(x1, y1, x2, y2, ground, ground);

    // shaded buildings
    x1 = 0, y1 = 0.8 * bottom, x2 = right, y2 = 0.85 * bottom;
    myRect(x1, y1, x2, y2, sBuildings, sBuildings);
    myRect(x1 + 20, y1 - 40, x2 - 1200, y2, sBuildings, sBuildings);
    myRect(x1 + 1260, y1 - 40, x2 - 0, y2, sBuildings, sBuildings);
    myRect(x1 + 60, y1 - 80, x2 - 1320, y2, sBuildings, sBuildings);
    myRect(x1 + 1340, y1 - 80, x2 - 70, y2, sBuildings, sBuildings);

    myRect(x1 + 100, y1 - 100, x2 - 1420, y2, sBuildings, sBuildings);
    myRect(x1 + 1450, y1 - 100, x2 - 130, y2, sBuildings, sBuildings);
    myRect(x1 + 130, y1 - 120, x2 - 1480, y2, sBuildings, sBuildings);
    myRect(x1 + 1430, y1 - 120, x2 - 160, y2, sBuildings, sBuildings);

    // creating title
    char title[] = "SKILL ISSUE";
    int tX = static_cast<int>(right * 0.32), tY = static_cast<int>(bottom * 0.3);
    int tH = 200;
    COLORREF titleBg = sky;
    myDrawTextWithFont(tX, tY, tH, title, titleColor, titleBg);

    // getting prompt from user
    char promptS[] = "ENTER TO START";
    tX = static_cast<int>(right * 0.47), tY = static_cast<int>(bottom * 0.55);
    tH = 30;
    myDrawTextWithFont(tX, tY, tH, promptS, startColor, titleBg);


    char promptE[] = "ESC TO EXIT";
    tX = static_cast<int>(right * 0.48), tY = static_cast<int>(bottom * 0.59);
    tH = 30;
    myDrawTextWithFont(tX, tY, tH, promptE, exitColor, titleBg);


    // player in menu
    int x = 100, y = 0.85 * bottom;
    drawPlayer(x, y, player);

}
 
int ShowIntro()
{
    
    RECT area;
    GetClientRect(GetConsoleWindow(), &area);
    int right = area.right;
    int bottom = area.bottom;

    showScene();
    
    // background music
    playMenuMusic(); // need explaination later

    // for cloud
    int x1 = right * 0.04, x2 = right * 0.24, x3 = right * 0.44, x4 = right * 0.66, x5 = right * 0.84, x6 = right * 0.14, x7 = right * 0.56;
    int y1 = bottom * 0.14, y2 = bottom * 0.25, y3 = bottom * 0.16, y4 = bottom * 0.25, y5 = bottom * 0.13, y6 = bottom * 0.11, y7 = bottom * 0.28;

    setupCanvases(right, bottom); // need explaination later

    int dx = 0;
    int maxtravel = right + 150;

    bool exit = false;
    while (!exit) {
        if (x1 + dx > maxtravel) x1 = area.left - dx - 150;
        if (x2 + dx > maxtravel) x2 = area.left - dx - 150;
        if (x3 + dx > maxtravel) x3 = area.left - dx - 150;
        if (x4 + dx > maxtravel) x4 = area.left - dx - 150;
        if (x5 + dx > maxtravel) x5 = area.left - dx - 150;
        if (x6 + dx > maxtravel) x6 = area.left - dx - 150;
        if (x7 + dx > maxtravel) x7 = area.left - dx - 150;

        BitBlt(back, 0, 0, right, bottom, bg, 0, 0, SRCCOPY); // need explaination later

        drawCloud(back, x1 + dx, y1, 14, 22, 27, cloud, 2);
        drawCloud(back, x2 + dx, y2, 10, 18, 22, cloud, 1.85f);
        drawCloud(back, x3 + dx, y3, 14, 22, 27, cloud, 2.3f);
        drawCloud(back, x4 + dx, y4, 12, 20, 25, cloud, 1.5f);
        drawCloud(back, x5 + dx, y5, 18, 4, 32, cloud, 0.85f);
        drawCloud(back, x6 + dx, y6, 10, 18, 22, cloud, 1.85f);
        drawCloud(back, x7 + dx, y7, 12, 20, 25, cloud, 1.5f);

        BitBlt(screen, 0, 0, right, bottom, back, 0, 0, SRCCOPY); // need explaination later

        dx += 2;
        Sleep(16);

        int key = CheckKeyPressed();
        if (key == ESCKEY)
        {
            exit = true;
            // Are you sure
            myRect(0, 0, right, bottom, cloud, sky);

            // creating double press button
            char title[] = "ARE YOU SURE!";
            int tX = static_cast<int>(right * 0.29), tY = static_cast<int>(bottom * 0.3);
            int tH = 200;
            COLORREF titleBg = sky;
            myDrawTextWithFont(tX, tY, tH, title, titleColor, titleBg);

            char promptE[] = "PRESS ESC AGAIN";
            tX = static_cast<int>(right * 0.48), tY = static_cast<int>(bottom * 0.59);
            tH = 50;
            myDrawTextWithFont(tX, tY, tH, promptE, exitColor, titleBg);
            return 0;
        }
        if (key == 13) 
        {
            PlaySoundA("click.wav", NULL, SND_FILENAME | SND_ASYNC); // need explaination later
            return 1;
        }
    }
}

void drawLoadBar(int x, int y)
{
    int height = 50, width = 10;
    int buff = 3; // so loading bar lines can be shown
    myRect(x + buff, y - buff, x + width - buff, y - height + buff, player, player);
}

void Loading()
{
    RECT area;
    GetClientRect(GetConsoleWindow(), &area);
    int right = area.right;
    int bottom = area.bottom;

    // create a rectangle covering the title and option buttons
    int x1 = right * .3, y1 = bottom * .63, x2 = x1 + 800, y2 = y1 - 300;
    myRect(x1, y1, x2, y2, sky, sky);

    // move the loading bar in the loop with timer 
        // create the bar
    x1 = x1 + 50, y1 = y1 - 125, x2 = x2 - 50, y2 = y2 + 125;

    // Loading Title
    char title[] = "LOADING      ";
    int tX = static_cast<int>(right * .42), tY = static_cast<int>(bottom * 0.32);
    int tH = 100;
    COLORREF titleBg = sky;
    myDrawTextWithFont(tX, tY, tH, title, cloud, sky);
    myRect(tX + 280, tY + 85, tX + 300, tY + 65, cloud, cloud);
    myRect(tX + 310 - 5, tY + 85, tX + 330 - 5, tY + 65, cloud, cloud);
    myRect(tX + 340 - 10, tY + 85, tX + 360 - 10, tY + 65, cloud, cloud);

    myRect(x1, y1, x2, y2, cloud, sky); // loading empty bar
    int x = x1, y = y1;
    drawLoadBar(x, y); // loading bar
    int max_x = x2 - 10; // max limit the bar can go

    int dx = 5;

    bool loading = true;
    while (loading)
    {
        int key = CheckKeyPressed(); // look for the key to press
        if (key == ENTERKEY)
        {
            PlaySoundA("click.wav", NULL, SND_FILENAME | SND_ASYNC); // need explaination later
            loading = false;
        }

        // moving the loding bar till certain x value
        int newX = x, newY = y; // UPDATE
        if (x < max_x)
        {
            newX += dx; // keep updating till it reaches the max_x
            x = newX;
            drawLoadBar(x, y);
        }
        if(x > max_x - 175)
        {
            char promptE[] = "JUST PRESS ENTER!  ";
            tX = static_cast<int>(right * 0.43), tY = static_cast<int>(bottom * 0.59);
            tH = 25;
            myDrawTextWithFont(tX, tY, tH, promptE, exitColor, titleBg);

            char promptE2[] = " YOU DUMB AHH";
            tX = tX + 145, tY = tY;
            tH = 25;
            myDrawTextWithFont(tX, tY, tH, promptE2, exitColor, titleBg);

            char promptE3[] = "ARE YOU REALLY  ";
            tX = static_cast<int>(right * 0.435), tY = tY - 40;
            tH = 25;
            myDrawTextWithFont(tX, tY, tH, promptE3, exitColor, titleBg);

            char promptE4[] = "GOING TO WAIT";
            tX = tX + 126, tY = tY;
            tH = 25;
            myDrawTextWithFont(tX, tY, tH, promptE4, exitColor, titleBg);
        }
        Sleep(30);
    }
    // just press enter again to go to levels screen
    return;
}

void drawLevel(int r, int cx, int cy,int level)
{
    RECT area;
    GetClientRect(GetConsoleWindow(), &area);
    int right = area.right;
    int bottom = area.bottom;

    // draw the circle
    myEllipse(cx - r, cy - r, cx + r, cy + r, player, player);

    // adding the text
    char promptE1[] = "1";
    char promptE2[] = "2";
    char promptE3[] = "3";
    int tX = cx - 17, tY = cy-48 ;
    int tH = 75;
    if (level == 1)
    {
        myDrawTextWithFont(tX, tY, tH, promptE1, sky, player);
        myRect(tX - 25, tY + 66, tX + 50, tY + 76, player, player);

    }
    else if (level == 2)
    {
        myDrawTextWithFont(tX, tY, tH, promptE2, sky, player);
        myRect(tX - 25, tY + 66, tX + 50, tY + 76, player, player);

    }
    else if (level == 3)
    {
        myDrawTextWithFont(tX, tY, tH, promptE3, sky, player);
        myRect(tX - 25, tY + 66, tX + 50, tY + 76, player, player);

    }


}
void drawChooseLevel(int r, int cx, int cy, COLORREF fill)
{
    RECT area;
    GetClientRect(GetConsoleWindow(), &area);
    int right = area.right;
    int bottom = area.bottom;
    int buff = 10;
    r += buff;
    // draw the circle
    myEllipse(cx - r, cy - r, cx + r, cy + r, fill, fill);

}

int SelectLevel(bool playing = false)
{
    PlaySoundA("music.wav", NULL, SND_FILENAME | SND_ASYNC | SND_LOOP); // need explaination later

    RECT area;
    GetClientRect(GetConsoleWindow(), &area);
    int right = area.right;
    int bottom = area.bottom;

    // create a rectangle covering the title and option buttons
    int x1 = right * .25, y1 = bottom * .63, x2 = x1 + 1000, y2 = y1 - 300;
    myRect(x1, y1, x2, y2, sky, sky);

    // Label SELECT LEVEL
    char title[] = "SELECT LEVEL";
    int tX = static_cast<int>(right * .43), tY = static_cast<int>(bottom * 0.29);
    int tH = 70;
    myDrawTextWithFont(tX, tY, tH, title, cloud, sky);
    // working rectangle dimensions
    int width = 1000, height = 300;
    int centerX = (x1 + x2) / 2, centreY = (y1 + y2) / 2;
    // creating 3 circles for showing 3 levels
    int r = 100, c2 = centerX, c1 = c2 - 2 * r - 50, c3 = c2 + 2 * r + 50;
    int buff = 3;
    int rChoose = r + buff;

    int level = 1;
    bool redraw = true; // draw once at the start

    while (true)
    {
        int key = CheckKeyPressed();
        if (key == ENTERKEY) 
        {
            PlaySoundA("click.wav", NULL, SND_FILENAME | SND_ASYNC);
            return level;
        }

        if (key == LEFTKEY && level > 1)
        {
            drawChooseLevel(r, level == 2 ? c2 : c3, centreY, sky);//erase old ring
            level--;
            redraw = true;
        }
        else if (key == RIGHTKEY && level < 3)
        {
            drawChooseLevel(r, level == 1 ? c1 : c2, centreY, sky);//erase old ring
            level++;
            redraw = true;
        }

        if (redraw)
        {
            int cx = (level == 1) ? c1 : (level == 2) ? c2 : c3; // cx will now be the chosen circle
            drawChooseLevel(r, cx, centreY, choose);
            drawLevel(r, c1, centreY, 1);
            drawLevel(r, c2, centreY, 2);
            drawLevel(r, c3, centreY, 3);
            redraw = false;
        }

        Sleep(16);
    }

    return 0;
    
}
void drawCloudS(int x, int y, int r1, int r2, int r3, COLORREF Ccol, COLORREF Bcol, float size)
{
    int sr1 = r1 * size, sr2 = r2 * size, sr3 = r3 * size;
    int c1 = x, c2 = x + 20 * size, c3 = x + 45 * size, c4 = x + 70 * size, c5 = x + 90 * size;
    myEllipse(c1 - sr1, y - 2 * sr1, c1 + sr1, y, Ccol, Bcol);
    myEllipse(c2 - sr2, y - 2 * sr2, c2 + sr2, y, Ccol, Bcol);
    myEllipse(c3 - sr3, y - 2 * sr3, c3 + sr3, y, Ccol, Bcol);
    myEllipse(c4 - sr2, y - 2 * sr2, c4 + sr2, y, Ccol, Bcol);
    myEllipse(c5 - sr1, y - 2 * sr1, c5 + sr1, y, Ccol, Bcol);
    myRect(c1, y - sr1, c5, y, Ccol, Bcol);
}

void startDoor(int x, int baseY)
{
    int top = baseY - 70;
    // first strip
    myRect(x, top, x + 5, baseY, RGB(0, 0, 0),RGB(0, 0, 0));
    // second strip
    myRect(x + 45, top, x + 50, baseY, RGB(0, 0, 0),RGB(0, 0, 0));
    // upper strip
    myRect(x, top, x + 45, top + 5, RGB(0, 0, 0),RGB(0, 0, 0));
    // inside fill
    myRect(x + 7, top + 8, x + 43, baseY, nStartDoor, nStartDoor);
}


void ScheneLevel1(bool win = false)
{
    RECT area;
    GetClientRect(GetConsoleWindow(), &area);
    int right = area.right;
    int bottom = area.bottom;

    // making the sky layers
        // create a rectangle covering the title and option buttons
    int x1 = 0, y1 = 0, x2 = right, y2 = bottom;
    myRect(x1, y1, x2, y2, nSky1, nSky1);

        // create the second sky layer
    x1 = 0, y1 = 390, x2 = right, y2 = bottom;
    myRect(x1, y1, x2, y2, nSky2, nSky2);

        // create the third sky layer
    x1 = 0, y1 = 630, x2 = right, y2 = bottom;
    myRect(x1, y1, x2, y2, nSky3, nSky3);

        //  creating the moon
    int r = 85, cx = right - 350, cy = 215;
    myEllipse(cx - r, cy - r, cx + r, cy + r, nMoon, nMoon);
        // spots on moon
    r = 10, cx = right - 385, cy = 175;
    myEllipse(cx - r, cy - r, cx + r, cy + r, nCrater, nCrater);
    r = 16, cx = right - 310, cy = 190;
    myEllipse(cx - r, cy - r, cx + r, cy + r, nCrater, nCrater);
    r = 11, cx = right - 335, cy = 240;
    myEllipse(cx - r, cy - r, cx + r, cy + r, nCrater, nCrater);

        // clouds (just gonna make 4)
    drawCloudS(right * 0.05, bottom * 0.18, 19, 2, 33, nCloud, nCloud, 2.0f);
    drawCloudS(right * 0.30, bottom * 0.40, 23, 20, 30, nCloud, nCloud, 1.5f);
    drawCloudS(right * 0.50, bottom * 0.30, 18, 4, 32, nCloud, nCloud, 1.85f);
    drawCloudS(right * 0.88, bottom * 0.45, 12, 20, 25, nCloud, nCloud, 1.5f);

    // far hills (too many ,  making array making them using for loops)
    int farHill[][4] = {
        // left hill      x1,   y1,   x2,   y2
        {   0, 665,  380, 1000 },
        { 200, 615,  788, 1000 },
        { 400, 550,  675, 1000 },
        { 675, 705,  931, 1000 },
        // right hill
        { 1045, 665, 1900, 1000 },
        { 1245, 620, 1900, 1000 },
        { 1445, 545, 1755, 1000 },
        { 1595, 665, 1900, 1000 }
    };
    int hillCount = sizeof(farHill) / sizeof(farHill[0]);   // 8 rows

    for (int i = 0; i < hillCount; i++)
        myRect(farHill[i][0] , farHill[i][1] ,
               farHill[i][2] , farHill[i][3] , nFarHill, nFarHill);

        // stars (positions are fractions of the screen, so they fit any size)
    float stars[][2] = {
        {0.03f, 0.06f}, {0.07f, 0.22f}, {0.11f, 0.40f}, {0.15f, 0.2f}, {0.19f, 0.30f},
        {0.23f, 0.05f}, {0.27f, 0.47f}, {0.31f, 0.20f}, {0.35f, 0.08f}, {0.40f, 0.36f},
        {0.43f, 0.15f}, {0.47f, 0.50f}, {0.51f, 0.04f}, {0.55f, 0.31f}, {0.59f, 0.42f},
        {0.63f, 0.10f}, {0.67f, 0.52f}, {0.71f, 0.24f}, {0.75f, 0.03f}, {0.80f, 0.38f},
        {0.86f, 0.40f}, {0.88f, 0.48f}, {0.92f, 0.26f}, {0.96f, 0.08f}, {0.98f, 0.44f}
    };
    int starCount = 25;   // number of rows = 25

    for (int i = 0; i < starCount; i++)
    {
        int sx = right * stars[i][0];
        int sy = bottom * stars[i][1];
        int s = (i % 4 == 0) ? 6 : 4;                   // every 4th star is a bit bigger
        myRect(sx, sy, sx + s, sy + s, nStar, nStar);
    }

       float nearHill[][4] = {
        // left hill
        { 0.00f, 0.85f, 0.06f, 0.80f },   // small step at the left edge
        { 0.10f, 0.85f, 0.35f, 0.76f },   // wide block
        { 0.17f, 0.85f, 0.30f, 0.686f },  // taller step on top of it
        // middle hill
        { 0.41f, 0.85f, 0.65f, 0.76f },
        { 0.46f, 0.85f, 0.62f, 0.71f },
        // right hill
        { 0.72f, 0.85f, 0.97f, 0.78f },   // wide block
        { 0.79f, 0.85f, 0.91f, 0.70f }    // taller step on top of it
    };
       int nearCount = 7;

    for (int i = 0; i < nearCount; i++)
    {
        int hx1 = right * nearHill[i][0];
        int hy1 = bottom * nearHill[i][1];
        int hx2 = right * nearHill[i][2];
        int hy2 = bottom * nearHill[i][3];

        myRect(hx1, hy1, hx2, hy2, nNearHill, nNearHill);
    }

        // ground 
    x1 = 0, y1 = bottom * 0.85f, x2 = right, y2 = bottom;
    myRect(x1, y1, x2, y2, nGround, nGround);

        
    if(!win){
        setupFloor(right, bottom);
        for (int i = 0; i < floorCount; i++)
            myRect(floorX1[i], floorY[i], floorX2[i], floorY[i] + 25, nStrip, nStrip);
        // setting the end door
        startDoor(floorX1[3] + 40, floorY[4]);
    }

}


void drawPlayerDC(HDC dc, int x, int y, bool lookRight)
{
    // NEW MODEL
    int top = y - 50;
    int s = lookRight ? 2 : -2;// face shifts toward where he looks

    // antenna
    fillRect(dc, x + 14, top - 8, x + 16, top, pDark); // Poll
    fillEllipse(dc, x + 10, top - 16, x + 20, top - 6, pBall); // Yellow Ball

    // body and feet
    fillRect(dc, x, top, x + 30, y, player);
    fillRect(dc, x + 2, y - 5, x + 13, y, pDark); // left feet
    fillRect(dc, x + 17, y - 5, x + 28, y, pDark); // right feet

    // eyes (big black circles with a white shine)
    int c1 = x + 9 + s, c2 = x + 21 + s;
    fillEllipse(dc, c1 - 5, top + 13, c1 + 5, top + 23, pBlack);
    fillEllipse(dc, c2 - 5, top + 13, c2 + 5, top + 23, pBlack);
    fillEllipse(dc, c1, top + 14, c1 + 4, top + 18, pWhite);
    fillEllipse(dc, c2, top + 14, c2 + 4, top + 18, pWhite);

    // cheeks
    fillEllipse(dc, x + 3, top + 26, x + 9, top + 31, pCheek);
    fillEllipse(dc, x + 21, top + 26, x + 27, top + 31, pCheek);

    // little mouth
    fillEllipse(dc, x + 12 + s, top + 27, x + 18 + s, top + 31, pMouth);

    // PREVIOUS MODEL
    //// creating the body using NEW functions for no flickering
    //int top = y - 50;                                   // y = feet, top = head
    //fillRect(dc, x, top, x + 30, y, player);            // body
    //int e1, e2;
    //if (lookRight) 
    //{ 
    //    e1 = x + 12; e2 = x + 24;// eyes on the right side
    //}        
    //else { e1 = x + 6;  e2 = x + 18; }        // eyes on the left side

    //// creating both eyes
    //fillEllipse(dc, e1 - 4, top + 15, e1 + 4, top + 23, RGB(0, 0, 0));
    //fillEllipse(dc, e2 - 4, top + 15, e2 + 4, top + 23, RGB(0, 0, 0));

}


void drawSpike(HDC dc, int x, int baseY)
{
    fillRect(dc, x, baseY - 14, x + 40, baseY, nSpike);//base body
    fillRect(dc, x + 8, baseY - 28, x + 32, baseY - 14, nSpike); // middle
    fillRect(dc, x + 15, baseY - 40, x + 25, baseY - 28, nSpike);// tip
}
bool keyHeld(int vk)
{
    return ((GetAsyncKeyState(vk) & 0x8000) != 0);
}

void winLoad()
{
    RECT area;
    GetClientRect(GetConsoleWindow(), &area);
    int right = area.right;
    int bottom = area.bottom;

    // showing level 1 scene
    ScheneLevel1(true);

    char title[] = "Congrats!!";
    int tX = static_cast<int>(right * 0.34);
    int tY = static_cast<int>(bottom * 0.10);
    int tH = 110;
    myDrawTextWithFont(tX, tY, tH, title, nMoon, nSky1);

    char title2[] = "PRESS ENTER!!";
    tX = static_cast<int>(right * 0.38);
    tY = static_cast<int>(bottom * 0.88);
    tH = 55;
    myDrawTextWithFont(tX, tY, tH, title2, RGB(215, 255, 229), nGround);

    bool show2 = false;
    while (!show2) {
        int key = CheckKeyPressed();
        if (key == ENTERKEY)
        {
            show2 = true;
        }
        Sleep(300);
    }
}
// for checking the overlapping
bool overlap(int ax1, int ay1, int ax2, int ay2, int bx1, int by1, int bx2, int by2)
{
    return (ax1 < bx2 && ax2 > bx1 && ay1 < by2 && ay2 > by1); // didnt use || cause it would alway return true
}

void Level1()
{
    RECT area;
    GetClientRect(GetConsoleWindow(), &area);
    int right = area.right;
    int bottom = area.bottom;

    ScheneLevel1();                                   // level 1 is now on the screen
    // creating spikes
    float spikeX[] = { 0.30f, 0.48f, 0.50f, 0.60f };
    int sFloors[] = { 0,     2,     3,    4 };
    int spikeCount = 4;
    for (int i = 0; i < spikeCount; i++)
        drawSpike(screen, right * spikeX[i], floorY[sFloors[i]]);

    BitBlt(bg, 0, 0, right, bottom, screen, 0, 0, SRCCOPY);   // photo of the screen -> bg //NEW FUNCTION

    // creating hidden walls
    int tX1[3] = { floorX2[0] };
    int tX2[3] = { floorX1[1] };
    int tY[3] = { floorY[0] };
    int tCount = 1;
    bool tGone[3] = { false };

    // hidden spike
    float hSpikeX[] = { 0.3f };
    int hSFloors[] = { 4 };
    int hSpikeCount = 1;
    bool hSShow[] = { false };

    // position of player
    int groundY = bottom * 0.2125f;
    int posX = 100, posY = groundY; // where the player from his bottom left position
    int startX = posX, startY = posY; // for keeping the start positions
    bool lookRight = true; 
    int speed = 8;  
    bool quit = false; // for breaking the loop
    
    // for jumping and gravity
    int vy = 0;
    int jumpspeed = 20;
    int gravity = 2;
    bool onGround = true;

    // for death
    int death = 0;
    bool win = false;

    int second = 0;
    int minute = 0;
    int i = 0;
    int largenumber = 60; // ~60 frames * 16ms Sleep ≈ 1 second
    
    while (!quit)
    {
        
        int vx = 0; // for horizontal movement

        // checking the keys
        // int key = CheckKeyPressed(); using <windows.h>,  GetAsyncKeyState function as this 
        // one cant read two keys at the same time
        if (keyHeld(VK_LEFT) || keyHeld('A')) // moving left
        {
            lookRight = false;
            vx -= speed;
        }
        if (keyHeld(VK_RIGHT) || keyHeld('D')) // moving right
        {
            lookRight = true;
            vx += speed;
        }
        if ((keyHeld(VK_SPACE) || keyHeld('W') || keyHeld(VK_UP)) && onGround) // moving up or jump
        {
            playPop();
            vy -= jumpspeed;
            onGround = false;
        }
        if (keyHeld(VK_ESCAPE))
        {
            return;
        }

        // posY before moving
        int oldY = posY;

        // setting conditions for jump and gravity
        vy = vy + gravity; // as gravity is always acting
        posY = posY + vy;

        posX += vx;

        // setting conditions so player don't get behind the screen
            // Horizontal condition
        if (posX < 0) posX = 0;
        if (posX + 30 > right) posX = right - 30;

        // calculating player centre
        int centreX = posX + 15;  // 15 is the half width

        if (vy >= 0) // check if vy is increasing, player is moving down
        {
            for (int i = 0; i < floorCount; i++)
            {
                if (centreX >= floorX1[i] && centreX <= floorX2[i] && oldY <= floorY[i] && posY >= floorY[i])
                {
                    posY = floorY[i];
                    vy = 0;
                    onGround = true;
                }
            }
                // based on these four conditions , check if the player has passed the hidden wall feature in array form
            for (int i = 0; i < tCount; i++)
            {
                if (centreX >= tX1[i] && centreX <= tX2[i] && oldY <= tY[i] && posY >= tY[i] && !tGone[i])
                {
                    posY = floorY[i];
                    tGone[i] = true;
                    vy = 0;
                }
            }

            // now for spike
            for (int i = 0; i < hSpikeCount; i++)
            {
                if (centreX >= right * hSpikeX[i] - 20 && centreX <= right * hSpikeX[i] + 20 + spW && posY > floorY[hSFloors[i] - 1])
                {
                    hSShow[i] = true;
                }
            }
            
        }


        char death1[] = "DIED: ";
        char deathcount[4];
        intToChar(death, deathcount);
        int size = 6;
        for (size; deathcount[size - 6] != '\0';size++);
        char d_message[19];
        for (int i = 0; i < size; i++)
        {
            if (i < 6) d_message[i] = death1[i];
            else d_message[i] = deathcount[i - 6];
        }
        d_message[size] = '\0';

        // for time counting
        i++;
        if (i == largenumber)
        {
            second++;
            i = 0;
            if (second == 60)
            {
                minute++;
                second = 0;
            }
        }

        // time messaging
        char time1[] = "TIME: ";
        char minStr[4];
        char secStr[4];
        intToChar(minute, minStr);
        intToChar(second, secStr);

        char t_message[20];
        int tIdx = 0;

        for (int j = 0; time1[j] != '\0'; j++)
            t_message[tIdx++] = time1[j];

        for (int j = 0; minStr[j] != '\0'; j++)
            t_message[tIdx++] = minStr[j];

        t_message[tIdx++] = ':';
        if (second < 10)
            t_message[tIdx++] = '0';

        for (int j = 0; secStr[j] != '\0'; j++)
            t_message[tIdx++] = secStr[j];

        t_message[tIdx] = '\0';
        
        // draw the frame
        BitBlt(back, 0, 0, right, bottom, bg, 0, 0, SRCCOPY);   // clean level onto hidden sheet
          // now create the hidden floor so if it is false the bit build will store the cnavas without i
        for (int i = 0; i < tCount; i++)
            if (!tGone[i]) fillRect(back,tX1[i] , tY[i]- 1, tX2[i], tY[i] + 25 ,nStrip);
        
        for (int i = 0; i < hSpikeCount; i++)
            if (hSShow[i]) drawSpike(back, right * hSpikeX[i], floorY[hSFloors[i]]);

        // for identifying death
        bool dead = false;
        int pL = posX, pT = posY - 50, pB = posY, pR = posX + 30;

        // for visible spikes
        for (int i = 0; i < spikeCount; i++)
        {
            int sx = right * spikeX[i];
            int sy = floorY[sFloors[i]];
            if (overlap(pL, pT, pR, pB, sx, sy - spH, sx + spW, sy)) dead = true;
            
        }

        // for hidden spikes
        for (int i = 0; i < hSpikeCount; i++)
        {
            int sx = right * hSpikeX[i];
            int sy = floorY[hSFloors[i]];
            if (hSShow[i] && overlap(pL, pT, pR, pB, sx, sy - spH, sx + spW, sy)) dead = true;
            
        }

        // fell off the bottom of the screen
        if (posY > bottom + 100)
        {
            dead = true;
            
        }
        drawPlayerDC(back, posX, posY, lookRight); // player onto hidden sheet
        
        BitBlt(screen, 0, 0, right, bottom, back, 0, 0, SRCCOPY); // show it
        int tX = static_cast<int>(right * 0.4), tY = static_cast<int>(bottom * 0.9);
        int tH = 30;
        myDrawTextWithFont(tX, tY, tH, d_message, pBall, nGround);
        myDrawTextWithFont(tX + 200, tY, tH, t_message, pBall, nGround);


        // after death 
        if (dead)
        {
            posX = startX, posY = startY;
            onGround = false;
            vy = 0;
            lookRight = true;
            death++;

            for (int i = 0; i < tCount; i++) tGone[i] = false;
            for (int i = 0; i < hSpikeCount; i++) hSShow[i] = false;

            playDie();
        }
        


        // checking if win

        // check the last floor
        if (posY > floorY[3] && (posX < floorX1[3] + 60))
            win = true;

        // if win then go to win loading screen
        if (win)
            quit = true;


        Sleep(16);
    }
    if (win)
    {
        winLoad();
    }
}

void Level2()
{
    RECT area;
    GetClientRect(GetConsoleWindow(), &area);
    int right = area.right;
    int bottom = area.bottom;

    // Are you sure
    myRect(0, 0, right, bottom, cloud, sky);

    // creating double press button
    char title[] = "ARE YOU SURE!";
    int tX = static_cast<int>(right * 0.29), tY = static_cast<int>(bottom * 0.3);
    int tH = 200;
    COLORREF titleBg = sky;
    myDrawTextWithFont(tX, tY, tH, title, titleColor, titleBg);

    // creating double press button
    char title2[] = "PRESS ENTER AGAIN!";
    tX = static_cast<int>(right * 0.37), tY = static_cast<int>(bottom * 0.55);
    tH = 100;
     titleBg = sky;
    myDrawTextWithFont(tX, tY, tH, title2, startColor, titleBg);
    
    bool show2 = false;
    while(!show2){
        int key = CheckKeyPressed();
        if (key == ENTERKEY)
        {
            myRect(0, 0, right, bottom, cloud, sky);

            char title3[] = "UNDER CONSTRUCTION!";
            tX = static_cast<int>(right * 0.235), tY = static_cast<int>(bottom * 0.3);
            tH = 150;
            titleBg = sky;
            myDrawTextWithFont(tX, tY, tH, title3, startColor, titleBg);    

            char promptE[] = "NOW PRESS ESC";
            tX = static_cast<int>(right * 0.48), tY = static_cast<int>(bottom * 0.59);
            tH = 50;
            myDrawTextWithFont(tX, tY, tH, promptE, exitColor, titleBg);

            Sleep(16);
        }
        else if (key == ESCKEY)
        {
            show2 = true;
        }

    }
}
void Level3()
{
    RECT area;
    GetClientRect(GetConsoleWindow(), &area);
    int right = area.right;
    int bottom = area.bottom;

    // Are you sure
    myRect(0, 0, right, bottom, cloud, sky);

    // creating double press button
    char title[] = "ARE YOU SURE!";
    int tX = static_cast<int>(right * 0.29), tY = static_cast<int>(bottom * 0.3);
    int tH = 200;
    COLORREF titleBg = sky;
    myDrawTextWithFont(tX, tY, tH, title, titleColor, titleBg);

    // creating double press button
    char title2[] = "PRESS ENTER AGAIN!";
    tX = static_cast<int>(right * 0.37), tY = static_cast<int>(bottom * 0.55);
    tH = 100;
    titleBg = sky;
    myDrawTextWithFont(tX, tY, tH, title2, startColor, titleBg);

    bool show2 = false;
    while (!show2) {
        int key = CheckKeyPressed();
        if (key == ENTERKEY)
        {
            // creating double press button
            char title[] = "YOU REALLY SURE!";
            int tX = static_cast<int>(right * 0.27), tY = static_cast<int>(bottom * 0.3);
            int tH = 200;
            COLORREF titleBg = sky;
            myDrawTextWithFont(tX, tY, tH, title, titleColor, titleBg);

            // creating double press button
            char title2[] = "NOW ENTER SPACE!";
            tX = static_cast<int>(right * 0.37), tY = static_cast<int>(bottom * 0.55);
            tH = 100;
            titleBg = sky;
            myDrawTextWithFont(tX, tY, tH, title2, startColor, titleBg);
            key = CheckKeyPressed();
        }
         if (key == 32) // ENTER SPACE
         {
            myRect(0, 0, right, bottom, cloud, sky);

            char line1[] = "DO YOU REALLY";
            char line2[] = "EXPECT US TO";
            char line3[] = "BUILD 3 LEVELS";
            char line4[] = "WITH THESE MANY";
            char line5[] = "ASSIGNMENTS?";
            tH = 75;
            // First row: 3 text pieces
            tY = static_cast<int>(bottom * 0.40);

            tX = static_cast<int>(right * 0.20);
            myDrawTextWithFont(tX, tY, tH, line1, startColor, titleBg);

            tX = static_cast<int>(right * 0.40);
            myDrawTextWithFont(tX, tY, tH, line2, startColor, titleBg);

            tX = static_cast<int>(right * 0.60);
            myDrawTextWithFont(tX, tY, tH, line3, startColor, titleBg);


            // Second row: 2 text pieces
            tY = static_cast<int>(bottom * 0.50);

            tX = static_cast<int>(right * 0.250);
            myDrawTextWithFont(tX, tY, tH, line4, startColor, titleBg);

            tX = static_cast<int>(right * 0.52);
            myDrawTextWithFont(tX, tY, tH, line5, startColor, titleBg);


            char promptE[] = "NOW PRESS ESC";
            tX = static_cast<int>(right * 0.48), tY = static_cast<int>(bottom * 0.59);
            tH = 50;
            myDrawTextWithFont(tX, tY, tH, promptE, exitColor, titleBg);
            Sleep(16);
         }
            
        
        else if (key == ESCKEY)
        {
            show2 = true;
        }

    }
}

int main()
{
    SetProcessDPIAware(); // need explaination later
    ShowWindow(GetConsoleWindow(), SW_MAXIMIZE); // need explaination later
    Sleep(500); // need explaination later

    CONSOLE_CURSOR_INFO ci; // need explaination later
    ci.dwSize = 1; // need explaination later
    ci.bVisible = FALSE; // need explaination later
    SetConsoleCursorInfo(GetStdHandle(STD_OUTPUT_HANDLE), &ci);// need explaination later

        bool playing = true;
    while (playing)
    {
        int result = ShowIntro();

        if (result == 1) {
            Loading();
            int level = SelectLevel();
            if (level == 1)
            {
                Level1();
                result = ShowIntro();
            }
            if (level == 2)
            {
                Level2();
            }
            if (level == 3)
            {
                Level3();
            }
        }
        else if (result == 0) playing = false;
    }

    CheckKeyPressed1();
    
    return 0;
}


/*drawCloud(back,x1 + dx, y1, 14, 22, 27, sky, 2);
        drawCloud(back, x2 + dx, y2, 10, 18, 22, sky, 1.85f);
        drawCloud(back, x3 + dx, y3, 14, 22, 27, sky, 2.3f);
        drawCloud(back, x4 + dx, y4, 12, 20, 25, sky, 1.5f);
        drawCloud(back, x5 + dx, y5, 18, 4, 32, sky, 0.85f);
        drawCloud(back, x6 + dx , y6, 10, 18, 22, sky, 1.85f);
        drawCloud(back, x7 + dx , y7, 12, 20, 25, sky, 1.5f);*/
