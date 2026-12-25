/*
 * Exercise Sheet 1 - Task 1: Digital I/O and Interrupts
 *
 * PIN :
 * PB5 -> P1.3 (input, active low)
 * PB6 -> P1.4 (input, active low)
 *
 * LED :
 * D7 (blue) -> P1.0
 * D6 (red) -> P1.5
 * D5 (green) -> P1.6
 * D9 (yellow) -> P1.7
 *
 * Vinayak Bhusthali
 * Matriculation No. 6028708
 */

// Include the given template
#include <templateEMP.h>

//Switch for the PB5 readout method.
//#define polling active -> PB5 is polled (as in task 1a/1b)
//#define polling disabled -> PB5 is read via interrupt (task 1c)
//#define polling

#ifndef polling
volatile unsigned char isrPB5 = 0;
#endif

// Task 1.b
// Controls the red LED D6 and the yellow LED D9.
void setD6D9(unsigned char on)
{
    if (on)
    {
        P1OUT |= BIT5;      // D6 on
        P1OUT &= ~BIT7;     // D9 off
    }
    else
    {
        P1OUT &= ~BIT5;     // D6 off
        P1OUT |= BIT7;      // D9 on
    }
}


// Main function - this one is called when the chip is connected to the power
void main(void) {

  // Initialize controller - *ALWAYS* call this *FIRST*. It's in the template,
  // so you have to include that as well. See the lecture notes for details.
  initMSP();

  // LEDs (P1.0, P1.5, P1.6, P1.7) are outputs
  P1DIR |= BIT0 | BIT5 | BIT6 | BIT7;
  // Buttons (P1.3, P1.4) are inputs
  P1DIR &= ~BIT3 & ~BIT4;

  P1REN |= BIT3 | BIT4;
  P1OUT &= ~(BIT0 | BIT5 | BIT6 | BIT7);
  P1OUT |= BIT3 | BIT4;

  #ifndef polling
    isrPB5 = (P1IN & BIT3) == 0;
    if (isrPB5)
    {
       P1IES &= ~BIT3;
    }
    else
    {
      P1IES |= BIT3;
    }
    P1IFG &= ~BIT3;
    P1IE  |= BIT3;
    __enable_interrupt();
  #endif

  //Variables
    unsigned char rawPB5 = 0;
    unsigned char rawPB6 = 0;
    unsigned char acceptedPB5 = 2; //Adding 2 here so starting state gets applied
    unsigned char acceptedPB6 = 2; //same here too. 2 = unknown
    unsigned char tempPB5 = 1;
    unsigned char tempPB6 = 1;

  while (1)
  {

    #ifdef polling
        rawPB5 = (P1IN & BIT3) == 0;  // polling
    #endif
    #ifndef polling
        rawPB5 = isrPB5;              // interrupt
    #endif
          // PB6 is polled
        rawPB6 = (P1IN & BIT4) == 0;

        if ((rawPB5 != acceptedPB5)||(rawPB6 != acceptedPB6))
        {
            tempPB5 = rawPB5;
            tempPB6 = rawPB6;
            __delay_cycles(20000);
    #ifdef polling
            rawPB5 = (P1IN & BIT3) == 0;
    #endif
    #ifndef polling
            rawPB5 = isrPB5;
    #endif
              rawPB6 = (P1IN & BIT4) == 0;

            if ((rawPB5 == tempPB5)&&(rawPB6 == tempPB6))
            {
                acceptedPB5 = rawPB5;
                acceptedPB6 = rawPB6;
            }
            else
            {
                continue;
            }

            P1OUT &= ~(BIT0 | BIT6);

            if ((acceptedPB5 == 0) && (acceptedPB6 == 0))
            {
                serialPrintln("STATE 1");
                setD6D9(0);
            }
            else if ((acceptedPB5 == 1) && (acceptedPB6 == 0))
            {
                serialPrintln("STATE 2");
                setD6D9(1);
                // Clockspeed = 1 Mhz -> 1 Instruction = 1 uS -> 250 ms = 250,000 Instructions
                // This won't delay exactly 250 ms due to some overhead, but it's close enough for now.
                __delay_cycles(250000);
                setD6D9(0);
            }
            else if ((acceptedPB5 == 0) && (acceptedPB6 == 1))
            {
                serialPrintln("STATE 3");
                P1OUT |= BIT6;
                setD6D9(0);
            }
            else
            {
                serialPrintln("STATE 4");
                P1OUT |= BIT0;
                setD6D9(0);
            }
        }
  }

}
//Task 1.c
// Port 1 interrupt service routine (only compiled if not defined 'polling')
#ifndef polling
#pragma vector=PORT1_VECTOR
__interrupt void Port_1(void)
{
    if (P1IFG & BIT3)
    {
        if (P1IN & BIT3)
        {
            isrPB5 = 0;
            P1IES |= BIT3;
        }
        else
        {
            isrPB5 = 1;
            P1IES &= ~BIT3;
        }
        P1IFG &= ~BIT3;
    }
}
#endif
