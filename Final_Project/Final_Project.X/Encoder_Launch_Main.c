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

/*
 * 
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
float projectileX = 0; //128
float projectileY = minY; //32
int oldProjX = 0;
int oldProjY = minY;
char angleMessage[200];
float shotAngle;
float oldShotAngle = 0;

int targetRadius = 5;
int targetX = maxX;
int targetY = minY;
int oldTargetX = 127;
int oldTargetY = minY;
int upper = 100;
int lower = 20;


float reticleX = 0;
float reticleY = 0;

enum GameState {
    Aiming,
    FlyingThroughAir
};

void UpdateTarget() {

    int random = rand() % (upper - lower + 1) + lower;
    targetX = random;
    targetY = minY;

    int i;
    for (i = -targetRadius; i < targetRadius; i++) {
        OledSetPixel(oldTargetX + i, oldTargetY, OLED_COLOR_BLACK);
    }
    oldTargetX = targetX;
    oldTargetY = targetY;
    for (i = -targetRadius; i < targetRadius; i++) {
        OledSetPixel(targetX + i, targetY, OLED_COLOR_WHITE);
    }
}

int oldReticleX[reticleRadius];
int oldReticleY[reticleRadius];

void ClearOldReticle() {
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
        reticleX = (i * cos(shotAngle));
        reticleY = (startY - (i * sin(shotAngle)));
        int pixelRetX = (int) reticleX;
        int pixelRetY = (int) reticleY;
        oldReticleX[i] = pixelRetX;
        oldReticleY[i] = pixelRetY;
        if (i % 2 == 0) {
            OledSetPixel(pixelRetX, pixelRetY, OLED_COLOR_BLACK);
        } else {

            OledSetPixel(pixelRetX, pixelRetY, OLED_COLOR_WHITE);
        }
    }
    oldShotAngle = shotAngle;
}

int main(int argc, char** argv) {
    BOARD_Init();
    PWM_Init();
    int i;
    for (i = 0; i < reticleRadius; i++) {
        oldReticleX[i] = 0;
        oldReticleY[i] = 0;
    }
    printf("\nFlex sensor read initializing\n");
    AD_Init();
    AD_AddPins(AD_A1);
    TIMERS_Init();
    QEI_Init();
    targetX -= targetRadius;
    unsigned int oldMs = 0;
    float flickTimer = 0;
    float result = -1; //if you see this number, an error has occurred
    float oldResult = 0;

    //store last captured data
    float previousData[avgSize];
    for (i = 0; i < avgSize; i++) {
        previousData[i] = 0;
    }
    int index = 0;
    float requiredFlickDelta = 5;
    OledInit();
    //OledSetPixel(0, 16, OLED_COLOR_WHITE);
    OledUpdate();
    float initialVelocity = 0;
    //to implement
    //add sound effects 
    //define flat ground and walls?

    //set random position for target
    //random range is 10-127
    srand(time(0));
    UpdateTarget();
    enum GameState state = Aiming;
    int score = 0;
    float time = 0;

    while (1) {
        unsigned int ms = TIMERS_GetMilliSeconds();
        if (ms - oldMs >= MSDIFF) { //some ms has passed
            float diff = ms - oldMs;
            oldMs = ms;
            //update flick timer; prevents flicking too many times in single interval
            if (flickTimer > 0) {
                flickTimer -= (diff)*0.001;
            }
            //run based on game state
            switch (state) {
                case Aiming:
                    //update shot angle using rotary encoder
                    shotAngle = Get_Degree() * degtorad;
                    //sprintf(angleMessage, "Angle(deg): %0.0f; Score: %d", Get_Degree(), score); //display without extra decimal places

                    UpdateReticle();

                    //controls flex sensor reading:
                    unsigned int AD = AD_ReadADPin(AD_A1);
                    //if you want to know how this works, check matlab code
                    if (AD < quadraticMinY) { //prevent NAN
                        result = 100;
                    } else if (AD > quadraticMaxY) {
                        result = 0;
                    } else {
                        float eq = -(b + sqrt(pow(b, 2) - 4 * a * c + 4 * a * AD)) / (2 * a); //solves for x of the quadratic eq
                        result = eq * 100 / quadraticMinX;
                    }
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
                    //printf("%d\n", AD); //read raw result

                    sprintf(angleMessage, "Score: %d; Power: %0.0f   ", score, result); //display without extra decimal places 
                    OledDrawString(angleMessage);

                    //printf("Shot power: %f; delta: %f; flick timer: %f; required flicked delta: %f\n", result, delta, flickTimer, requiredFlickDelta);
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
                        //printf("Shot power: %f; delta: %f; flick timer: %f; required flicked delta: %f\n", result, delta, flickTimer, requiredFlickDelta);
                        //printf("random: %d\n", random);
                        //set important variables on flick to start projectile moving
                        flickTimer = delayBetweenFlicks;
                        time = 0;
                        initialVelocity = average * scaling;
                        state = FlyingThroughAir;

                        sprintf(angleMessage, "Score: %d; Power: %0.0f   ", score, average); //display without extra decimal places 
                        OledDrawString(angleMessage);
                        ClearOldReticle();
                    }

                    break;
                case FlyingThroughAir:
                    time += (diff) * mstos; //seconds, in theory
                    //controls projectile movement
                    projectileX = initialVelocity * time * cosf(shotAngle); //take radians
                    float startingY = minY; //set as float so we can do math on it
                    projectileY = startingY - (initialVelocity * time * sinf(shotAngle) - 0.5 * GRAVITY * pow(time, 2));

                    //stop it from going out of bounds. if it hits the floor, then stop
                    if (projectileY >= minY) {
                        printf("proj x: %f, target x: %d", projectileX, targetX);
                        //also check if we hit target
                        int pos = (int) projectileX;
                        printf("\npos : %d", pos);
                        //printf("\n boundaries %d, %d", targetX+targetRadius, targetX-targetRadius);
                        int boundaryHigh = targetX + targetRadius;
                        int boundaryLow = targetX - targetRadius;
                        if (pos <= boundaryHigh && pos >= boundaryLow) {
                            UpdateTarget();
                            score++;
                        }

                        projectileX = 0;
                        projectileY = minY;
                        state = Aiming;
                    }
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
            OledUpdate();
        }
    }
}

