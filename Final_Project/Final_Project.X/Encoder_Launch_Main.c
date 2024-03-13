/* 
 * File:   Encoder_Launch_Main.c
 * Author: herna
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

/*
 * 
 */

#define MSDIFF 10  
//equation constants for flex sensor fitting to % of 
#define a 0.0941
#define b -12.4592
#define c 968.8005
#define quadraticMinX 66.202 //the x value at the min of the quadratic eq
#define quadraticMinY 556.389
#define quadraticMaxY 968.801
#define lowThreshold 50
#define avgSize 20
#define deleteX 10
#define baseFlickDelta 15
#define GRAVITY 9.80665
#define startY 31
#define delayBetweenFlicks 1
#define scaling 0.35
#define degtorad 0.01745329252
float projectileX = 0; //128
float projectileY = startY; //32
int oldProjX = 0;
int oldProjY = startY;
char anglemess[200];
float shotAngle;

int main(int argc, char** argv) {
    BOARD_Init();
    PWM_Init();
    printf("\nFlex sensor read initializing\n");
    AD_Init();
    AD_AddPins(AD_A1);
    TIMERS_Init();
    QEI_Init();
    unsigned int oldMs = 0;
    float flickTimer = 0;
    float result = -1; //if you see this number, an error has occurred
    float oldResult = 0;

    //objects in world are defined as float coordinates x and y, with radius r

    //store last captured data
    float previousData[avgSize];
    for (int i = 0; i < avgSize; i++) {
        previousData[i] = 0;
    }
    int index = 0;
    float requiredFlickDelta = 5;
    OledInit();
    //OledSetPixel(0, 16, OLED_COLOR_WHITE);
    OledUpdate();
    float time = 0;
    float initialVelocity = 0;
    //float shotAngle = M_PI/4; //45 degrees 
    //float shotAngle = M_PI / 4;
    bool shouldMove = false;
    while (1) {

        if (!shouldMove) {
            shotAngle = Get_Degree()*0.01745329252;
            sprintf(anglemess, "Angle(rad): %f", shotAngle);
            OledDrawString(anglemess);
            OledUpdate();
        }


        unsigned int ms = TIMERS_GetMilliSeconds();
        if (ms - oldMs >= MSDIFF) { //one ms has passed   

            //            OledSetPixel(x, y, OLED_COLOR_WHITE);
            //            OledUpdate();
            //            x++;
            //            if (x >= 128){
            //                x =0;
            //                y++;
            //            }

            //replace this with actual displacement

            //change = initial velocity * time *
            float diff = ms - oldMs;
            oldMs = ms;
            OledDrawString(anglemess);
            OledUpdate();
            if (shouldMove) {
                time += (diff)*0.001; //seconds, in theory
                projectileX = initialVelocity * time * cosf(shotAngle); //take radians
                //projectileY = startY;
                float startingY = startY;
                projectileY = startingY - (initialVelocity * time * sinf(shotAngle) - 0.5 * GRAVITY * pow(time, 2));
            }
            //stop it from going out of bounds. if it hits the floor, then stop
            if (projectileY >= startY) {
                projectileY = startY;
                //shouldMove = false;
            }
            if (projectileY < 0) {
                projectileY = 0;
            }
            if (projectileX > OLED_DRIVER_PIXEL_COLUMNS) {
                projectileX = OLED_DRIVER_PIXEL_COLUMNS;
            }
            //projectileX++;
            //projectileY++;
            int oldX = (int) oldProjX;
            int x = (int) projectileX;
            int oldY = (int) oldProjY;
            int y = (int) projectileY;
            OledSetPixel(oldX, oldY, OLED_COLOR_BLACK);
            OledSetPixel(x, y, OLED_COLOR_WHITE);
            OledUpdate();
            oldProjX = projectileX;
            oldProjY = projectileY;
            //printf("time: %f, x: %f, x int: %d, y:%f, y int: %d\n", time, projectileX, x, projectileY, y);

            //printf("%d\n", ms-oldMs); //check how much time passed ...
            unsigned int AD = AD_ReadADPin(AD_A1);
            //printf("%d\n", flexRead);


            //mapping to shot power:
            //want to make it less noisy?
            //66 points
            //equation p1 *x^2 + p2*x + p3 = y
            //solved for -(b+sqrt(b^2-4*a*c+4*a*y))/(2*a) using matlab 
            //980 = 0%
            //730 = 50%
            //560 = 100%
            if (AD < quadraticMinY) {
                result = 100;
            } else if (AD > quadraticMaxY) {
                result = 0;
            } else {
                float eq = -(b + sqrt(pow(b, 2) - 4 * a * c + 4 * a * AD)) / (2 * a); //solves for x of the quadratic eq
                result = eq * 100 / quadraticMinX;
            }
            float delta = AD - oldResult; //abs(result - oldResult);
            oldResult = AD;

            requiredFlickDelta = baseFlickDelta + result / 10; //adjust sensitivity as finger tightens

            previousData[index] = result;
            index++;
            if (index >= avgSize) {
                index = 0;
            }
            if (flickTimer > 0) {
                flickTimer -= (diff)*0.001;
            }
            //flick detection: when it hits 0 or near zero, and the difference between last value is high
            //printf("Shot power: %f; delta: %f; flick timer: %f\n", result, delta, flickTimer); 
            if (delta >= requiredFlickDelta && flickTimer <= 0) { //result <= lowThreshold &&
                for (int i = 0; i < deleteX; i++) { //get rid of last x numbers by setting to 0
                    previousData[index] = 0;
                    index--;
                    if (index < 0) {
                        index = avgSize - 1;
                    }
                }

                float average = 0;
                for (int i = 0; i < avgSize; i++) { //take average of non-zero
                    average += previousData[i];
                }
                average /= avgSize - deleteX;
                printf("\nflick detected! Captured shot power: %f\n", average);

                flickTimer = delayBetweenFlicks;
                time = 0;
                shouldMove = true;
                initialVelocity = average * scaling;
            }

            //sprintf(oledstring, "Lab 4\r\n yaw: %lf\r\n pitch: %lf\r\n roll: %lf\r\n", angles.psi, angles.theta, angles.phi);
            //OledDrawString(oledstring);
            //OledSetPixel(0, 0, 1);
            //OledUpdate();
        }
    }
}

