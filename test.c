#include <mega164.h>
#include <delay.h>
#include <string.h>

#define PUNCT 0x80 // Dot: turn on LED 7 on PORTB for the Morse dot
#define LINIE 0x40 // Dash: turn on LED 6 on PORTB for the Morse dash
#define SOS 0x20   // SOS: turn on LED 5 on PORTB for the SOS signal
#define timp 100   // Base timer duration (100ms)
#define nr_max_litere 20 // Maximum number of letters for the transmitted message

// Global Transmission Variables
char S = 0; // FSM State
char in, inD, litera; // Input on PORTA, input on PORTD, the letter to transmit
char vector_litere[nr_max_litere+1]; // Buffer for letters to transmit
char index_litere = 0; // Number of letters currently in the buffer
char flag_confirm = 0; // Flag to prevent multiple additions if confirm button is held down
char flag_stergere = 0; // Flag to prevent multiple deletions if delete button is held down
char flag_blocaj_intre_cvt = 0; // Flag to block switch-case between transmitted words
char i_ltr; // Index for the dictionary array

// Global Reception and Control Variables
char flag_apasat = 0; // Flag indicating a button is currently pressed on PORTC
char flag_trasnmitere = 0; // Flag indicating we finished inputting and want to transmit
char flag_trigger_trasnmitere = 0; // Flag to prevent overlaps in the interrupt
char flag_blocaj_trasnmitere = 0; // Flag to block transmission inputs when SOS is found
char inC; // Input on PORTC
char timer_receptie = 0; // Timer measuring how long the reception button is pressed

// Decoding Variables
volatile unsigned char vector_receptie[5]; // Array storing dot/dash sequence received on PORTC
volatile char j = 0; // Index for the reception array
volatile char timer_repaus = 0; // Timer measuring idle time on PORTC to detect letter end
volatile char flag_decodare = 0; // Flag triggering the decoding process
char iltr_receptionata = 0; // Index for decoded letters in the received message
char mesaj_receptionat[20]; // Array storing the decoded letters
char i_receptie = 0; // Index for dot/dash received

// Morse code dictionary for letters 'a' to 'z'
unsigned char V[26][5] = {
    {PUNCT, LINIE, 0, 0, 0},             // a
    {LINIE, PUNCT, PUNCT, PUNCT, 0},     // b
    {LINIE, PUNCT, LINIE, PUNCT, 0},     // c
    {LINIE, PUNCT, PUNCT, 0, 0},         // d
    {PUNCT, 0, 0, 0, 0},                 // e
    {PUNCT, PUNCT, LINIE, PUNCT, 0},     // f
    {LINIE, LINIE, PUNCT, 0, 0},         // g
    {PUNCT, PUNCT, PUNCT, PUNCT, 0},     // h
    {PUNCT, PUNCT, 0, 0, 0},             // i
    {PUNCT, LINIE, LINIE, LINIE, 0},     // j
    {LINIE, PUNCT, LINIE, 0, 0},         // k
    {PUNCT, LINIE, PUNCT, PUNCT, 0},     // l
    {LINIE, LINIE, 0, 0, 0},             // m
    {LINIE, PUNCT, 0, 0, 0},             // n
    {LINIE, LINIE, LINIE, 0, 0},         // o
    {PUNCT, LINIE, LINIE, PUNCT, 0},     // p
    {LINIE, LINIE, PUNCT, LINIE, 0},     // q
    {PUNCT, LINIE, PUNCT, 0, 0},         // r
    {PUNCT, PUNCT, PUNCT, 0, 0},         // s
    {LINIE, 0, 0, 0, 0},                 // t
    {PUNCT, PUNCT, LINIE, 0, 0},         // u
    {PUNCT, PUNCT, PUNCT, LINIE, 0},     // v
    {PUNCT, LINIE, LINIE, 0, 0},         // w
    {LINIE, PUNCT, PUNCT, LINIE, 0},     // x
    {LINIE, PUNCT, LINIE, LINIE, 0},     // y
    {LINIE, LINIE, PUNCT, PUNCT, 0}      // z
};

// Transmission function
void fct_transmitere(char litera) {
    unsigned char x, ltr_id, i;
    PORTB = 0x02; // Turn on LED 1 to indicate transmission mode
    
    if (litera >= 'a' && litera <= 'z') { // Ensure the letter is in the dictionary
        ltr_id = litera - 'a'; // Get the dictionary index (e.g., 'a'-'a' = 0)
        i = 0;
        while (i < 5) {
            x = V[ltr_id][i]; // Get each element (dot/dash) of the letter
            
            if (x == PUNCT) { // If it's a dot
                #asm("cli")
                PORTB = PUNCT | 0x02;
                #asm("sei")
                delay_ms(1 * timp); // Keep LED on for 100ms
            } else if (x == LINIE) { // If it's a dash
                #asm("cli")
                PORTB = LINIE | 0x02;
                #asm("sei")
                delay_ms(3 * timp); // Keep LED on for 300ms
            } else {
                break; // End of character elements
            }
            
            // Pause between elements of the same letter
            #asm("cli")
            PORTB = 0x02; // Ensure signal LEDs are off
            #asm("sei")
            delay_ms(1 * timp); // Required pause
            i++;
        }
    }
}

// SOS test function for reception
void fct_test_sos() {
    char i;
    if (strstr(mesaj_receptionat, "sos") != NULL) { // If "sos" is found in the message
        flag_blocaj_trasnmitere = 1; // Block other calls from the interrupt
        
        for (i = 0; i < 10; i++) { // Alarm loop (approx 10 seconds)
            #asm("cli")
            PORTB = SOS | 0x08; // Turn on SOS LED
            #asm("sei")
            delay_ms(2.5 * timp); // Keep on for 250ms
            
            #asm("cli")
            PORTB = 0x08;
            #asm("sei");
            delay_ms(2.5 * timp); // Turn off for 250ms
        }
        
        flag_blocaj_trasnmitere = 0; // Reset flag
        iltr_receptionata = 0; // Reset reception index
        mesaj_receptionat[0] = '\0'; // Add string terminator
    }
}

// Decoding function
void fct_decodare() {
    char i = 0;
    char ltr_gasita = 0; // Counter for matched dots/dashes
    char k;
    
    for (i = 0; i < 26; i++) { // Compare received dots/dashes with the entire dictionary
        ltr_gasita = 0;
        for (k = 0; k < 5; k++) {
            if (V[i][k] == vector_receptie[k]) {
                ltr_gasita++;
            }
        }
        
        if (ltr_gasita == 5) { // If 5 matches are found, the letter is correct
            mesaj_receptionat[iltr_receptionata] = i + 'a'; // Add letter to received message
            iltr_receptionata++; // Increment index
            mesaj_receptionat[iltr_receptionata] = '\0'; // Add string terminator
            
            if (iltr_receptionata >= 20) {
                iltr_receptionata = 0; // Reset index if max length is reached (circular buffer behavior)
            }
            break;
        }
    }
}

// Timer1 output compare A interrupt service routine
interrupt [TIM1_COMPA] void timer1_compa_isr(void) {
    in = PINA & 0x0F; // Mask PORTA input
    inD = PIND & 0x80; // Mask PORTD input for transmission button
    litera = PIND & 0x7F; // Mask PORTD to get the ASCII letter
    inC = PINC & 0x01; // Mask PORTC to get the reception bit
    
    if (inC != 0) { // If the reception button is pressed
        timer_receptie++; // Measure how long it's pressed (to distinguish dot/dash)
        flag_apasat = 1;
        PORTB = 0x08; // Turn on reception LED
    } else if ((inC == 0) && (flag_apasat == 1)) { // If the reception button was released
        PORTB = 0x08;
        if (timer_receptie < 2) { // Short press => Dot
            vector_receptie[i_receptie] = PUNCT;
        } else if (timer_receptie >= 2) { // Long press => Dash
            vector_receptie[i_receptie] = LINIE;
        }
        
        if (i_receptie < 5) { // Ensure we don't exceed the 5 elements array limit
            i_receptie++; 
        }
        timer_receptie = 0; // Reset timer
        flag_apasat = 0; // Reset flag
    } else if ((inC == 0) && (flag_apasat == 0)) { // Button not pressed, check for idle time
        PORTB = 0x08;
        if (i_receptie > 0) { // If there are received elements
            timer_repaus++;
            if (timer_repaus > 3) { // Long idle time means end of letter
                flag_decodare = 1; // Trigger decoding
                timer_repaus = 0; // Reset timer
            }
        }
    }

    switch (S) {
        case (0): // Idle state
            if (flag_trasnmitere == 0) { // Turn on LED 3 if not transmitting and in idle
                PORTB = 0x04;
            }
            if ((in & 0x04) != 0) S = 1; // Transition to Write state
            
            if ((inD & 0x80) != 0 && (flag_trigger_trasnmitere == 0) && (flag_blocaj_trasnmitere == 0) && (flag_blocaj_intre_cvt == 0)) {
                flag_trigger_trasnmitere = 1;
                S = 2; // Transition to Transmit state
            }
            if ((inD & 0x80) == 0) {
                flag_trigger_trasnmitere = 0;
            }
            break;
            
        case (1): // Write state
            PORTB = 0x01;
            if ((in & 0x04) == 0) {
                S = 3;
            }
            
            if (((in & 0x02) != 0) && (flag_confirm == 0)) { // Add letter to buffer on confirm
                if (index_litere < nr_max_litere) {
                    vector_litere[index_litere] = litera; // Add desired letter
                    index_litere++; // Increment index
                }
                flag_confirm = 1; // Prevent multiple additions
            } else if ((in & 0x02) == 0) {
                flag_confirm = 0; // Reset flag on release
            }
            
            if (((in & 0x01) != 0) && (flag_stergere == 0)) { // Delete last letter
                if (index_litere > 0) {
                    index_litere--; 
                }
                flag_stergere = 1; // Prevent multiple deletions
            } else if ((in & 0x01) == 0) {
                flag_stergere = 0; // Reset flag on release
            }
            
            if ((in & 0x08) != 0) { // Reset button pressed
                S = 3;
            }
            break;
            
        case (2): // Transmit state
            S = 3; // Go to Reset state after transmission
            flag_trasnmitere = 1; // Trigger transmission function in main loop
            break;
            
        case (3): // Reset state
            S = 0; // Return to Idle state
            break;
    }
}

void main(void) {
    #pragma optsize-
    CLKPR=(1<<CLKPCE); 
    CLKPR=(0<<CLKPCE) | (0<<CLKPS3) | (0<<CLKPS2) | (0<<CLKPS1) | (0<<CLKPS0); 
    #ifdef OPTIMIZE_SIZE 
    #pragma optsize+
    #endif

    // Port A initialization
    DDRA=(0<<DDA7) | (0<<DDA6) | (0<<DDA5) | (0<<DDA4) | (0<<DDA3) | (0<<DDA2) | (0<<DDA1) | (0<<DDA0);
    PORTA=(0<<PORTA7) | (0<<PORTA6) | (0<<PORTA5) | (0<<PORTA4) | (0<<PORTA3) | (0<<PORTA2) | (0<<PORTA1) | (0<<PORTA0);

    // Port B initialization
    DDRB=(1<<DDB7) | (1<<DDB6) | (1<<DDB5) | (1<<DDB4) | (1<<DDB3) | (1<<DDB2) | (1<<DDB1) | (1<<DDB0);
    PORTB=(0<<PORTB7) | (0<<PORTB6) | (0<<PORTB5) | (0<<PORTB4) | (0<<PORTB3) | (0<<PORTB2) | (0<<PORTB1) | (0<<PORTB0);

    // Port C initialization
    DDRC=(0<<DDC7) | (0<<DDC6) | (0<<DDC5) | (0<<DDC4) | (0<<DDC3) | (0<<DDC2) | (0<<DDC1) | (0<<DDC0);
    PORTC=(0<<PORTC7) | (0<<PORTC6) | (0<<PORTC5) | (0<<PORTC4) | (0<<PORTC3) | (0<<PORTC2) | (0<<PORTC1) | (0<<PORTC0);

    // Port D initialization
    DDRD=(0<<DDD7) | (0<<DDD6) | (0<<DDD5) | (0<<DDD4) | (0<<DDD3) | (0<<DDD2) | (0<<DDD1) | (0<<DDD0);
    PORTD=(0<<PORTD7) | (0<<PORTD6) | (0<<PORTD5) | (0<<PORTD4) | (0<<PORTD3) | (0<<PORTD2) | (0<<PORTD1) | (0<<PORTD0);

    // Timer/Counter 0 initialization
    TCCR0A=(0<<COM0A1) | (0<<COM0A0) | (0<<COM0B1) | (0<<COM0B0) | (0<<WGM01) | (0<<WGM00);
    TCCR0B=(0<<WGM02) | (0<<CS02) | (0<<CS01) | (0<<CS00);
    TCNT0=0x00;
    OCR0A=0x00; 
    OCR0B=0x00;

    // Timer/Counter 1 initialization
    TCCR1A=(0<<COM1A1) | (0<<COM1A0) | (0<<COM1B1) | (0<<COM1B0) | (0<<WGM11) | (0<<WGM10);
    TCCR1B=(0<<ICNC1) | (0<<ICES1) | (0<<WGM13) | (1<<WGM12) | (1<<CS12) | (0<<CS11) | (0<<CS10); 
    TCNT1H=0x00;
    TCNT1L=0x00;
    ICR1H=0x00;
    ICR1L=0x00; 
    OCR1AH=0x0C; 
    OCR1AL=0x34; 
    OCR1BH=0x00; 
    OCR1BL=0x00;

    // Timer/Counter 2 initialization
    ASSR=(0<<EXCLK) | (0<<AS2);
    TCCR2A=(0<<COM2A1) | (0<<COM2A0) | (0<<COM2B1) | (0<<COM2B0) | (0<<WGM21) | (0<<WGM20); 
    TCCR2B=(0<<WGM22) | (0<<CS22) | (0<<CS21) | (0<<CS20); 
    TCNT2=0x00; 
    OCR2A=0x00; 
    OCR2B=0x00;

    // Timer/Counter Interrupt(s) initialization 
    TIMSK0=(0<<OCIE0B) | (0<<OCIE0A) | (0<<TOIE0);
    TIMSK1=(0<<ICIE1) | (0<<OCIE1B) | (1<<OCIE1A) | (0<<TOIE1);
    TIMSK2=(0<<OCIE2B) | (0<<OCIE2A) | (0<<TOIE2);

    // External Interrupt(s) initialization 
    EICRA=(0<<ISC21) | (0<<ISC20) | (0<<ISC11) | (0<<ISC10) | (0<<ISC01) | (0<<ISC00); 
    EIMSK=(0<<INT2) | (0<<INT1) | (0<<INT0);
    PCICR=(0<<PCIE3) | (0<<PCIE2) | (0<<PCIE1) | (0<<PCIE0);

    // USART0 initialization 
    UCSR0B=(0<<RXCIE0) | (0<<TXCIE0) | (0<<UDRIE0) | (0<<RXEN0) | (0<<TXEN0) | (0<<UCSZ02) | (0<<RXB80) | (0<<TXB80);

    // USART1 initialization 
    UCSR1B=(0<<RXCIE1) | (0<<TXCIE1) | (0<<UDRIE1) | (0<<RXEN1) | (0<<TXEN1) | (0<<UCSZ12) | (0<<RXB81) | (0<<TXB81);

    // Analog Comparator initialization 
    ACSR=(1<<ACD) | (0<<ACBG) | (0<<ACO) | (0<<ACI) | (0<<ACIE) | (0<<ACIC) | (0<<ACIS1) | (0<<ACIS0); 
    ADCSRB=(0<<ACME); 
    DIDR1=(0<<AIN0D) | (0<<AIN1D);

    // ADC initialization 
    ADCSRA=(0<<ADEN) | (0<<ADSC) | (0<<ADATE) | (0<<ADIF) | (0<<ADIE) | (0<<ADPS2) | (0<<ADPS1) | (0<<ADPS0);

    // SPI initialization 
    SPCR=(0<<SPIE) | (0<<SPE) | (0<<DORD) | (0<<MSTR) | (0<<CPOL) | (0<<CPHA) | (0<<SPR1) | (0<<SPR0);

    // TWI initialization 
    TWCR=(0<<TWEA) | (0<<TWSTA) | (0<<TWSTO) | (0<<TWEN) | (0<<TWIE);

    // Globally enable interrupts 
    #asm("sei")

    while (1) {
        if (flag_trasnmitere == 1) { // Check if we want to transmit the buffer
            for(i_ltr = 0; i_ltr < index_litere; i_ltr++) {
                fct_transmitere(vector_litere[i_ltr]); // Call transmission function for each letter
                PORTB = 0x02; // Turn on transmission LED
                delay_ms(3 * timp); // Pause between transmitted letters
            }
            flag_trasnmitere = 0; // Reset flag
            index_litere = 0; // Reset index (assume word transmission is complete)
            PORTB = 0; // Turn off LEDs
            flag_blocaj_intre_cvt = 1; // Prevent interrupt interference after word
            
            delay_ms(7 * timp); // Pause between transmissions
            flag_blocaj_intre_cvt = 0; // Reset block flag
            #asm("nop");
        }
        
        if (flag_decodare == 1) { // Check if we want to decode
            PORTB = 0x08; // Turn on reception LED
            fct_decodare(); // Call decoding function
            
            for(j = 0; j <= 4; j++) {
                vector_receptie[j] = 0; // Reset reception array
            }
            i_receptie = 0; // Reset reception index
            
            if (iltr_receptionata >= 3) { // Check for SOS message
                fct_test_sos();
            }
            flag_decodare = 0; // Reset decode flag
        }
    }
}
