/* 
 * File:   RotaryEncoder.c
 * Author: herna
 *
 * Created on March 8, 2024, 4:22 PM
 */

#include "RotaryEncoder.h"

#define SAM
#ifdef SAM
#include "QEI.h"
#include "BOARD.h"
#include <stdio.h>
#include "serial.h"
#include <xc.h>
#include <sys/attribs.h>
#include <stdbool.h>
#include "pwm.h"

#define positionMax 23
#define degreesMax 89
#define degreesMin 0
#define positionConversion 24
#define RGBMax 255 
#define COLORSTEP 6
#define RGBDiv RGBMax/COLORSTEP

enum directions {
    clockwise,
    counter_clockwise
};

enum directions direction = clockwise;
enum directions oldDirection = clockwise;

enum QEI_STATES {
    zero_zero,
    one_zero,
    one_one,
    zero_one
};
enum QEI_STATES state = zero_zero;
enum QEI_STATES oldState = zero_zero;

//module level variables
int position = 0; //how much has turned since last reset
float PosInDeg = 0;
float DEGperTICK = 3.913043478;
//clockwise is positive increment, ccw is negative
int statesCount = 0; //use to check that enough states have been cycled through for a rotation
//consider state 00 as 0 states count
//only increment states count if direction stays consistent

char QEI_Init(void) {
    // INIT Change notify
    CNCONbits.ON = 1; // Change Notify On
    CNENbits.CNEN15 = 1; //enable one phase
    CNENbits.CNEN16 = 1; //enable other phase
    int temp = PORTD; // this is intentional to ensure a interrupt occur immediately upon enabling
    IFS1bits.CNIF = 0; // clear interrupt flag
    IPC6bits.CNIP = 1; //set priority
    IPC6bits.CNIS = 3; // and sub priority
    IEC1bits.CNIE = 1; // enable change notify

    // the rest of the function goes here
    QEI_ResetPosition();
    //printf("count: %d dir: %d oldDir: %d\n",statesCount, direction, oldDirection);
    PWM_Init();
    PWM_AddPins(PWM_PORTZ06 | PWM_PORTY12 | PWM_PORTY04);
    PWM_SetDutyCycle(PWM_PORTY04, MIN_PWM); //R
    PWM_SetDutyCycle(PWM_PORTY12, MIN_PWM); //G
    PWM_SetDutyCycle(PWM_PORTZ06, MAX_PWM); //B
    return 0;
}

int ConvertColor(int color) {
    float math = color;
    if (math < 0) {
        math = 0;
    }
    if (math > RGBMax) {
        math = RGBMax;
    }

    math = math - 255; //invert
    if (math < 0) { //absolute value
        math = math * -1;
    }
    math = math / 255;
    math = MAX_PWM * math; //convert to pwm duty cycle scale
    return math;
}

void SetColor() {
    int R = 0;
    int G = 0;
    int B = 0;

    int usingPosition = position;
    if (position < 0) { //convert negative to positive
        usingPosition = positionConversion + position;
    }
    //set color based on position zone
    if (usingPosition >= 0 && usingPosition <= 6) {
        R = RGBMax;
        G = RGBMax - (RGBDiv * usingPosition); // - RGBDivided * usingPosition;
        B = 0;
    } else if (usingPosition >= 7 && usingPosition <= 12) {
        usingPosition = usingPosition - COLORSTEP; //align with color region
        R = RGBMax - (RGBDiv * usingPosition);
        G = 0;
        B = (RGBDiv * usingPosition);
    } else if (usingPosition >= 13 && usingPosition <= 18) {
        usingPosition = usingPosition - COLORSTEP * 2; //align with color region
        R = 0;
        G = (RGBDiv * usingPosition);
        B = RGBMax - (RGBDiv * usingPosition);
    } else if (usingPosition >= 19 && usingPosition <= 23) {
        usingPosition = usingPosition - COLORSTEP * 3; //align with color region
        R = (RGBDiv * usingPosition);
        G = RGBMax;
        B = 0;
    }

    //printf("R: %d G: %d B: %d\n", R, G, B);

    //convert 0 to 1000
    R = ConvertColor(R);
    G = ConvertColor(G);
    B = ConvertColor(B);
//commented out for now
//    PWM_SetDutyCycle(PWM_PORTY04, R); //R
//    PWM_SetDutyCycle(PWM_PORTY12, G); //G
//    PWM_SetDutyCycle(PWM_PORTZ06, B); //B
    //printf("Converted: R: %d G: %d B: %d\n", R, G, B);

}

void RunStateMachine() {
    int A = PORTDbits.RD6; // pin 36 
    int B = PORTDbits.RD7; // pin 37 
    //determine which state we should be in now
    //as long as direction is consistent progress state count
    switch (state) {
        case zero_zero: //can go to 10 or 01 //base state
            //printf("case 00\n");
            if (!A && B) { //01 
                direction = counter_clockwise;
                state = zero_one;
            } else if (A && !B) { //10
                direction = clockwise;
                state = one_zero;
            }
            break;
        case one_zero: // can go to 00 or 11 
            //printf("case 10\n");
            if (!A && !B) { //00
                direction = counter_clockwise;
                state = zero_zero;
            }
            if (A && B) { //11  
                direction = clockwise;
                state = one_one;
            }
            break;
        case one_one: // can go to 10 or 01
            //printf("case 11\n");
            if (A && !B) { //10 
                direction = counter_clockwise;
                state = one_zero;
            }
            if (!A && B) { //01  
                state = zero_one;
                direction = clockwise;
            }
            break;
        case zero_one: //can go to 11 or 00
            //printf("case 01\n");
            if (A && B) { //11 
                state = one_one;
                direction = counter_clockwise;
            }
            if (!A && !B) { //00 
                direction = clockwise;
                state = zero_zero;
            }
            break;
    }
    //printf("oldDir: %d\n", oldDirection);
    //only run if state changed
    if (state != oldState) {
        oldState = state;
        //printf("state changed\n");
        //check if direction changed

        if (direction != oldDirection) { //if dir changed reset state count
            oldDirection = direction;
            statesCount = 1; //this counts as a state increase?
            //printf("direction changed\n");
        } else { //if dir is consistent then increment state count
            statesCount++;
        }

        if (statesCount >= 4) {
            statesCount = 0;
            //change position based on direction
            if (direction == clockwise) {
                position++;
                if (PosInDeg > degreesMin) {
                    PosInDeg -= DEGperTICK;
                }
                

            } else {
                position--;
                if (PosInDeg < degreesMax) {
                    PosInDeg += DEGperTICK;
                }
            }
            if (position > positionMax || position < -positionMax) { //rollover if passed 
                position = 0;

            }
            printf("count: %d\n", position);
            printf("degrees/tick: %f\r\n", PosInDeg);
            SetColor();
        }
    }
    //printf("A: %d B: %d count: %d dir: %d\n", A, B, statesCount, direction);
}

void __ISR(_CHANGE_NOTICE_VECTOR) ChangeNotice_Handler(void) {
    static char readPort = 0;
    readPort = PORTD; // this read is required to make the interrupt work
    IFS1bits.CNIF = 0; //clear interrupt
    //anything else that needs to happen goes here
    RunStateMachine();
}

int QEI_GetPosition(void) {
    return position;
}

float Get_Degree(void){
    return PosInDeg;
}

void QEI_ResetPosition() {
    position = 0;
    statesCount = 0;
    direction = clockwise;

    int A = PORTDbits.RD6; // pin 36 
    int B = PORTDbits.RD7; // pin 37 
    //set initial state 
    if (!A && !B) {
        state = zero_zero;
    } else if (A && !B) {
        state = one_zero;
    } else if (A && B) {
        state = one_one;
    } else if (!A && B) {
        state = zero_one;
    }

    return;
}


#endif 


#define testencoder
#ifndef testencoder

int main(void) {
    BOARD_Init();
    QEI_Init();

}
#endif