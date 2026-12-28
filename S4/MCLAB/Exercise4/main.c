/***************************************************************************//**
 * @file                    main.c
 * @author                  Vinayak Bhusthali
 * @date                    20/11/2026
 * @matriculation number    6028708
 * @e-mail contact          vinayak.bhustali@gmail.com
 *
 * @brief Description of the exercise
 * Exercise - 04: Dynamic Circuit Configuration
 *
 * Pin Connections:
 * - P3.6 -> PWM_PIN, CON4 left
 * - P1.3 -> INTERRUPT_PIN, from COMP_OUT (X7)
 * - P1.4 -> REL_STAT (X5),
 * - BUZZER (X1) -> CON4 middle pin
 * - DAC_IN (X2) -> CON4 right
 * - JP5: jumper on middle pin and right pin (VFO)
 *
 * Tasks Completed:
 * - Task 1a: relay switching, knock capture by interrupt, two melodies - works
 * - Task 1b: Text file with answers added
 *
 ******************************************************************************/

// Include the given template
#include <templateEMP.h>

#define NOTE_MS   250
#define GAP_MS    30
#define RELAY_MS  20

volatile unsigned char knocked = 0; //ISR sets this

// Port 1 interrupt
#pragma vector=PORT1_VECTOR
__interrupt void Port_1(void)
{
    knocked = 1;
    P1IE &= ~BIT3;
    P1IFG &= ~BIT3;
}

void delayMs(unsigned int ms)
{
    unsigned int i;
    for (i = 0; i < ms; i++)
    {
        __delay_cycles(1000);   // 1 ms at 1 MHz
    }
}

void stopNote(void)
{
    TA0CTL = MC_0; //stop timer
    P3SEL &= ~BIT6;
    P3OUT &= ~BIT6;
}

void playNote(unsigned int frequency)
{
    if (frequency == 0)
    {
        stopNote();
        return;
    }

    P3DIR |= BIT6; // P3.6 output
    P3SEL |= BIT6; // P3.6 - TA0.2 timer
    TA0CCTL2 = OUTMOD_3;
    TA0CCR0 = 1000000 / frequency;
    TA0CCR2 = TA0CCR0 / 2; // 50% duty cycle
    TA0CTL = TASSEL_2 + MC_1 + TACLR; // SMCLK
}

unsigned int melody1[] = {494, 659, 784, 740, 659, 988, 880, 740};
unsigned int melody2[] = {659, 784, 740, 622, 698, 494};

void playMelody(const unsigned int *melody, unsigned char length)
{
    unsigned char i;
    for (i = 0; i < length; i++)
    {
        playNote(melody[i]);
        delayMs(NOTE_MS);
        stopNote();
        delayMs(GAP_MS);
    }
}

// Main function - this one is called when the chip is connected to the power
void main(void)
{
  // Initialize controller
  initMSP();

  unsigned int t;
  unsigned char count;

  P1OUT &= ~BIT4;
  P1DIR |= BIT4;

  P3OUT &= ~BIT6;
  P3DIR |= BIT6;

  P1DIR &= ~BIT3;
  P1REN &= ~BIT3;
  P1IES &= ~BIT3; //knock
  P1IFG &= ~BIT3; //clear
  P1IE  |= BIT3; // enable interrupt
  __enable_interrupt();

  while (1)
  {
      while (!knocked) { }
      delayMs(100);

      count = 1;
      knocked = 0;
      P1IFG &= ~BIT3;
      P1IE  |= BIT3;

      for (t = 0; t < 10000; t++)
      {
          __delay_cycles(100);
          if (knocked)
          {
              count = 2;
              break;
          }
      }
      P1IE &= ~BIT3;

      P1OUT |= BIT4; // relay on: buzzer -> PWM_PIN
      delayMs(RELAY_MS);

      if (count == 1)
      {
          playMelody(melody1, sizeof(melody1) / sizeof(melody1[0]));
      }
      else
      {
          playMelody(melody2, sizeof(melody2) / sizeof(melody2[0]));
      }

      P1OUT &= ~BIT4; // relay off
      delayMs(RELAY_MS);
      delayMs(100);
      knocked = 0;
      P1IFG &= ~BIT3;
      P1IE  |= BIT3;
  }
}
