/***************************************************************************//**
 * @file                    main.c
 * @author                  Vinayak Bhusthali
 * @date                    23/12/2026
 * @matriculation number    6028708
 * @e-mail contact          vinayak.bhustali@gmail.com
 *
 * @brief Description of the exercise 7
 * Exercise - 07: Project Implementation, 3: serial command line tool
 * The user types commands in a terminal (9600 baud, 8N1).
 * The line is collected by receiveLine() and executed by parseCommand():
 *   enable|disable D1 ... D7 switch LED (D7 is the heater indicator)
 *   enable|disable heater switch the heater (output X10, also lights D7)
 *   read pb - state of the buttons PB1 - PB6 (1 = pressed)
 *   read pot | ldr | ntc - analog value 0 - 1023 (ADC10)
 *   tone <Hz> <ms> - play a tone on the buzzer (100 - 5000 Hz, 1 - 5000 ms)
 *   -v = verbose mode
 *   Wrong input = error message
 *   As a safety function, the heater is switched off when the NTC shows high temperature.
 *
 * Pin Connections:
 * - P2.0 -> S0(2), P2.1 -> S1(2)   (SR 2, LED D1 - D4)
 * - P2.2 -> S0(1), P2.3 -> S1(1)   (SR 1, buttons PB1 - PB4)
 * - P2.4 -> CK, P2.5 -> /CLR, P2.6 -> SR(2), P2.7 <- QD(1)
 * - P3.0 -> K4 (D5, green LED), P3.2 -> K3 (D6, red LED)
 * - P3.1 -> X10 (HEATER), drives D7 also
 * - P3.6 -> X1 (BUZZER), PWM output TA0.2
 * - P1.3 <- X11 (PB5), P1.4 <- X12 (PB6)
 * - P1.0 <- X6 (U_POT), P1.6 <- K2 (LDR), P1.5 <- X9 (U_NTC)
 *
 * Tasks Completed:
 * - Task 1: serial command line tool with all commands above - working
 * - Task 2: feedback.txt - written
 ******************************************************************************/


// Include the given template
#include <templateEMP.h>

#define LINE_MAX 30 //Command Line Limit


char line[LINE_MAX + 1];
unsigned char lineLength = 0;
unsigned char lineComplete = 0;
unsigned char lastWasCR = 0;
unsigned char tooLong = 0;

#define MAX_WORDS 4

char *word[MAX_WORDS];
unsigned char wordCount = 0;
unsigned char verbose = 0;

// Shift register 2 (D1 - D4)
#define S0_LED BIT0
#define S1_LED BIT1
#define CLK    BIT4
#define CLR    BIT5
#define SR_LED BIT6

// Shift register 1 (PB1 - PB4)
#define S0_BUTTON BIT2
#define S1_BUTTON BIT3
#define QD_BTN    BIT7

// PB5,PB6
#define PB5 BIT3
#define PB6 BIT4

// ADC10
#define CH_POT INCH_0 // P1.0
#define CH_NTC INCH_5 // P1.5
#define CH_LDR INCH_6 // P1.6

// Tone command
#define FREQ_MIN 100
#define FREQ_MAX 5000
#define DUR_MAX  5000
#define BUZZER   BIT6

// Heater: same output as D7 (P3.1 -> X10 -> transistor T2)
#define HEATER    BIT1
#define HOT_LIMIT 560

// D5 - D7
#define LED_D5 BIT0
#define LED_D7 BIT1
#define LED_D6 BIT2

unsigned char ledImage = 0;

// Take from serial buffer and add to line
void receiveLine(void)
{
    int c = serialRead();

    if (c < 0)
    {
        return; // nothing received
    }

    if (c == '\r' || c == '\n')
    {
        if (c == '\n' && lastWasCR)
        {
            lastWasCR = 0;
            return;
        }
        lastWasCR = (c == '\r');
        line[lineLength] = '\0';
        tooLong = 0;
        lineComplete = 1;
        return;
    }

    lastWasCR = 0;

    if (tooLong || c < 32 || c > 126)
    {
        return;
    }

    if (lineLength >= LINE_MAX) // buffer full
    {
        serialPrintln("");
        serialPrintln("error: line too long");
        lineLength = 0;
        tooLong = 1;
        return;
    }

    line[lineLength++] = (char)c;
}

unsigned char isEqual(const char *a, const char *b)
{
    while (*a && (*a == *b))
    {
        a++;
        b++;
    }
    return (*a == *b);
}

void pulseClock(void)
{
    P2OUT |= CLK;
    P2OUT &= ~CLK;
}

void showLeds(void)
{
    signed char i;

    P2OUT |= S0_LED;  // SR mode (S0 = 1, S1 = 0)
    P2OUT &= ~S1_LED;

    for (i = 3; i >= 0; i--)
    {
        if (ledImage & (1 << i))
        {
            P2OUT |= SR_LED;
        }
        else
        {
            P2OUT &= ~SR_LED;
        }
        pulseClock();
    }

    P2OUT &= ~S0_LED;
}

// Switch LED (1 - 7) on or off
void setLed(unsigned char number, unsigned char on)
{
    if (number <= 4)  // D1 - D4: shift register
    {
        if (on)
        {
            ledImage |= (1 << (number - 1));
        }
        else
        {
            ledImage &= ~(1 << (number - 1));
        }
        showLeds();
    }
    else
    {
        unsigned char bit;
        if (number == 5)      { bit = LED_D5; }
        else if (number == 6) { bit = LED_D6; }
        else                  { bit = LED_D7; }

        if (on)
        {
            P3OUT |= bit;
        }
        else
        {
            P3OUT &= ~bit;
        }
    }
}

// PB1 - PB4 from shift register 1.
unsigned char readButtons(void)
{
    unsigned char result = 0;
    unsigned char i;

    P2OUT |= S0_BUTTON;
    P2OUT |= S1_BUTTON;
    pulseClock();

    P2OUT |= S0_BUTTON;
    P2OUT &= ~S1_BUTTON;

    for (i = 0; i < 4; i++)
    {
        if (P2IN & QD_BTN)
        {
            result |= (1 << i);
        }
        pulseClock();
    }

    P2OUT &= ~S0_BUTTON;
    P2OUT &= ~S1_BUTTON;

    return result;
}

// Measure ADC10 channel (CH_POT, CH_NTC or CH_LDR), result 0 - 1023
unsigned int readAnalog(unsigned int channel)
{
    ADC10CTL0 &= ~ENC;
    ADC10CTL1 = channel;
    ADC10CTL0 |= ENC + ADC10SC;
    while (ADC10CTL1 & ADC10BUSY) { }
    return ADC10MEM;
}

void printAnalog(char *name, unsigned int channel)
{
    unsigned int value = readAnalog(channel);

    if (verbose)
    {
        serialPrint(name);
        serialPrint(": ");
    }
    serialPrintInt(value);
    if (verbose)
    {
        serialPrint(" (ADC value, 0 - 1023)");
    }
    serialPrintln("");
}


void printBit(unsigned char value)
{
    serialWrite(value ? '1' : '0');
}

// State of all buttons, 1 = pressed
void printButtons(void)
{
    unsigned char b = readButtons();
    unsigned char i;

    if (verbose)
    {
        serialPrint("Buttons (1 = pressed): ");
    }

    for (i = 1; i <= 6; i++)
    {
        serialPrint("PB");
        serialWrite('0' + i);
        serialWrite('=');
        if (i <= 4)
        {
            printBit(b & (1 << (4 - i)));
        }
        else if (i == 5)
        {
            printBit(!(P1IN & PB5));
        }
        else
        {
            printBit(!(P1IN & PB6));
        }
        serialWrite(' ');
    }
    serialPrintln("");
}

// enable/disable LEDs D1 - D7
void ledCommand(char *cmd, char *led)
{
    unsigned char on = isEqual(cmd, "enable");
    unsigned char number;


    if ((led[0] != 'D' && led[0] != 'd') || led[1] < '1' || led[1] > '7' || led[2] != '\0')
    {
        serialPrintln("error: unknown LED (use D1 - D7)");
        return;
    }

    number = led[1] - '0';
    setLed(number, on);

    if (verbose)
    {
        serialPrint("LED D");
        serialWrite(led[1]);
        serialPrintln(on ? " enabled." : " disabled.");
    }
}

// enable/disable the heater
void heaterCommand(char *cmd)
{
    unsigned char on = isEqual(cmd, "enable");

    if (on)
    {
        if (readAnalog(CH_NTC) >= HOT_LIMIT)
        {
            serialPrintln("error: too hot, heater stays off");
            return;
        }
        P3OUT |= HEATER;
    }
    else
    {
        P3OUT &= ~HEATER;
    }

    if (verbose)
    {
        serialPrintln(on ? "Heater enabled." : "Heater disabled.");
    }
}

void readCommand(char *target)
{
    if (isEqual(target, "pb"))
    {
        printButtons();
    }
    else if (isEqual(target, "pot"))
    {
        printAnalog("POT", CH_POT);
    }
    else if (isEqual(target, "ldr"))
    {
        printAnalog("LDR", CH_LDR);
    }
    else if (isEqual(target, "ntc"))
    {
        printAnalog("NTC", CH_NTC);
    }
    else
    {
        serialPrintln("error: unknown read target (use pb, pot, ldr, ntc)");
    }
}

long toNumber(char *text)
{
    long value = 0;
    unsigned char length = 0;

    while (*text)
    {
        if (*text < '0' || *text > '9' || length >= 5)
        {
            return -1;
        }
        value = value * 10 + (*text - '0');
        text++;
        length++;
    }

    if (length == 0)
    {
        return -1;
    }
    return value;
}

void delayMs(unsigned int ms)
{
    unsigned int i;
    for (i = 0; i < ms; i++)
    {
        __delay_cycles(1000);
    }
}

// Tone of frequency (Hz) for duration (ms)
void toneCommand(char *frequency, char *duration)
{
    long freq = toNumber(frequency);
    long time = toNumber(duration);

    if (freq < FREQ_MIN || freq > FREQ_MAX)
    {
        serialPrintln("error: invalid frequency (100 - 5000 Hz)");
        return;
    }
    if (time < 1 || time > DUR_MAX)
    {
        serialPrintln("error: invalid duration (1 - 5000 ms)");
        return;
    }

    P3DIR |= BUZZER;
    P3SEL |= BUZZER;
    TA0CCTL2 = OUTMOD_3;
    TA0CCR0 = 1000000 / freq;
    TA0CCR2 = TA0CCR0 / 2;
    TA0CTL = TASSEL_2 + MC_1 + TACLR;

    delayMs((unsigned int)time);

    TA0CTL = MC_0;
    P3SEL &= ~BUZZER;
    P3OUT &= ~BUZZER;

    if (verbose)
    {
        serialPrint("Tone played: ");
        serialPrintInt((int)freq);
        serialPrint(" Hz, ");
        serialPrintInt((int)time);
        serialPrintln(" ms.");
    }
}

// Safety check
void checkHeaterSafety(void)
{
    if (!(P3OUT & HEATER))
    {
        return;
    }

    if (readAnalog(CH_NTC) >= HOT_LIMIT)
    {
        P3OUT &= ~HEATER;
        serialPrintln("");
        serialPrintln("warning: too hot, heater switched off");
        serialPrint("> ");
    }
}

//Split Line
unsigned char splitLine(void)
{
    unsigned char i = 0;
    unsigned char inWord = 0;

    wordCount = 0;
    verbose = 0;

    while (line[i] != '\0')
    {
        if (line[i] == ' ')
        {
            line[i] = '\0';
            inWord = 0;
        }
        else if (!inWord)
        {
            inWord = 1;
            if (line[i] == '-')
            {
                if (line[i + 1] != 'v' || (line[i + 2] != '\0' && line[i + 2] != ' '))
                {
                    serialPrintln("error: unknown option (only -v is allowed)");
                    return 0;
                }
                verbose = 1;
            }
            else
            {
                if (wordCount >= MAX_WORDS - 1)
                {
                    serialPrintln("error: too many words");
                    return 0;
                }
                word[wordCount++] = &line[i];
            }
        }
        i++;
    }
    return 1;
}

void parseCommand(void)
{
    if (!splitLine())
    {
        return;
    }

    if (wordCount == 0)
    {
        return;
    }

    if (isEqual(word[0], "enable") || isEqual(word[0], "disable"))
    {
        if (wordCount != 2)
        {
            serialPrintln("error: syntax is enable|disable <D1..D7|heater>");
        }
        else if (isEqual(word[1], "heater"))
        {
            heaterCommand(word[0]);
        }
        else
        {
            ledCommand(word[0], word[1]);
        }
    }
    else if (isEqual(word[0], "read"))
    {
        if (wordCount != 2)
        {
            serialPrintln("error: syntax is read <pb|pot|ldr|ntc>");
        }
        else
        {
            readCommand(word[1]);
        }
    }
    else if (isEqual(word[0], "tone"))
    {
        if (wordCount != 3)
        {
            serialPrintln("error: syntax is tone <Hz> <ms>");
        }
        else
        {
            toneCommand(word[1], word[2]);
        }
    }
    else
    {
        serialPrintln("error: unknown command");
    }
}

// Main function - this one is called when the chip is connected to the power
void main(void)
{
  // Initialize controller
  initMSP();

  // D5 - D7 (P3.0 - P3.2)
  P3OUT &= ~(LED_D5 | LED_D6 | LED_D7);
  P3DIR |= LED_D5 | LED_D6 | LED_D7;

  // PB5 (P1.3) ; PB6 (P1.4);
  P1DIR &= ~(PB5 | PB6);
  P1REN |= PB5 | PB6;
  P1OUT |= PB5 | PB6;

  // ADC10: P1.0 (POT) ; P1.5 (NTC) ; P1.6 (LDR) - analog inputs
  ADC10AE0 |= BIT0 | BIT5 | BIT6;
  ADC10CTL0 = ADC10ON + ADC10SHT_3;

  // Shift registers: P2.6 , P2.7
  P2SEL &= ~(BIT6 | BIT7);
  P2SEL2 &= ~(BIT6 | BIT7);
  P2OUT = CLR;
  P2DIR = BIT0 | BIT1 | BIT2 | BIT3 | BIT4 | BIT5 | BIT6;
  P2OUT &= ~CLR;
  P2OUT |= CLR;

  serialEchoBack(1);

  serialPrintln("Ready.");
  serialPrint("> ");

  while (1)
  {
      checkHeaterSafety();

      if (serialAvailable())
      {
          receiveLine();
      }

      if (lineComplete)
      {
          serialPrintln("");
          if (lineLength > 0)
          {
              parseCommand();
          }
          lineLength = 0;
          lineComplete = 0;
          serialPrint("> ");
      }
  }
}
