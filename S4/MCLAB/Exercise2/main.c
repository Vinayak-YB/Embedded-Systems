/***************************************************************************//**
 * @file                    main.c
 * @author                  Vinayak Bhusthali
 * @date                    05/11/2026
 * @matriculation number    6028708
 * @e-mail contact          vinayak.bhustali@gmail.com
 *
 * @brief Description of the exercise
 * Exercise - 02: Interfacing External ICs
 *
 * All Pin Connections:
 * Port 2
 * - P2.0 -> S0(2), P2.1 -> S1(2)
 * - P2.2 -> S0(1), P2.3 -> S1(1)
 * - P2.4 -> CK
 * - P2.5 -> /CLR
 * - P2.6 -> SR(2)
 * - P2.7 -> QD(1)
 * Port 1
 * - P1.6 -> D5, P1.5 -> D6, P1.0 -> D7 (bonus part)
 *
 * Tasks Completed:
 * - Task 1: pause start state, play, pause, fast-forward, rewind - working
 * - Bonus: Rotation of light D5 - D7 synchronous to D1 - D4 - working
 * - Task 2: feedback.txt
 *
 ******************************************************************************/

// Include the given template
#include <templateEMP.h>

#define S0_LED BIT0 // S0 for shift register 2 (led)
#define S1_LED BIT1 // S1 for shift register 2 (led)
#define S0_BUTTON BIT2 //S0 for shift register 1 (button)
#define S1_BUTTON BIT3 //S1 for shift register 1 (button)
#define CLK BIT4 // Clock
#define CLR BIT5 // Clear
#define SR_LED BIT6 // ShiftRight for shift register 2
#define QD_BTN BIT7 // QD data out from shift register 1

#define BTN_REWIND  BIT3 // PB1
#define BTN_PAUSE   BIT2 // PB2
#define BTN_PLAY    BIT1 // PB3
#define BTN_FF      BIT0 // PB4

//Bonus part
#define LED_D5 BIT6
#define LED_D6 BIT5
#define LED_D7 BIT0

#define PAUSE 0
#define PLAY 1
#define FASTFORWARD 2
#define REWIND      3

unsigned char position = 0; //Led will be off initially
unsigned char rotation = 0;

// Clock pulse to shift registers
void pulseClock(void)
{
    P2OUT |= CLK;        // rising edge
    P2OUT &= ~CLK;       // reset clock
}

void showRotation(void)
{
    P1OUT &= ~(LED_D5 | LED_D6 | LED_D7);
    if (rotation == 1)
    {
        P1OUT |= LED_D5;
    }
    if(rotation == 2)
    {
        P1OUT |= LED_D6;
    }
    if(rotation == 3)
    {
        P1OUT |= LED_D7;
    }
}

void showPosition(unsigned char p)
{
    unsigned char i;

    // Reset all LED off
    P2OUT &= ~CLR;
    P2OUT |= CLR;

    //shift in a single 1 -> D1 on
    P2OUT |= SR_LED;
    P2OUT |= S0_LED;            // chip 2 to shift-right (S0 = 1, S1 = 0)
    P2OUT &= ~S1_LED;
    pulseClock();

    //shift in (p - 1) zeros -> the 1 moves to LED p
    P2OUT &= ~SR_LED;
    for (i = 1; i < p; i++)
      {
         pulseClock();
      }

    //Chip 2 back to hold
    P2OUT &= ~S0_LED;
}

void stepBackward(void)
{
    if (position <= 1)          // 0 (all off) or 1 -> wrap to D4
    {
        position = 4;
    }
    else
    {
        position = position - 1;
    }
    showPosition(position);

    //Bonus part
    if (rotation <= 1)          // 0 (all off) or 1 -> wrap to D7
    {
        rotation = 3;
    }
    else
    {
        rotation = rotation - 1;
    }
    showRotation();
}

void stepForward(void)
{
    if (position == 0 || position == 4)
    {
        P2OUT |= SR_LED;        // shift in a 1 -> wraps to D1
    }
    else
    {
        P2OUT &= ~SR_LED;       // shift in a 0 -> light moves on
    }

    P2OUT |= S0_LED;            // shift-right mode (S0 = 1, S1 = 0)
    pulseClock();
    P2OUT &= ~S0_LED;

    if (position == 4)
    {
        position = 1;
    }
    else
    {
        position = position + 1;
    }

    //Bonus part
    if (rotation == 3)
    {
        rotation = 1;
    }
    else
    {
        rotation = rotation + 1;    //from 0 (all led off)
    }
    showRotation();
}

unsigned char readButtons(void)
{
    unsigned char result = 0;
    unsigned char i;

    //chip 1 to LOAD mode (S0 = 1 and S1 = 1), one pulse
    P2OUT |= S0_BUTTON;
    P2OUT |= S1_BUTTON;
    pulseClock();

    //chip 1 to SHIFT RIGHT (S0 = 1, S1 = 0)
    P2OUT |= S0_BUTTON;
    P2OUT &= ~S1_BUTTON;

    //read QD four times; between the reads, one pulse
    for (i = 0; i < 4; i++)
    {
        if (P2IN & QD_BTN)
        {
            result |= (1 << i);     //read number i goes into bit i
        }
        pulseClock();               //move the next bit into QD
    }

    //chip 1 back to HOLD (S0 = 0, S1 = 0)
    P2OUT &= ~S0_BUTTON;
    P2OUT &= ~S1_BUTTON;

    return result;
}

// Main function - this one is called when the chip is connected to the power
void main(void)
{
  // Initialize controller
  initMSP();

  //Setup
  P2SEL &= ~(BIT6 | BIT7);
  P2SEL2 &= ~(BIT6 | BIT7);
  P2OUT = CLR;
  P2DIR = BIT0 | BIT1 | BIT2 | BIT3 | BIT4 | BIT5 | BIT6;
  P2OUT &= ~CLR;  // Reset all LED off
  P2OUT |= CLR;  //Reset release

  //Bonus part
  P1OUT &= ~(LED_D5 | LED_D6 | LED_D7);
  P1DIR |= LED_D5 | LED_D6 | LED_D7;

  unsigned char baseMode = PAUSE;
  unsigned int tickCount = 0;

  while (1)
    {
        __delay_cycles(5000);
        unsigned char b = readButtons();

        // PB3/PB2 set the persistent mode
        if (b & BTN_PLAY)  { baseMode = PLAY; }
        if (b & BTN_PAUSE) { baseMode = PAUSE; }

        unsigned char mode = baseMode;
        unsigned int period = 50;

        if (b & BTN_FF)
        {
            mode = FASTFORWARD; //Fastforward mode
        }
        if (b & BTN_REWIND)
        {
            mode = REWIND; //Rewind mode
        }

        if (mode == PLAY)
        {
            period = 50;  //Play mode
        }
        else if (mode == FASTFORWARD || mode == REWIND)
        {
            period = 25; //Goes faster
        }

        if (mode != PAUSE)
        {
            tickCount++;
            if (tickCount >= period)
            {
                tickCount = 0;
                if (mode == REWIND)
                {
                    stepBackward();
                }
                else
                {
                    stepForward();
                }
            }
        }
    }
}

