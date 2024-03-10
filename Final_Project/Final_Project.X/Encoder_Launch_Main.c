/* 
 * File:   Encoder_Launch_Main.c
 * Author: herna
 *
 * Created on March 8, 2024, 4:13 PM
 */

#include <stdio.h>
#include <stdlib.h>
<<<<<<< HEAD


#ifdef MAIN
int main(void){
    
=======
#include <stdbool.h>
#include <math.h>
#include "AD.h"
#include "BOARD.h"
#include "timers.h"
/*
 * 
 */

#define MSDIFF 20  
//equation constants for flex sensor fitting to % of 
#define a 0.0941
#define b -12.4592
#define c 968.8005
#define quadraticMinX 66.202 //the x value at the min of the quadratic eq
#define quadraticMinY 556.389
#define quadraticMaxY 968.801
#define lowThreshold 50
#define requiredFlickDelta 15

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
            if (y < quadraticMinY){
                result = 100;
            }
            else if (y > quadraticMaxY){
                result = 0;
            }
            else{ 
                float eq = -(b+sqrt(pow(b,2)-4*a*c+4*a*y))/(2*a); //solves for x of the quadratic eq
                result = eq * 100/quadraticMinX;
            } 
            float delta = oldResult-result;//abs(result - oldResult);
            oldResult = result;
            printf("Shot power: %f; delta: %f\n", result, delta);
            
            //flick detection: when it hits 0 or near zero, and the difference between last value is high
            if (result <= lowThreshold && delta >= requiredFlickDelta){
                printf("\nflick detected!\n");
            }
            //
            
        } 
        
    }
>>>>>>> 860d84db49064de3e86c29584c89d6f30f597fbd
}

#endif