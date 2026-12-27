/***************************************************************************//**
 * @file                    main.c
 * @author                  Vinayak Bhusthali
 * @date                    13/11/2026
 * @matriculation number    6028708
 * @e-mail contact          vinayak.bhustali@gmail.com
 *
 * @brief Description of the exercise
 * Exercise - 03: Pulse Width Modulation
 *
 * Pin Connections:
 * - P3.6 -> BUZZER (X1), also knock sensor (JP5: middle pin is connected to VFO)
 * - P1.3 -> PB5 (X11)
 * - P1.4 -> PB6 (X12), pause/resume
 *
 * Tasks Completed:
 * - Task 1a: two melodies with PWM, arrays, 1s pause - working
 * - Task 1b: PB5 interrupt, 1 press = melody 1, 2 presses = melody 2 - working
 * - Task 1c: knock detection with P3IN - working
 * - Task 1d: PB6 pause/resume - working
 * - Task 2: feedback.txt
 *
 ******************************************************************************/

// Include the given template
#include <templateEMP.h>
#define NOTE_MS 250
#define GAP_MS  30

// #define autoplay -> part a: both melodies at start
// not defined      -> part b: PB5 interrupt selects the melody
//#define autoplay

volatile unsigned char pressed = 0;
unsigned char noteIndex = 0;
unsigned char paused = 0;
#pragma vector=PORT1_VECTOR
__interrupt void Port_1(void)
{
    pressed = 1;
    P1IE &= ~BIT3;
    P1IFG &= ~BIT3; //clear P1.3
}


void delayMs(unsigned int ms)
{
    unsigned int i;
    for (i = 0; i < ms; i++)
    {
        __delay_cycles(1000);
    }
}

void stopNote(void)
{
    TACTL = MC_0; // stop timer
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
    P3SEL |= BIT6; // TA0.2 timer func
    TACCTL2 = OUTMOD_3; // set/reset mode
    TACCR0 = 1000000 / frequency;
    TACCR2 = TACCR0 / 2; // 50% duty cycle
    TACTL = TASSEL_2 + MC_1 + TACLR; // SMCLK, up mode, reset the counter
}

unsigned int melody1[] = {494, 659, 784, 740, 659, 988, 880, 740};
unsigned int melody2[] = {659, 784, 740, 622, 698, 494};

void playMelody(const unsigned int *melody, unsigned char length)
{
    unsigned int ms;
    while (noteIndex < length)
    {
        playNote(melody[noteIndex]);
        for (ms = 0; ms < NOTE_MS; ms++)
        {
            delayMs(1);
            if (!(P1IN & BIT4)) // PB6 pressed -> pause
            {
                stopNote();
                delayMs(50); // debounce
                while (!(P1IN & BIT4)) { }
                delayMs(50);
                paused = 1;
                return;
            }
        }
        stopNote();
        delayMs(GAP_MS);
        noteIndex++;
    }
    noteIndex = 0;
    paused = 0;
}


// Main function - this one is called when the chip is connected to the power
void main(void)
{
  // Initialize controller
  initMSP();

#ifdef autoplay
  playMelody(melody1, sizeof(melody1) / sizeof(melody1[0]));
  delayMs(1000); // 1sec pause between 1,2
  playMelody(melody2, sizeof(melody2) / sizeof(melody2[0]));
  while (1) { }
#endif

#ifndef autoplay
  unsigned int t;
  unsigned char count;
  const unsigned int *cur = melody1;
  unsigned char curLen = 0;

  P3DIR &= ~BIT6; // P3.6 input (piezo sensor)
  P3SEL &= ~BIT6;
  P3REN |= BIT6;
  P3OUT &= ~BIT6;

  P1DIR &= ~BIT3; // PB5
  P1REN |= BIT3;
  P1OUT |= BIT3;
  P1IES |= BIT3;
  P1IFG &= ~BIT3;
  P1IE  |= BIT3;
  P1DIR &= ~BIT4; // PB6 is an input
  P1REN |= BIT4;
  P1OUT |= BIT4;
  __enable_interrupt();
  serialPrintln("Start");
  while (1)
  {
      // wait for PB5, a knock, or PB6 if pause
      while (!pressed && !(P3IN & BIT6) && !(paused && !(P1IN & BIT4))) { }

      if (paused && !(P1IN & BIT4))
      {
          delayMs(50); // debounce logic
          while (!(P1IN & BIT4)) { }
          delayMs(50);
          paused = 0;
      }
      else // PB5/knock
      {
          if (pressed)
          {
              delayMs(50);
              while (!(P1IN & BIT3)) { }
              delayMs(50);
          }
          else
          {
              delayMs(100); // knock: let the piezo ring out
          }

          count = 1;
          pressed = 0;
          P1IFG &= ~BIT3;
          P1IE  |= BIT3;

          for (t = 0; t < 10000; t++) // 1sec wait
          {
              __delay_cycles(100);
              if (pressed || (P3IN & BIT6))
              {
                  count = 2;
                  break;
              }
          }

          if (count == 1)
          {
              cur = melody1;
              curLen = sizeof(melody1) / sizeof(melody1[0]);
          }
          else
          {
              cur = melody2;
              curLen = sizeof(melody2) / sizeof(melody2[0]);
          }
          noteIndex = 0; // start from top
          paused = 0;
      }

      P1IE &= ~BIT3;
      P3REN &= ~BIT6;

      playMelody(cur, curLen);

      P3DIR &= ~BIT6; // P3.6  (piezo)
      P3OUT &= ~BIT6;
      P3REN |= BIT6;
      delayMs(100);
      pressed = 0;
      P1IFG &= ~BIT3;
      P1IE  |= BIT3;
  }
#endif
}
