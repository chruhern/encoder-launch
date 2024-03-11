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

int main(int argc, char** argv) {
    BOARD_Init();
    printf("\nFlex sensor read initializing\n");
    AD_Init();
    AD_AddPins(AD_A1);
    TIMERS_Init();
    unsigned int oldMs = 0;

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
    while (1) {
        unsigned int ms = TIMERS_GetMilliSeconds();
        if (ms - oldMs >= MSDIFF) { //one ms has passed   
            //printf("%d\n", ms-oldMs); //check how much time passed ...
            oldMs = ms;
            unsigned int y = AD_ReadADPin(AD_A1);
            //printf("%d\n", flexRead);


            //mapping to shot power:
            //want to make it less noisy?
            //66 points
            //equation p1 *x^2 + p2*x + p3 = y
            //solved for -(b+sqrt(b^2-4*a*c+4*a*y))/(2*a) using matlab 
            //980 = 0%
            //730 = 50%
            //560 = 100%
            if (y < quadraticMinY) {
                result = 100;
            } else if (y > quadraticMaxY) {
                result = 0;
            } else {
                float eq = -(b + sqrt(pow(b, 2) - 4 * a * c + 4 * a * y)) / (2 * a); //solves for x of the quadratic eq
                result = eq * 100 / quadraticMinX;
            }
            float delta = y-oldResult; //abs(result - oldResult);
            oldResult = y;

            requiredFlickDelta = baseFlickDelta + result / 10; //adjust sensitivity as finger tightens

            previousData[index] = result;
            index++;
            if (index >= avgSize) {
                index = 0;
            }
            //flick detection: when it hits 0 or near zero, and the difference between last value is high
            printf("Shot power: %f; delta: %f\n", result, delta);
            if (delta > 5) {
            }
            if (delta >= requiredFlickDelta) { //result <= lowThreshold &&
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
            }
        }
    }
}

