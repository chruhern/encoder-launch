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

// 
#define ZERO  0
#define ONE 1
#define INC 4


typedef enum {
    zero, one, two, three
} encoderstate; // encoder states 
static encoderstate state = zero;



/**
 * @function QEI_Init(void)
 * @param none
 * @brief  Enables the Change Notify peripheral and sets up the interrupt, anything
 *         else that needs to be done to initialize the module. 
 * @return SUCCESS or ERROR (as defined in BOARD.h)
 */
char QEI_Init(void);

/***
 QEI STATE MACHINE 
 */
int QEI_StateMachine(char A, char B);


/**
 * @function QEI_GetPosition(void) 
 * @param none
 * @brief This function returns the current count of the Quadrature Encoder in ticks.      
*/
int QEI_GetPosition(void);

void QEI_ResetPosition(void);