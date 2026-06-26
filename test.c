/*******************************************************
This program was created by the CodeWizardAVR V3.37 
Automatic Program Generator
© Copyright 1998-2019 Pavel Haiduc, HP InfoTech s.r.l.
http://www.hpinfotech.com

Project : 
Version : 
Date    : 4/26/2026
Author  : 
Company : 
Comments: 


Chip type               : ATmega164P
Program type            : Application
AVR Core Clock frequency: 8.000000 MHz
Memory model            : Small
External RAM size       : 0
Data Stack size         : 256
*******************************************************/

#include <mega164.h>
#include <delay.h>
#include <string.h>
 

#define PUNCT 0x80//punctul ca sa fie ledul 7 de pe portB aprins pentru punctul din semnalul morse
#define LINIE 0x40//linia ca sa fie ledul 6 de pe portB aprins pentru linia din semanlul morse
#define SOS 0x20  //pentru semnalul sos vom aprinde ledul 5 de pe portB  
#define timp 100 //timerul pentru aprinde si stingere
#define nr_max_litere 20//numarul maxim de litere pentru mesajul trasnmis


// Variabile globale Transmisie
char S = 0; //starea
char in, inD, litera;//intrarea pin A, intrarea pin D,litera pe care dorim sa o trasnmitem
char vector_litere[nr_max_litere+1];//vectorul de litere pentru transmitere
char index_litere = 0;//pentru numarul de litere de trasnmitere
char flag_confirm = 0;//flag pentru a confirm ca am introdus litere pe pinD pentru trasnmitere  , il folosim in caz ca tinem apasat pe butonul de confirmare sa nu adaugam aceasi litera de mai multe ori
char flag_stergere = 0;//flag pentru a sterge litera din vector_litere in trasnmitere ,il folosim in caz ca tinem apasat pe butonul de stergere sa nu se stearga mai multe litere nedorite
char flag_blocaj_intre_cvt=0;//flag pentru a bloca switchcase-ul cand se trasnmit alte cuvinte
char i_ltr;//index pentru vectorul dictionar a

// Variabile globale Receptie si Control
char flag_apasat=0;//flag pentru cand avem ceva apasat pe pinC
char flag_trasnmitere=0;//flag cand am terminat de introdus litere dorite si dorim sa transmitem
char flag_trigger_trasnmitere=0;//pentru a nu rula in intrerupere if-urile de receptie si sa se suprapuna sau se reseteze vreo valoare
char flag_blocaj_trasnmitere=0;//flag pentru a bloca  if-urile de transmitere cand gasim sos
char inC;//intrarea pe pinC
char timer_receptie=0;//timer-ul pentru cat este apasat un butonul de receptie  pe pinC

// Variabile pentru Decodare 

volatile unsigned char vector_receptie[5];  //vector care contine linie/punct in functie de ce receptionam pe pin C
volatile char j = 0;  //index pentru vector_receptie
volatile char timer_repaus = 0;//timer care masoara cat de mult nu a fost apasat pinC si cand s-a terminat o litera si trebuie sa o decodam
volatile char flag_decodare = 0;//flag pentru cand sa se decodeze litera

char iltr_receptionata = 0;//index pentru litere decodate din mesaj_receptie
char mesaj_receptionat[20];//vector cu litere decodate din pinC
char i_receptie=0;//index pentru punct/linie primite pe receptie


// Declare your global variables here

//dictionar pentru codul morse
unsigned char V[26][5]=
{
 {PUNCT,LINIE,0,0,0},//cod morse pentru litera a
 {LINIE,PUNCT,PUNCT,PUNCT,0},//b
 {LINIE,PUNCT,LINIE,PUNCT,0},//c
 {LINIE,PUNCT,PUNCT,0,0},//d
 {PUNCT,0,0,0,0},//e
 {PUNCT,PUNCT,LINIE,PUNCT,0},//f
 {LINIE,LINIE,PUNCT,0,0},//g
 {PUNCT,PUNCT,PUNCT,PUNCT,0},//h
 {PUNCT,PUNCT,0,0,0},//i
 {PUNCT,LINIE,LINIE,LINIE,0},//j
 {LINIE,PUNCT,LINIE,0,0},//k
 {PUNCT,LINIE,PUNCT,PUNCT,0},//l
 {LINIE,LINIE,0,0,0},//m
 {LINIE,PUNCT,0,0,0},//n
 {LINIE,LINIE,LINIE,0,0},//o
 {PUNCT,LINIE,LINIE,PUNCT,0},//p
 {LINIE,LINIE,PUNCT,LINIE,0},//q
 {PUNCT,LINIE,PUNCT,0,0},//r
 {PUNCT,PUNCT,PUNCT,0,0},//s
 {LINIE,0,0,0,0},//t
 {PUNCT,PUNCT,LINIE,0,0},//u
 {PUNCT,PUNCT,PUNCT,LINIE,0},//v
 {PUNCT,LINIE,LINIE,0,0},//w
 {LINIE,PUNCT,PUNCT,LINIE,0},//x
 {LINIE,PUNCT,LINIE,LINIE,0},//y
 {LINIE,LINIE,PUNCT,PUNCT,0}//z
};

//functie de transmitere
void fct_transmitere(char litera)
{
     unsigned char x,ltr_id,i;
     PORTB=0x02;//aprindem ledul 1 pentru ca suntem in trasnmitere
     if(litera>='a' && litera<='z')//ne asiguram ca litera dorita trasnmisa se afla in dictionar
     {
     ltr_id=litera-'a';//ltr_id va contine indexul literei respective din dictionar , deoarece pentru 'a'-'a'=0 adica indexul literei a din dictionar
     i=0;
     while(i<5)
     {  
        x=V[ltr_id][i];    //stiind indexul literei vom lua fiecare element al literei din vector si aflam daca este punct sau linie
        if(x==PUNCT)     //daca este punct 
        {
        #asm("cli")
        PORTB=PUNCT|0x02;
        #asm("sei")
        delay_ms(1*timp);//tinem ledul aprins pentru 100ms
        }
        else if(x==LINIE)//daca este linie
        {
        #asm("cli")
        PORTB=LINIE|0x02;
        #asm("sei")
        delay_ms(3*timp);//aprindem ledul pentru linie si il tinem aprins pentru 300ms
        }
        else
        {
        break;
        }
        //in cazul in care nu a intrat pe niciun if inseamna ca i-ul este 0 fiind singura variabila posibila pe care o poate lua din vectorul pentru codul morse
        #asm("cli")
        PORTB=0x02;//ne asiguram ca ledurile sunt stinse
        #asm("sei")
        delay_ms(1*timp);//delay necesar specificat 
        i++;
     }
     }
}

 //functie test sos pentru receptie
void fct_test_sos()
{
    char i;
    

 if(strstr(mesaj_receptionat,"sos")!=NULL)     //daca este diferit de NULL inseamna ca am gasit sos in interiorul
 {
     flag_blocaj_trasnmitere=1; //blocam alte apeluri din intrerupere
      for(i=0;i<10;i++)     //consideram ca for-ul va dura 10 secunde
      { 
      
        #asm("cli")
        PORTB=SOS|0x08;   //aprindem ledul sos si il tinem apasat 250ms
        #asm("sei")
        delay_ms(2.5*timp);
        #asm("cli")
        PORTB=0x08;
        #asm("sei");
        delay_ms(2.5*timp);//stingem ledul pentru 250ms
      
      }
       flag_blocaj_trasnmitere=0;   //resetam flagul si indexul de receptie
        iltr_receptionata = 0;
        mesaj_receptionat[0] = '\0';//adaugam element terminal
        
 }

}


void fct_decodare()
{
        char i=0;
        char ltr_gasita=0;//numaram cate litere si puncte se potrivesc cu ce a fost pe pinC
        char k;
        for(i=0;i<26;i++)//comparam liniile si punctele de pe pinC cu intreg dictionarul ca sa aflam litera corecta
        {
            ltr_gasita=0;
            for(k=0;k<5;k++)
            {
                if(V[i][k]==vector_receptie[k]) ltr_gasita++;
            
            }
            
            if(ltr_gasita==5) //daca s-au gasit 5 potriviri pe aceasi linie din dictionar inseamna ca am gasit litera corecta
            {
                mesaj_receptionat[iltr_receptionata]=i+'a';   //adauga in vectorul receptionat litera corespunzatoare si crestem indexul
                iltr_receptionata++;
                mesaj_receptionat[iltr_receptionata]='\0';  //adauga un terminator dupa fiecare litera gasita
                 if(iltr_receptionata >= 20) 
                 {
                    iltr_receptionata = 0; //daca s-a atins numarul maxim de litere dorite se va forma coada 
                 }
                break;
            }
           
        }
   
}


// Timer1 output compare A interrupt service routine
//intreruperea sistemului
interrupt[TIM1_COMPA] void timer1_compa_isr(void)
{
    in=PINA&0x0F;//intrarea pe pinA folosind masca pentru a prelua corect ce dori sa comparam
    inD=PIND&0x80;// intrarea pe pinD folosind masca pentru a prelua corect ce dori sa comparam
    litera=PIND&0x7F;//salvam in litera intrarea de pe pinD
    inC=PINC&0x01;//folosim masca pe pinC pentru a prelua doar bitul pentru receptie
    
    if(inC!=0)//avem ceva pe apasat pe pinc,se transmite un semnal
    {
     timer_receptie++; //numaram cat timp a fost apasat pentru a compara daca este pucnt sau linie ce am dorit sa trasmitem
     flag_apasat=1;
     PORTB=0x08;   //aprindem ledul pentru receptie
    }
        else if((inC==0) && (flag_apasat==1))//am eliberat butonul de receptie
    {
        //testam daca a fost linie sau punct 
        PORTB=0x08;
        if(timer_receptie<2) //am tinut apast putin => punct
        {
            vector_receptie[i_receptie]=PUNCT;   //adaugam punctul in vectorul de receptie
        }
        else if(timer_receptie>=2)      //am apasat mai mult => linie
        {
            vector_receptie[i_receptie]=LINIE; //adaugam linia
        }
        if(i_receptie<5)//ne asiguram ca nu introducem mai mult de 5 intrari in vectorul de receptie , ca sa putem decoda
        {
        i_receptie++; //crestem index de receptie daca nu am atins limita
        }
        timer_receptie=0;  //resetam timer-ul pentru ca am adaugat ce am dori
        flag_apasat=0;//resetam si flagul de apasat
    }
    else if((inC==0 )&& (flag_apasat==0))//nu avem nimic pe pinC deci aflam daca e sfarsit de receptie
    {
        PORTB=0x08;
       if(i_receptie>0) //cat timp nu este nimic pe bitul 0 de pe pinC aflam daca este doar o pauza intre intrari sau sfarsit de receptie
        {
        
        timer_repaus++;
        if(timer_repaus>3)//daca pauza intre receptie este mare putem trece la decodare
        {
            flag_decodare=1;  //flag ca sa putem face decodarea
            timer_repaus=0;//resetam timer-ul 
        }
        }
         
        
    }
    switch(S)
    {
    case(0):
    if(flag_trasnmitere==0) //se va aprinde ledul 3 doar daca nu trasnmitem ceva si cand suntem in starea repaus
    {
    PORTB=0x04;
    }
    if((in&0x04)!=0)S=1;//din starea 0 sau repaus verificam daca dorim starea de write
   
   //if((in&temp)==0)S=4;//testam daca am apasat butonul de trasnmitere
    
    
    
    if((inD&0x80)!=0 &&( flag_trigger_trasnmitere==0)&& ( flag_blocaj_trasnmitere==0) &&(flag_blocaj_intre_cvt==0)) 
    {
     flag_trigger_trasnmitere=1;
    S=2;//trecem in starea de trasnmitere daca avem apasat pe pinD butonul de trasnmitere cu celalalte flaguri
    }
    if((inD&0x80)==0)
    {
     flag_trigger_trasnmitere=0;
    }
    break;
    
    
    
    
    
    case(1):       //starea de write
    PORTB=0x01;
    if((in&0x04)==0)
    {
    S=3;
    }

    if(((in&0x02)!=0) && (flag_confirm==0))//am apasat pe confirm adaugam in vectorul de litere iar 
       { 
        if(index_litere<nr_max_litere)    //verificam daca am este loc in vector de alte litere
        {
             vector_litere[index_litere]=litera;  //adaugam litera dorita in vector si crestem indexul
             index_litere++;
        }
        flag_confirm=1;      //folosim flagul de confirm ca sa ne asiguram ca nu vom introduce aceasi valoarea de 2 ori daca am alsat butonul de confirm apasat
        }
    else if((in&0x02)==0)//am eliberat butonul de write , inseamna ca am termiant de introdus litere
       {
       flag_confirm=0;//  resetam flagul
       }
       if(((in&0x01)!=0) && (flag_stergere==0))//ama apasat pe butonul de stergere
       {
        if(index_litere>0)
       {
        index_litere--;//am scazut indexul astfel ca urmatoarea litera va lua locul celei sterse
       }
         flag_stergere=1;  //punem flagul de sterge pe 1 ca sa nu stergem multiple litere 
       }
        else if((in&0x01)==0)
       {
        flag_stergere=0;// resetam flagul
       }
    if((in&0x08)!=0)//am apasat butonul de reset ca se ne putem intorace in repaus si sa trasnmitem literele
        {
        S=3;
    
        }
    
    break;
    case(2):
    //apelam functie de trasnmitere a literei
    
     //salvam intr-un vector cuvantul dorit
    //am trasnmis ne intoarcem in repaus
    //resetam vectorul

    S=3;//dupa trasmitere ne ducem in starea de reset
    flag_trasnmitere=1;//functia de trasnmitere se va apela in main aici doar ne asiguram ca dupa ce am apasat pe butonul de transmitere sa apelam functia de trasnmitere
    break;
   
    case(3):
    S=0;           //ne intoarcem in starea de repaus daca s-a terminat trasnmiterea sau am apasat pe reset
    break;
    }
}


void main(void)
{
// Declare your local variables here
//TABA[0]=A0;
//TABA[1]=A1;
//S
//out=0xFF;

// Crystal Oscillator division factor: 1
#pragma optsize-
CLKPR=(1<<CLKPCE);
CLKPR=(0<<CLKPCE) | (0<<CLKPS3) | (0<<CLKPS2) | (0<<CLKPS1) | (0<<CLKPS0);
#ifdef _OPTIMIZE_SIZE_
#pragma optsize+
#endif

// Input/Output Ports initialization
// Port A initialization
// Function: Bit7=In Bit6=In Bit5=In Bit4=In Bit3=In Bit2=In Bit1=In Bit0=In 
DDRA=(0<<DDA7) | (0<<DDA6) | (0<<DDA5) | (0<<DDA4) | (0<<DDA3) | (0<<DDA2) | (0<<DDA1) | (0<<DDA0);
// State: Bit7=T Bit6=T Bit5=T Bit4=T Bit3=T Bit2=T Bit1=T Bit0=T 
PORTA=(0<<PORTA7) | (0<<PORTA6) | (0<<PORTA5) | (0<<PORTA4) | (0<<PORTA3) | (0<<PORTA2) | (0<<PORTA1) | (0<<PORTA0);

// Port B initialization
// Function: Bit7=Out Bit6=Out Bit5=Out Bit4=Out Bit3=Out Bit2=Out Bit1=Out Bit0=Out 
DDRB=(1<<DDB7) | (1<<DDB6) | (1<<DDB5) | (1<<DDB4) | (1<<DDB3) | (1<<DDB2) | (1<<DDB1) | (1<<DDB0);
// State: Bit7=0 Bit6=0 Bit5=0 Bit4=0 Bit3=0 Bit2=0 Bit1=0 Bit0=0 
PORTB=(0<<PORTB7) | (0<<PORTB6) | (0<<PORTB5) | (0<<PORTB4) | (0<<PORTB3) | (0<<PORTB2) | (0<<PORTB1) | (0<<PORTB0);

// Port C initialization
// Function: Bit7=In Bit6=In Bit5=In Bit4=In Bit3=In Bit2=In Bit1=In Bit0=In 
DDRC=(0<<DDC7) | (0<<DDC6) | (0<<DDC5) | (0<<DDC4) | (0<<DDC3) | (0<<DDC2) | (0<<DDC1) | (0<<DDC0);
// State: Bit7=T Bit6=T Bit5=T Bit4=T Bit3=T Bit2=T Bit1=T Bit0=T 
PORTC=(0<<PORTC7) | (0<<PORTC6) | (0<<PORTC5) | (0<<PORTC4) | (0<<PORTC3) | (0<<PORTC2) | (0<<PORTC1) | (0<<PORTC0);

// Port D initialization
// Function: Bit7=In Bit6=In Bit5=In Bit4=In Bit3=In Bit2=In Bit1=In Bit0=In 
DDRD=(0<<DDD7) | (0<<DDD6) | (0<<DDD5) | (0<<DDD4) | (0<<DDD3) | (0<<DDD2) | (0<<DDD1) | (0<<DDD0);
// State: Bit7=T Bit6=T Bit5=T Bit4=T Bit3=T Bit2=T Bit1=T Bit0=T 
PORTD=(0<<PORTD7) | (0<<PORTD6) | (0<<PORTD5) | (0<<PORTD4) | (0<<PORTD3) | (0<<PORTD2) | (0<<PORTD1) | (0<<PORTD0);

// Timer/Counter 0 initialization
// Clock source: System Clock
// Clock value: Timer 0 Stopped
// Mode: Normal top=0xFF
// OC0A output: Disconnected
// OC0B output: Disconnected
TCCR0A=(0<<COM0A1) | (0<<COM0A0) | (0<<COM0B1) | (0<<COM0B0) | (0<<WGM01) | (0<<WGM00);
TCCR0B=(0<<WGM02) | (0<<CS02) | (0<<CS01) | (0<<CS00);
TCNT0=0x00;
OCR0A=0x00;
OCR0B=0x00;

// Timer/Counter 1 initialization
// Clock source: System Clock
// Clock value: 31.250 kHz
// Mode: CTC top=OCR1A
// OC1A output: Disconnected
// OC1B output: Disconnected
// Noise Canceler: Off
// Input Capture on Falling Edge
// Timer Period: 0.1 s
// Timer1 Overflow Interrupt: Off
// Input Capture Interrupt: Off
// Compare A Match Interrupt: On
// Compare B Match Interrupt: Off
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
// Clock source: System Clock
// Clock value: Timer2 Stopped
// Mode: Normal top=0xFF
// OC2A output: Disconnected
// OC2B output: Disconnected
ASSR=(0<<EXCLK) | (0<<AS2);
TCCR2A=(0<<COM2A1) | (0<<COM2A0) | (0<<COM2B1) | (0<<COM2B0) | (0<<WGM21) | (0<<WGM20);
TCCR2B=(0<<WGM22) | (0<<CS22) | (0<<CS21) | (0<<CS20);
TCNT2=0x00;
OCR2A=0x00;
OCR2B=0x00;

// Timer/Counter 0 Interrupt(s) initialization
TIMSK0=(0<<OCIE0B) | (0<<OCIE0A) | (0<<TOIE0);

// Timer/Counter 1 Interrupt(s) initialization
TIMSK1=(0<<ICIE1) | (0<<OCIE1B) | (1<<OCIE1A) | (0<<TOIE1);

// Timer/Counter 2 Interrupt(s) initialization
TIMSK2=(0<<OCIE2B) | (0<<OCIE2A) | (0<<TOIE2);

// External Interrupt(s) initialization
// INT0: Off
// INT1: Off
// INT2: Off
// Interrupt on any change on pins PCINT0-7: Off
// Interrupt on any change on pins PCINT8-15: Off
// Interrupt on any change on pins PCINT16-23: Off
// Interrupt on any change on pins PCINT24-31: Off
EICRA=(0<<ISC21) | (0<<ISC20) | (0<<ISC11) | (0<<ISC10) | (0<<ISC01) | (0<<ISC00);
EIMSK=(0<<INT2) | (0<<INT1) | (0<<INT0);
PCICR=(0<<PCIE3) | (0<<PCIE2) | (0<<PCIE1) | (0<<PCIE0);

// USART0 initialization
// USART0 disabled
UCSR0B=(0<<RXCIE0) | (0<<TXCIE0) | (0<<UDRIE0) | (0<<RXEN0) | (0<<TXEN0) | (0<<UCSZ02) | (0<<RXB80) | (0<<TXB80);

// USART1 initialization
// USART1 disabled
UCSR1B=(0<<RXCIE1) | (0<<TXCIE1) | (0<<UDRIE1) | (0<<RXEN1) | (0<<TXEN1) | (0<<UCSZ12) | (0<<RXB81) | (0<<TXB81);

// Analog Comparator initialization
// Analog Comparator: Off
// The Analog Comparator's positive input is
// connected to the AIN0 pin
// The Analog Comparator's negative input is
// connected to the AIN1 pin
ACSR=(1<<ACD) | (0<<ACBG) | (0<<ACO) | (0<<ACI) | (0<<ACIE) | (0<<ACIC) | (0<<ACIS1) | (0<<ACIS0);
ADCSRB=(0<<ACME);
// Digital input buffer on AIN0: On
// Digital input buffer on AIN1: On
DIDR1=(0<<AIN0D) | (0<<AIN1D);

// ADC initialization
// ADC disabled
ADCSRA=(0<<ADEN) | (0<<ADSC) | (0<<ADATE) | (0<<ADIF) | (0<<ADIE) | (0<<ADPS2) | (0<<ADPS1) | (0<<ADPS0);

// SPI initialization
// SPI disabled
SPCR=(0<<SPIE) | (0<<SPE) | (0<<DORD) | (0<<MSTR) | (0<<CPOL) | (0<<CPHA) | (0<<SPR1) | (0<<SPR0);

// TWI initialization
// TWI disabled
TWCR=(0<<TWEA) | (0<<TWSTA) | (0<<TWSTO) | (0<<TWEN) | (0<<TWIE);

// Globally enable interrupts
#asm("sei")

while (1)
      { 
     
      if(flag_trasnmitere==1)    //verificam ca dorim sa transmitem ce in vectorul de transmitere 
        {
        for(i_ltr=0;i_ltr<index_litere;i_ltr++) 
        {
        fct_transmitere(vector_litere[i_ltr]); //apelam functia de trasnmitere pentru fiecare litera din vectorul de transmitere
            PORTB=0x02;//aprindem ledul de trasnmitere
        delay_ms(3*timp);//pauza intre litere trasnmite
        }
        flag_trasnmitere=0;     //resetam flagul
        index_litere=0;//presupunem ca am terminat cuvantul dorit de transmis
        PORTB=0;       //resetam si portb
        flag_blocaj_intre_cvt=1;//flag dupa ce am terminat de transmis toate cuvintele sa nu rulam alte chestii din intrerupere
        delay_ms(7*timp);//pauza intre trasnmiteri
         flag_blocaj_intre_cvt=0; //resetam flag
        #asm("nop");
      }
      
      if(flag_decodare==1)     //verificam daca dorim sa decodam
      {
        PORTB=0x08; //aprindem ledul de receptie

        fct_decodare();     //apelam functia de decodare
        
         for(j=0;j<=4;j++)
      {
      vector_receptie[j]=0;      //resetam vecotorul de receptie 
      }
      
      
         i_receptie=0;  //resetam indexul de receptie
        if(iltr_receptionata>=3)  //verificam daca in receptia noastra nu a fost si un mesaj sos folosind functia sos
        {
        fct_test_sos();
        }
      flag_decodare=0;    
      }
}
}




