/** Descriptive File Name

  @Author
    Christian Hernandez 

  @File Name
    RotaryEncoder.h

  @Summary
    This library holds needed functions to operate rotary encoder for 
    the encoder-launch game. 
 
 */
#include <stdio.h>
#include <stdlib.h>
#include <xc.h>
#include <sys/attribs.h>
#include <timers.h>
#include <pwm.h>

/***
 PUBLIC DEFINES 
 */
#define ZERO  0
#define ONE 1
#define INC 1
#define MAX_ANGLE 90
#define MIN_ANGLE 0

#ifdef test
typedef enum {
    zero, one, two, three
} encoderstate; // encoder states 
static encoderstate state = two;
#endif


/***
 QEI INIT 
 */
char QEI_Init(void);

/***
 QEI STATE MACHINE 
 */
int QEI_StateMachine(char A, char B);


/***
 QEI GET POSTION 
 */
int QEI_GetPosition(void);

/***
 QEI RESET POSITION 
 */
void QEI_ResetPosition(void);


float Get_Degree(void);