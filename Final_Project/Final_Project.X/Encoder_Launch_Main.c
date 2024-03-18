/* 
 * File:   Encoder_Launch_Main.c
 * Author: Christian, Haley, Samuel
 *
 * Created on March 8, 2024, 4:13 PM
 */

// libraries 
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <math.h>
#include "AD.h"
#include "BOARD.h"
#include "timers.h"
#include "Oled.h"
#include "pwm.h"
#include "RotaryEncoder.h" 
#include <time.h>
#include "Buttons.h"
#include "ToneGeneration.h"

/*
 PUBLIC DEFINES 
 */
#define MSDIFF 10  
//equation constants for flex sensor fitting to % of 
//first calibration attempt
//#define a 0.0941
//#define b -12.4592
//#define c 968.8005
//
//#define quadraticMinX 66.202 //the x value at the min of the quadratic eq
//#define quadraticMinY 556.389
//#define quadraticMaxY 968.801
//second calibration attempt
#define a 0.001824
#define b -1.87
#define c 943.7

#define quadraticMinX 491 //the x value at the min of the quadratic eq
#define quadraticMinY 465.262
#define quadraticMaxY 943.7

#define OLEDmaxX 127    // used by Christian
#define OLEDmaxY 31     // used by Christian 
#define OLEDminY 1
#define SECOND 1000
#define HIGH 1
#define LOW 0
#define lowThreshold 50
#define avgSize 20
#define deleteX 10
#define baseFlickDelta 65
#define maxFlickDelta 200
#define GRAVITY 9.80665
#define minY 31
#define maxX 127
#define delayBetweenFlicks 1
#define scaling 0.35
#define degtorad 0.01745329252
#define mstos 0.001
#define IMUrad 900

#define SmoothFactor 0.05  
#define G 392
#define E 329.63
#define C5 523.25
#define E5 659.25
#define Aflat 415.3
#define Eflat 311.13
#define E5flat 622.25
#define Bflat 466.16
#define D 293.66
#define D5 587.33
#define F5 698.46
#define rest 7000
#define C 261.63
#define G5 783.99
#define SFX 0.0019
#define BX 0.0131


/*
 PRIVATE VARIABLES 
 */
int reticleLength = 10;
//objects in world are defined as float coordinates x and y, with radius r
float projectileX = 0; // (128) max-x position on OLED 
float projectileY = minY; // (32) max-y position on OLED 
// stores previous projectile position 
int oldProjX = 0;
int oldProjY = minY;
// string for angle projection on OLED 
char angleMessage[200];
// float stores value of shot angle 
float shotAngle;
float oldShotAngle = 0;
// target has a radius of 5 
int targetRadius = 20;
int targetX = maxX;
int targetY = minY;
int oldTargetX = 127;
int oldTargetY = minY;
int upper = 100;
int lower = 20;
int OLEDflag = LOW;
int OLEDmoveFLAG = HIGH;
static uint8_t BUTTON_EVENT;
int OLEDtime, movechar, explodetime, explodei;
int EXPLODEflag;
int setchar, oldset;
int timedifference;
int IMUflag = LOW;
int gyroflag = LOW;

// reticle that tracks shot 
float reticleX = 0;
float reticleY = 0;

enum GameState {
    LoadScreen, // (state 0) load screen
    Aiming, // (state 1) aiming 
    FlyingThroughAir, // (state 2) projectile is in motion 
    IMU
};

enum SoundStates {
    Silence,
    Pew,
    Win
};


static int WinningTune[] = {G, E, G, E, G, C5, E5, E5, C5, rest,
    Aflat, Eflat, Aflat, Eflat, Aflat, C5, E5flat, E5flat, C5, rest,
    Bflat, D, Bflat, D, Bflat, D5, F5, F5, D5, D5, D5, C5, C5, C5, C5};
static int pew[] = {G5, F5, E5, D5, C5};
int curIndex = 0;

void LoadTitle(void) {
    OledDrawChar(8 + movechar, 16, 'E');
    OledDrawChar(16 + movechar, 16, 'N');
    OledDrawChar(24 + movechar, 16, 'C');
    OledDrawChar(32 + movechar, 16, 'O');
    OledDrawChar(40 + movechar, 16, 'D');
    OledDrawChar(48 + movechar, 16, 'E');
    OledDrawChar(56 + movechar, 16, 'R');
    OledDrawChar(64 + movechar, 16, '*');
    OledDrawChar(72 + movechar, 16, 'L');
    OledDrawChar(80 + movechar, 16, 'A');
    OledDrawChar(88 + movechar, 16, 'U');
    OledDrawChar(96 + movechar, 16, 'N');
    OledDrawChar(104 + movechar, 16, 'C');
    OledDrawChar(112 + movechar, 16, 'H');

    if (TIMERS_GetMilliSeconds() - OLEDtime > SECOND / 2) {
        if (movechar < 112 && OLEDmoveFLAG) {
            OledDrawChar(movechar, 16, '\0');
            movechar += 8;
            if (movechar == 112) {
                OLEDmoveFLAG = LOW;
            }

        } else if (!OLEDmoveFLAG) {
            OledDrawChar(movechar, 16, '\0');
            movechar -= 8;
            if (movechar == 0) {
                OLEDmoveFLAG = HIGH;
            }
        }
        OledDrawChar(120, 16, '\0');
        OledUpdate();
        OLEDtime = TIMERS_GetMilliSeconds();
    }

}

void UpdateTarget() {
    // generate random target
    int random = rand() % (upper - lower + 1) + lower;
    targetX = random; // (x position of target)
    targetY = minY;

    // set old target position color 
    int i;
    for (i = -targetRadius; i < targetRadius; i++) {
        OledSetPixel(oldTargetX + i, oldTargetY, OLED_COLOR_BLACK);
    }
    targetRadius -= 2;
    // set new target position color 
    oldTargetX = targetX;
    oldTargetY = targetY;
    for (i = -targetRadius; i < targetRadius; i++) {
        OledSetPixel(targetX + i, targetY, OLED_COLOR_WHITE);
    }
}
unsigned int oldSoundTimer = 0;

enum SoundStates soundState = Silence;

void TargetExplode(void) {
    // OledSetPixel(targetX, OLEDmaxY - 3, OLED_COLOR_WHITE);
    explodei = ZERO;
    printf("flag: %d \r\n", EXPLODEflag);
    printf("i: %d \r\n", explodei);
    while (explodei < OLEDmaxY) {
        unsigned int soundTimer = TIMERS_GetMilliSeconds();
        if (soundTimer - oldSoundTimer >= MSDIFF * 4) {
            oldSoundTimer = soundTimer;
            switch (soundState) {
                case Silence: //do nothing
                    break;
                case Pew:
                    break;
                case Win:
                    if (curIndex < 35) {
                        ToneGeneration_SetFrequency(WinningTune[curIndex]);
                        ToneGeneration_ToneOn();
                        curIndex++;
                    } else {
                        curIndex = 0;
                        ToneGeneration_ToneOff();
                        soundState = Silence;
                    }
                    break;

            }
        }
        if (TIMERS_GetMilliSeconds() - explodetime > SECOND / 10) {
            OledDrawChar(oldset, 16, '\0');
            OledDrawChar(oldset + 8, 16, '\0');
            OledDrawChar(oldset + 16, 16, '\0');
            OledDrawChar(oldset + 24, 16, '\0');

            int randx = rand() % (upper - lower + 1) + lower;
            setchar = randx; // (x position of target)
            // display message 

            OledDrawChar(setchar, 16, 'H');
            OledDrawChar(setchar + 8, 16, 'I');
            OledDrawChar(setchar + 16, 16, 'T');
            OledDrawChar(setchar + 24, 16, '!');
            OledSetDisplayInverted();

            // direction: straight up
            OledSetPixel(targetX, OLEDmaxY - explodei, OLED_COLOR_WHITE);
            OledSetPixel(targetX, OLEDmaxY - explodei + 2, OLED_COLOR_BLACK);

            OledSetPixel((targetX + 3), OLEDmaxY - explodei, OLED_COLOR_WHITE);
            OledSetPixel((targetX + 3), OLEDmaxY - explodei + 2, OLED_COLOR_BLACK);

            OledSetPixel((targetX - 4), OLEDmaxY - explodei, OLED_COLOR_WHITE);
            OledSetPixel((targetX - 4), OLEDmaxY - explodei + 2, OLED_COLOR_BLACK);

            // direction: left diagonal 
            OledSetPixel(targetX - explodei, OLEDmaxY - explodei, OLED_COLOR_WHITE);
            OledSetPixel(targetX - explodei + 2, OLEDmaxY - explodei + 2, OLED_COLOR_BLACK);

            OledSetPixel((targetX - 5) - explodei, OLEDmaxY - explodei, OLED_COLOR_WHITE);
            OledSetPixel((targetX - 5) - explodei + 2, OLEDmaxY - explodei + 2, OLED_COLOR_BLACK);
            // direction: right diagonal 
            OledSetPixel(targetX + explodei, OLEDmaxY - explodei, OLED_COLOR_WHITE);
            OledSetPixel(targetX + explodei - 2, OLEDmaxY - explodei + 2, OLED_COLOR_BLACK);

            OledSetPixel((targetX + 5) + explodei, OLEDmaxY - explodei, OLED_COLOR_WHITE);
            OledSetPixel((targetX + 5) + explodei - 2, OLEDmaxY - explodei + 2, OLED_COLOR_BLACK);

            oldset = setchar;
            explodei += 2;
            explodetime = TIMERS_GetMilliSeconds();
            OledUpdate();
        }
    }
    OledDrawChar(setchar, 16, '\0');
    OledDrawChar(setchar + 8, 16, '\0');
    OledDrawChar(setchar + 16, 16, '\0');
    OledDrawChar(setchar + 24, 16, '\0');
    OledSetDisplayNormal();
    UpdateTarget(); // update target if hit 
}
#define MAXRETICLELEN 25
// define reticles (old and new) 
int oldReticleX[MAXRETICLELEN];
int oldReticleY[MAXRETICLELEN];

void ClearOldReticle() {
    // clear old reticle (set color black)
    int i;
    for (i = 0; i < MAXRETICLELEN; i++) {
        OledSetPixel(oldReticleX[i], oldReticleY[i], OLED_COLOR_BLACK);
    }
}

void UpdateReticle() {
    int startY = minY;
    //clear all old shot positions
    //use old shot angle and new shot angle to calculate reticle positions; 
    ClearOldReticle();
    int i;
    for (i = 0; i < reticleLength; i++) {
        //calculate reticle position
        reticleX = (i * cos(shotAngle)); // reticle (x position)
        reticleY = (startY - (i * sin(shotAngle))); // reticle (y position)
        // type case reticle floats to integers
        int pixelRetX = (int) reticleX;
        int pixelRetY = (int) reticleY;
        // set old reticle x and y to updated reticle positions
        oldReticleX[i] = pixelRetX;
        oldReticleY[i] = pixelRetY;

        // update reticle positions on OLED based off i
        if (i % 2 == 0) {
            OledSetPixel(pixelRetX, pixelRetY, OLED_COLOR_BLACK);
        } else {
            OledSetPixel(pixelRetX, pixelRetY, OLED_COLOR_WHITE);
        }
    }
    // update shot angle 
    oldShotAngle = shotAngle;
}

int GyroAngle(void) {
    int gyroPitch = (BNO055_ReadGyroX() / 16);
    int accelX = BNO055_ReadAccelX() / 900;
    int gyroRoll = (BNO055_ReadGyroY() / 16);

    //printf(" %d  %d  %d\r\n", gyroPitch, BNO055_ReadGyroZ() / 16, BNO055_ReadGyroY() / 16);
    printf("%d %d\r\n", gyroPitch, accelX);
    if ((gyroPitch >= 0) && (gyroRoll > -177)) {
        return gyroPitch;
    } else {
        return 90;
    }
}

int main(int argc, char** argv) {
    BOARD_Init();
    PWM_Init();
    TIMERS_Init();
    QEI_Init();
    OledInit();
    ButtonsInit();
    AD_Init();
    AD_AddPins(AD_A0);
    AD_AddPins(AD_A1);
    ToneGeneration_Init();
    BNO055_Init();

    timedifference = ZERO;
    EXPLODEflag = HIGH;
    movechar = ZERO;
    explodetime = ZERO;
    // initialize reticle (clear x and y positions)
    int i;
    for (i = 0; i < reticleLength; i++) {
        oldReticleX[i] = 0;
        oldReticleY[i] = 0;
    }
    printf("\nEncoder Launch Initializing\n");
    // initialize timers 
    unsigned int oldMs = 0;
    float flickTimer = 0;
    float result = -1; //if you see this number, an error has occurred
    float oldResult = 0;

    //store last captured data
    float previousData[avgSize];
    // initialize previous data variable
    for (i = 0; i < avgSize; i++) {
        previousData[i] = 0;
    }
    int index = 0;
    float requiredFlickDelta = 5;
    float initialVelocity = 0;
    //random range is 10-127
    srand(time(0)); //not sure this does anything...
    //UpdateTarget();

    // initialize game state to aiming 
    enum GameState state = LoadScreen;
    int score = 0; // initialize score 
    float time = 0;


    while (1) {
        // de bounce protocol
        unsigned int ms = TIMERS_GetMilliSeconds();
        unsigned int soundTimer = TIMERS_GetMilliSeconds();
        if (soundTimer - oldSoundTimer >= MSDIFF * 4) {
            oldSoundTimer = soundTimer;

            switch (soundState) {
                case Silence: //do nothing
                    break;
                case Pew: //play sound
                    if (curIndex < 5) {
                        ToneGeneration_SetFrequency(pew[curIndex]);
                        ToneGeneration_ToneOn();
                        curIndex++;
                    } else { //sound finished
                        curIndex = 0;
                        ToneGeneration_ToneOff();
                        soundState = Silence;
                    }
                    break;
                case Win:
                    break;
            }
        }

        if (ms - oldMs >= MSDIFF) { //some ms has passed
            // find difference in timers
            float diff = ms - oldMs;
            oldMs = ms;

            //update flick timer; prevents flicking too many times in single interval
            if (flickTimer > 0) {
                flickTimer -= (diff)*0.001;
            }


            //run based on game state
            switch (state) {
                case LoadScreen:
                    while (state == LoadScreen) {
                        gyroflag = LOW;
                        // Load title sequence 
                        LoadTitle();
                        // BTN1 starts game 
                        BUTTON_EVENT = ButtonsCheckEvents();
                        if (BUTTON_EVENT & BUTTON_EVENT_1DOWN) {
                            // set IMU flag low 
                            IMUflag = LOW;
                            // Update OLED flag is high (OLED constantly updates)
                            OLEDflag = HIGH;
                            // clear title sequence 
                            OledClear(OLED_COLOR_BLACK);
                            // Get target to appear 
                            UpdateTarget();
                            state = Aiming; // change state (Aiming)
                        } else if (BUTTON_EVENT & BUTTON_EVENT_2DOWN) {
                            // set IMU flag high 
                            IMUflag = HIGH;
                            // Update OLED flag is high (OLED constantly updates)
                            OLEDflag = HIGH;
                            // clear title sequence 
                            OledClear(OLED_COLOR_BLACK);
                            // Get target to appear 
                            UpdateTarget();
                            // update State to IMU mode 
                            //state = Aiming;
                            state = Aiming;
                        }

                    }

                    break;

                case Aiming:
                    //update shot angle using rotary encoder
                    if (!IMUflag) {
                        shotAngle = Get_Degree() * degtorad;
                        UpdateReticle(); // update reticle based off current shot angle 
                    } else if (IMUflag) {
                        if (TIMERS_GetMilliSeconds() - timedifference > 200) {
                            shotAngle = GyroAngle() * degtorad;
                            //printf("%f\r\n", shotAngle);
                            UpdateReticle();
                            timedifference = TIMERS_GetMilliSeconds();
                        }
                    }
                    //shotAngle = Get_Degree() * degtorad;
                    //UpdateReticle(); // update reticle based off current shot angle 
                    //controls flex sensor reading:
                    unsigned int AD = AD_ReadADPin(AD_A1);
                    //if you want to know how this works, check matlab code
                    if (AD < quadraticMinY) { //prevent NAN
                        result = 100;
                    } else if (AD > quadraticMaxY) {
                        result = 0;
                    } else {
                        float eq = -(b + sqrt(pow(b, 2) - 4 * a * c + 4 * a * AD)) / (2 * a); //solves for x of the quadratic eq
                        result = eq * 100 / quadraticMinX; // calculate percentage 
                    }
                    // difference in flex sensor readings 
                    float delta = AD - oldResult;
                    oldResult = AD;

                    requiredFlickDelta = baseFlickDelta + result / 10; //adjust sensitivity as finger tightens;this might not actually do anything

                    //update moving average
                    previousData[index] = result;
                    index++;
                    if (index >= avgSize) {
                        index = 0;
                    }

                    //flick detection: when it hits 0 or near zero, and the difference between last value is high  

                    //printf("\nflickdelta : %f\n", delta);  COMMENTED OUT
                    float average = 0;
                    if (delta >= requiredFlickDelta && delta <= maxFlickDelta && flickTimer <= 0) { //result <= lowThreshold &&;
                        int i = 0;
                        for (i = 0; i < deleteX; i++) { //get rid of last x numbers by setting to 0
                            previousData[index] = 0;
                            index--;
                            if (index < 0) {
                                index = avgSize - 1;
                            }
                        }
                        i = 0;
                        for (int i = 0; i < avgSize; i++) { //take average of non-zero
                            average += previousData[i];
                        }
                        average /= avgSize - deleteX;


                        //printf("\nflick detected! Captured shot power: %f\n", average);
                        //set important variables on flick to start projectile moving
                        flickTimer = delayBetweenFlicks;
                        time = 0;
                        // define initial velocity
                        initialVelocity = average * scaling;
                        // change state (projectile in motion)
                        state = FlyingThroughAir;
                        curIndex = 0;
                        soundState = Pew;

                        // display message on OLED (flick detected)
                        sprintf(angleMessage, "Score: %d; Power: %0.0f   ", score, average); //display without extra decimal places 
                        OledDrawString(angleMessage);
                        // projectile is in air, so remove reticle 
                        ClearOldReticle();
                    } else {
                        i = 0;
                        for (int i = 0; i < avgSize; i++) { //take average of non-zero
                            average += previousData[i];
                        }
                        average /= avgSize;
                        // display data on OLED 
                        sprintf(angleMessage, "Score: %d; Power: %0.0f   ", score, average); //display without extra decimal places 
                        OledDrawString(angleMessage);
                    }
                    reticleLength = (int) average / 5 + 5;

                    // able to return to title page if BTN1 pressed
                    BUTTON_EVENT = ButtonsCheckEvents();
                    if (BUTTON_EVENT & BUTTON_EVENT_1DOWN) {

                        // Update OLED flag is high (OLED constantly updates)
                        OLEDflag = LOW;
                        // clear title sequence 
                        OledClear(OLED_COLOR_BLACK);

                        state = LoadScreen; // change state (Aiming)
                    } else if (BUTTON_EVENT & BUTTON_EVENT_2DOWN) {
                        IMUflag = LOW;
                        // Update OLED flag is high (OLED constantly updates)
                        OLEDflag = LOW;
                        // clear title sequence 
                        OledClear(OLED_COLOR_BLACK);

                        state = LoadScreen; // change state (Aiming)
                    }
                    break;

                case FlyingThroughAir:
                    sprintf(angleMessage, "Score: %d; Power: %0.0f   ", score, average); //display without extra decimal places 
                    OledDrawString(angleMessage);
                    time += (diff) * mstos * 4; //seconds, in theory

                    //controls projectile movement
                    projectileX = initialVelocity * time * cosf(shotAngle); // projectiles x position
                    float startingY = minY; //set as float so we can do math on it
                    projectileY = startingY - (initialVelocity * time * sinf(shotAngle) - 0.5 * GRAVITY * pow(time, 2)); // projectiles y position

                    //stop it from going out of bounds. if it hits the floor, then stop
                    if (projectileY >= minY) {
                        printf("proj x: %f, target x: %d", projectileX, targetX);
                        //also check if we hit target
                        int pos = (int) projectileX;
                        printf("\npos : %d", pos);
                        // target boundaries
                        int boundaryHigh = targetX + targetRadius;
                        int boundaryLow = targetX - targetRadius;


                        if (pos <= boundaryHigh && pos >= boundaryLow) { //hit detected
                            curIndex = 0;
                            soundState = Win;
                            EXPLODEflag = HIGH;
                            TargetExplode(); /// -->  INSERTED CHANGE 
                            score++; // increment game score 
                        }

                        // reset game parameters 
                        projectileX = 0;
                        projectileY = minY;
                        state = Aiming; //********* PREV 
                        //state = Explode;
                    }
                    // stop projectile from leaving bounds 
                    if (projectileY < 0) {
                        projectileY = 0;
                    }
                    if (projectileX > maxX) {
                        projectileX = maxX;
                    }
                    //integer representation for display
                    int oldX = (int) oldProjX;
                    int x = (int) projectileX;
                    int oldY = (int) oldProjY;
                    int y = (int) projectileY;
                    oldProjX = projectileX;
                    oldProjY = projectileY;

                    //controls projectile display
                    OledSetPixel(oldX, oldY, OLED_COLOR_BLACK);
                    OledSetPixel(x, y, OLED_COLOR_WHITE);
                    break;
                case IMU:
                    if (TIMERS_GetMilliSeconds() - timedifference > 200) {
                        shotAngle = GyroAngle();
                        //UpdateReticle();
                        //printf("IMU ROLL:%f\r\n", shotAngle);
                        if (shotAngle < 90) {
                            printf("%.1f  %d \r\n", shotAngle, BNO055_ReadAccelX() / 900);
                        }
                        timedifference = TIMERS_GetMilliSeconds();
                    }
                    break;

            }
            //always update screen
            if (OLEDflag == HIGH) {
                OledUpdate();
            }
            //OledUpdate();
        }
    }
}

