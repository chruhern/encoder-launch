/* 
 * File:   Encoder_Launch_Main.c
 * Author: Christian, Haley, Samuel
 *
 * Created on March 8, 2024, 4:13 PM
 */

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
#define baseFlickDelta 45
#define maxFlickDelta 200
#define GRAVITY 9.80665
#define minY 31
#define maxX 127
#define delayBetweenFlicks 1
#define scaling 0.35
#define degtorad 0.01745329252
#define mstos 0.001
#define reticleRadius 10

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
int targetRadius = 5;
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

// reticle that tracks shot 
float reticleX = 0;
float reticleY = 0;

// game states 

enum GameState {
    LoadScreen,
    Aiming, // (state 1) aiming 
    FlyingThroughAir // (state 2) projectile is in motion 

};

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
    // set new target position color 
    oldTargetX = targetX;
    oldTargetY = targetY;
    for (i = -targetRadius; i < targetRadius; i++) {
        OledSetPixel(targetX + i, targetY, OLED_COLOR_WHITE);
    }
}

void TargetExplode(void) {
    // OledSetPixel(targetX, OLEDmaxY - 3, OLED_COLOR_WHITE);
    explodei = ZERO;
    printf("flag: %d \r\n", EXPLODEflag);
    printf("i: %d \r\n", explodei);
    while (explodei < OLEDmaxY) {
        if (TIMERS_GetMilliSeconds() - explodetime > SECOND / 2) {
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

// define reticles (old and new) 
int oldReticleX[reticleRadius];
int oldReticleY[reticleRadius];

void ClearOldReticle() {
    // clear old reticle (set color black)
    int i;
    for (i = 0; i < reticleRadius; i++) {
        OledSetPixel(oldReticleX[i], oldReticleY[i], OLED_COLOR_BLACK);
    }
}

void UpdateReticle() {
    int startY = minY;
    //clear all old shot positions
    //use old shot angle and new shot angle to calculate reticle positions; 
    ClearOldReticle();
    int i;
    for (i = 0; i < reticleRadius; i++) {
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

int main(int argc, char** argv) {
    // pull libraries 
    BOARD_Init();
    PWM_Init();
    TIMERS_Init();
    QEI_Init();
    OledInit();
    ButtonsInit();
    AD_Init();
    AD_AddPins(AD_A1);

    EXPLODEflag = HIGH;
    movechar = ZERO;
    explodetime = ZERO;
    // initialize reticle (clear x and y positions)
    int i;
    for (i = 0; i < reticleRadius; i++) {
        oldReticleX[i] = 0;
        oldReticleY[i] = 0;
    }
    printf("\nFlex sensor read initializing\n");

    // initialize target x position
    targetX -= targetRadius;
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

    //OledSetPixel(0, 16, OLED_COLOR_WHITE);
    //OledUpdate();
    float initialVelocity = 0;
    //to implement
    //add sound effects 
    //define flat ground and walls?

    //set random position for target
    //random range is 10-127
    srand(time(0));
    //UpdateTarget();

    // initialize game state to aiming 
    enum GameState state = LoadScreen;
    int score = 0; // initialize score 
    float time = 0;

    while (1) {
        // de bounce protocol
        unsigned int ms = TIMERS_GetMilliSeconds();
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
                        // Load title sequence 
                        LoadTitle();
                        // BTN1 starts game 
                        BUTTON_EVENT = ButtonsCheckEvents();
                        if (BUTTON_EVENT & BUTTON_EVENT_1DOWN) {
                            // Update OLED flag is high (OLED constantly updates)
                            OLEDflag = HIGH;
                            // clear title sequence 
                            OledClear(OLED_COLOR_BLACK);
                            // Get target to appear 
                            UpdateTarget();

                            state = Aiming; // change state (Aiming)
                        }
                    }

                    break;

                case Aiming:

                    //update shot angle using rotary encoder
                    shotAngle = Get_Degree() * degtorad;
                    UpdateReticle(); // update reticle based off current shot angle 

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

                    // display data on OLED 
                    sprintf(angleMessage, "Score: %d; Power: %0.0f   ", score, result); //display without extra decimal places 
                    OledDrawString(angleMessage);

                    if (delta >= requiredFlickDelta && delta <= maxFlickDelta && flickTimer <= 0) { //result <= lowThreshold &&;
                        int i = 0;
                        for (i = 0; i < deleteX; i++) { //get rid of last x numbers by setting to 0
                            previousData[index] = 0;
                            index--;
                            if (index < 0) {
                                index = avgSize - 1;
                            }
                        }

                        float average = 0;
                        i = 0;
                        for (int i = 0; i < avgSize; i++) { //take average of non-zero
                            average += previousData[i];
                        }
                        average /= avgSize - deleteX;


                        printf("\nflick detected! Captured shot power: %f\n", average);
                        //set important variables on flick to start projectile moving
                        flickTimer = delayBetweenFlicks;
                        time = 0;
                        // define initial velocity
                        initialVelocity = average * scaling;
                        // change state (projectile in motion)
                        state = FlyingThroughAir;

                        // display message on OLED (flick detected)
                        sprintf(angleMessage, "Score: %d; Power: %0.0f   ", score, average); //display without extra decimal places 
                        OledDrawString(angleMessage);
                        // projectile is in air, so remove reticle 
                        ClearOldReticle();
                    }

                    // able to return to title page if BTN1 pressed
                    BUTTON_EVENT = ButtonsCheckEvents();
                    if (BUTTON_EVENT & BUTTON_EVENT_1DOWN) {

                        // Update OLED flag is high (OLED constantly updates)
                        OLEDflag = LOW;
                        // clear title sequence 
                        OledClear(OLED_COLOR_BLACK);

                        state = LoadScreen; // change state (Aiming)
                    }
                    break;

                case FlyingThroughAir:
                    time += (diff) * mstos; //seconds, in theory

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


                        if (pos <= boundaryHigh && pos >= boundaryLow) {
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
            }
            //always update screen
            if (OLEDflag == HIGH) {
                OledUpdate();
            }
            //OledUpdate();
        }
    }
}

