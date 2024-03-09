/* 
 * File:   RotaryEncoder.c
 * Author: herna
 *
 * Created on March 8, 2024, 4:22 PM
 */

#include "RotaryEncoder.h"


int QEIcounter, newtime, oldtime;

char QEI_Init(void) {
    // CN interrupt
    CNCONbits.ON = 1; // Change Notify On
    CNENbits.CNEN15 = 1; //enable one phase
    CNENbits.CNEN16 = 1; //enable other phase
    int temp = PORTD; // this is intentional to ensure a interrupt occur immediately upon enabling
    IFS1bits.CNIF = 0; // clear interrupt flag
    IPC6bits.CNIP = 1; //set priority
    IPC6bits.CNIS = 3; // and sub priority
    IEC1bits.CNIE = 1; // enable change notify

    QEIcounter = 4; //initializing QEI counter
    state = zero; // initializing QEI state machine 

    TIMERS_Init(); // Initializing TIMERS
    newtime = 0; // holds timers
    oldtime = 0; // holds previous timers



}

int QEI_StateMachine(char A, char B) {
    // each state checks for forward and backwards direction
    switch (state) {
        case zero:
            if ((A == ONE)&(B == ZERO)) {
                QEIcounter += INC;
                state = one;
            } else if ((B == ONE)&(A == ZERO)) {
                QEIcounter -= INC;
                state = three;
            }
            break;
        case one:
            if ((B == ONE)&(A == ONE)) {
                state = two;
                QEIcounter += INC;
            } else if ((A == ZERO)&(B == ZERO)) {
                QEIcounter -= INC;
                state = zero;
            }
            break;
        case two:
            if ((A == ZERO)&(B == ONE)) {
                QEIcounter += INC;
                state = three;
            } else if ((B == ZERO)&(A == ONE)) {
                QEIcounter -= INC;
                state = one;
            }
            break;
        case three:
            if ((B == ZERO)&(A == ZERO)) {
                QEIcounter += INC;
                state = zero;
            } else if ((A == ONE)&(B == ONE)) {
                QEIcounter -= INC;
                state = two;
            }
            break;
    }

}

int QEI_GetPosition(void) {
    return (QEIcounter);
}

void QEI_ResetPosition(void) {
    // check for bounds
    if ((QEI_GetPosition() <= 360)&(QEI_GetPosition() >= 0)) {
        QEIcounter = QEIcounter;
    } else if (QEI_GetPosition() > 360) {
        QEIcounter = 0;
    } else if (QEI_GetPosition() < 0) {
        QEIcounter = 360;
    }
    // print current state details 
    printf("current position: %d\r\n", QEI_GetPosition());
    printf("current state: %d\r\n", state);
    printf("\r\n");
} 

void __ISR(_CHANGE_NOTICE_VECTOR) ChangeNotice_Handler(void) {
    static char readPort = 0;
    readPort = PORTD; // this read is required to make the interrupt work
    IFS1bits.CNIF = 0; // clear interrupt flag

    //read pin data 
    char A = PORTDbits.RD6; // pin 36
    char B = PORTDbits.RD7; // pin 37

    newtime = TIMERS_GetMilliSeconds();
    if (newtime - oldtime >= 2) { // check timers for de-bounce  
        QEI_ResetPosition();    // check position
        QEI_StateMachine(A, B); // call QEI state machine 
        oldtime = newtime;  // reset timers 
    }
} // ISR 