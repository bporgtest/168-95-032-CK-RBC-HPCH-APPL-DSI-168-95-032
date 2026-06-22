/*---------------------------------------------------------------------------
;	Copyright (C) 2002 CYGNAL INTEGRATED PRODUCTS, INC.
; 	All rights reserved.
;
;
; 	FILE NAME  	: C8051F310.H
; 	TARGET MCUs	: C8051F310, 'F311
; 	DESCRIPTION	: Register/bit definitions for the C8051F31x product family.
;
; 	REVISION 1.1
;     -- SPICFG --> SPI0CFG
;     -- SPICKR --> SPI0CKR
;     -- SPIDAT --> SPI0DAT
;     -- removed CLKMUL (0xb9)
;     -- AMUX0N --> AMX0N
;     -- AMUX0P --> AMX0P
;
;  Modified:  5/04/2005 SWT
;    -> Added several SFR16 WORD registers
;    -> Added VDM0CN
;---------------------------------------------------------------------------*/

/*  BYTE Registers  */
                        /* Any new Si8250 regs, as compared w/ F310, are marked *** */
sfr P0       = 0x80;    /* PORT 0                                                   */
sfr SP       = 0x81;    /* STACK POINTER                                            */
sfr DPL      = 0x82;    /* DATA POINTER - LOW BYTE                                  */
sfr DPH      = 0x83;    /* DATA POINTER - HIGH BYTE                                 */
sfr CRC0CN   = 0x84;    /* CRC0 CONTROL                                         *** */
sfr CRC0IN   = 0x85;    /* CRC0 DATA INPUT                                      *** */
sfr CRC0DAT  = 0x86;    /* CRC0 DATA OUTPUT                                     *** */
sfr PCON     = 0x87;    /* POWER CONTROL                                            */
sfr TCON     = 0x88;    /* TIMER CONTROL                                            */
sfr TMOD     = 0x89;    /* TIMER MODE                                               */
sfr TL0      = 0x8A;    /* TIMER 0 - LOW BYTE                                       */
sfr TL1      = 0x8B;    /* TIMER 1 - LOW BYTE                                       */
sfr TH0      = 0x8C;    /* TIMER 0 - HIGH BYTE                                      */
sfr TH1      = 0x8D;    /* TIMER 1 - HIGH BYTE                                      */
sfr CKCON    = 0x8E;    /* CLOCK CONTROL                                            */
sfr PSCTL    = 0x8F;    /* PROGRAM STORE R/W CONTROL                                */

sfr P1       = 0x90;    /* PORT 1                                                   */
sfr TMR3CN   = 0x91;    /* TIMER 3 CONTROL                                          */
sfr TMR3RLL  = 0x92;    /* TIMER 3 RELOAD LOW                                       */
sfr TMR3RLH  = 0x93;    /* TIMER 3 RELOAD HIGH                                      */
sfr TMR3L    = 0x94;    /* TIMER 3 LOW BYTE                                         */
sfr TMR3H    = 0x95;    /* TIMER 3 HIGH BYTE                                        */
sfr REFDAC0L = 0x96;    /* REFDAC LOW BYTE DATA                                 *** */
sfr REFDAC0H = 0x97;    /* REFDAC HIGH BYTE DATA                                *** */
sfr SCON0    = 0x98;    /* SERIAL PORT 0 CONTROL                                    */
sfr SBUF0    = 0x99;    /* SERIAL PORT 0 BUFFER                                     */
sfr DPWMTLCD3= 0x9A;    /* DPWM TRIM AND LIMIT DATA 3                           *** */
sfr CPT0CN   = 0x9B;    /* COMPARATOR 0 CONTROL                                     */
sfr OSCLCN   = 0x9C;    /* LOW FREQUENCY OSCILLATOR CONTROL                     *** */
sfr CPT0MD   = 0x9D;    /* COMPARATOR 0 MODE                                        */
sfr DPWMULOCK= 0x9E;    /* DPWM SYMMETRY LOCK CONTROL                           *** */
sfr CPT0MX   = 0x9F;    /* COMPARATOR 0 MUX                                         */

sfr IPKCN    = 0xA0;    /* PEAK CURRENT DETECTOR CONTROL                        *** */
sfr DPWMTLCD0= 0xA1;    /* DPWM TRIM AND LIMIT DATA 0                           *** */
sfr DPWMTLCD1= 0xA2;    /* DPWM TRIM AND LIMIT DATA 1                           *** */
sfr DPWMTLCD2= 0xA3;    /* DPWM TRIM AND LIMIT DATA 2                           *** */
sfr P0MDOUT  = 0xA4;    /* PORT 0 OUTPUT MODE                                       */
sfr P1MDOUT  = 0xA5;    /* PORT 1 OUTPUT MODE                                       */
sfr DPWMOUT  = 0xA6;    /* DPWM OUTPUT DATA                                     *** */
sfr SFRPAGE  = 0xA7;    /* SFR PAGE                                             *** */
sfr IE       = 0xA8;    /* INTERRUPT ENABLE                                         */
sfr CLKSEL   = 0xA9;    /* CLOCK SOURCE SELECT                                      */
sfr EMI0CN   = 0xAA;    /* EXTERNAL MEMORY INTERFACE CONTROL                        */
sfr ADC0ADDR = 0xAB;    /* ADC0 INDIRECT ADDRESS                                *** */
sfr ADC0DATA = 0xAC;    /* ADC0 INDIRECT DATA                                   *** */
sfr DPWMADDR = 0xAD;    /* DPWM INDIRECT ADDRESS                                *** */
sfr DPWMDATA = 0xAE;    /* DPWM INDIRECT DATA                                   *** */
sfr ONESHOT  = 0xAF;    /* FLASH ONESHOT PERIOD                                 *** */

sfr P0ODEN   = 0xB0;    /* PORT 0 OVERDRIVE                                     *** */
sfr OSCXCN   = 0xB1;    /* EXTERNAL OSCILLATOR CONTROL                              */
sfr OSCICN   = 0xB2;    /* INTERNAL OSCILLATOR CONTROL                              */
sfr OSCICL   = 0xB3;    /* INTERNAL OSCILLATOR CALIBRATION                          */
sfr ADC0STA0 = 0xB5;    /* ADC0 STATUS 0                                        *** */
sfr FLSCL    = 0xB6;    /* FLASH SCALE                                              */
sfr FLKEY    = 0xB7;    /* FLASH LOCK & KEY                                         */
sfr IP       = 0xB8;    /* INTERRUPT PRIORITY                                       */
sfr PLLCN    = 0xB9;    /* PLL CONTROL                                          *** */
sfr ADC0TK   = 0xBA;    /* ADC0 TRACKING MODE SELECT                            *** */
sfr ADC0MX   = 0xBB;    /* ADC0 AMUX CHANNEL SELECT                             *** */
sfr ADC0CF   = 0xBC;    /* ADC0 CONFIGURATION                                       */
sfr ADC0L    = 0xBD;    /* ADC0 DATA LOW                                            */
sfr16 ADC0   = 0xBD;    /* ADC 0 DATA - LOW/HIGH WORD                               */
sfr ADC0H    = 0xBE;    /* ADC0 DATA HIGH                                           */
sfr ADC0STA1 = 0xBF;    /* ADC0 STATUS 1                                        *** */

sfr SMB0CN   = 0xC0;    /* SMBUS CONTROL                                            */
sfr SMB0CF   = 0xC1;    /* SMBUS CONFIGURATION                                      */
sfr SMB0DAT  = 0xC2;    /* SMBUS DATA                                               */
sfr ADC0GTL  = 0xC3;    /* ADC0 GREATER-THAN LOW                                    */
sfr ADC0GTH  = 0xC4;    /* ADC0 GREATER-THAN HIGH                                   */
sfr ADC0LTL  = 0xC5;    /* ADC0 LESS-THAN LOW                                       */
sfr ADC0LTH  = 0xC6;    /* ADC0 LESS-THAN HIGH                                      */
sfr ADC0LM0  = 0xC7;    /* ADC0 LIMIT INTERRUPT FLAG 0                          *** */
sfr TMR2CN   = 0xC8;    /* TIMER 2 CONTROL                                          */
sfr ADC0LM1  = 0xC9;    /* ADC0 LIMIT INTERRUPT FLAG 1                          *** */
sfr TMR2RLL  = 0xCA;    /* TIMER 2 RELOAD LOW                                       */
sfr TMR2RLH  = 0xCB;    /* TIMER 2 RELOAD HIGH                                      */
sfr TMR2L    = 0xCC;    /* TIMER 2 LOW BYTE                                         */
sfr TMR2H    = 0xCD;    /* TIMER 2 HIGH BYTE                                        */
sfr PIDCN    = 0xCE;    /* PID FILTER CONTROL                                   *** */
sfr PIDUN    = 0xCF;    /* DSP FILTER OUTPUT U(N)                               *** */

sfr PSW      = 0xD0;    /* PROGRAM STATUS WORD                                      */
sfr REF0CN   = 0xD1;    /* VOLTAGE REFERENCE 0 CONTROL                              */
sfr ICYCST   = 0xD2;    /* CURRENT LIMITER STATUS                               *** */
sfr TRDETCN  = 0xD3;    /* TRANSIENT DETECTOR CONTROL                           *** */
sfr P0SKIP   = 0xD4;    /* PORT 0 CROSSBAR SKIP                                     */
sfr P1SKIP   = 0xD5;    /* PORT 1 CROSSBAR SKIP                                     */
sfr LEBCN    = 0xD6;    /* LEADING EDGE BLANKING CONTROL                        *** */
sfr OCPCN    = 0xD7;    /* OVERCURRENT PROTECTION CONTROL                       *** */
sfr PCA0CN   = 0xD8;    /* PCA0 CONTROL                                             */
sfr PCA0MD   = 0xD9;    /* PCA0 MODE                                                */
sfr PCA0CPM0 = 0xDA;    /* PCA0 MODULE 0 MODE                                       */
sfr PCA0CPM1 = 0xDB;    /* PCA0 MODULE 1 MODE                                       */
sfr PCA0CPM2 = 0xDC;    /* PCA0 MODULE 2 MODE                                       */
sfr PIDA0CN  = 0xDD;    /* PID FILTER COEFFICIENT A0                            *** */
sfr PIDDECCN = 0xDE;    /* SINC FILTER DECIMATION RATIO                         *** */
sfr CRC0FLIP = 0xDF;    /* CRC0 BIT FLIP                                        *** */

sfr ACC      = 0xE0;    /* ACCUMULATOR                                              */
sfr XBR0     = 0xE1;    /* DIGITAL CROSSBAR CONFIGURATION REGISTER 0                */
sfr XBR1     = 0xE2;    /* DIGITAL CROSSBAR CONFIGURATION REGISTER 1                */
sfr PFE0CN   = 0xE3;    /* PREFETCH ENGINE CONTROL                              *** */
sfr IT01CF   = 0xE4;    /* INT0/INT1 CONFIGURATION                                  */
sfr PIDA3CN  = 0xE5;    /* PID FILTER COEFFICIENT A3                            *** */
sfr EIE1     = 0xE6;    /* EXTERNAL INTERRUPT ENABLE 1                              */
sfr EIE2     = 0xE7;    /* EXTERNAL INTERRUPT ENABLE 2                          *** */
sfr ADC0CN   = 0xE8;    /* ADC 0 CONTROL                                            */
sfr PCA0CPL1 = 0xE9;    /* PCA0 MODULE 1 CAPTURE/COMPARE REGISTER LOW BYTE          */
sfr16  PCA0CP1 =   0xE9;/* PCA capture 1 reg  LOW/HIGH WORD                         */
sfr PCA0CPH1 = 0xEA;    /* PCA0 MODULE 1 CAPTURE/COMPARE REGISTER HIGH BYTE         */
sfr PCA0CPL2 = 0xEB;    /* PCA0 MODULE 2 CAPTURE/COMPARE REGISTER LOW BYTE          */
sfr16  PCA0CP2 =   0xEB;/* PCA capture 2 reg  LOW/HIGH WORD                         */
sfr PCA0CPH2 = 0xEC;    /* PCA0 MODULE 2 CAPTURE/COMPARE REGISTER HIGH BYTE         */
sfr PIDA1CN  = 0xED;    /* PID FILTER COEFFICIENT A1                            *** */
sfr PIDA2CN  = 0xEE;    /* PID FILTER COEFFICIENT A2                            *** */
sfr RSTSRC   = 0xEF;    /* RESET SOURCE                                             */

sfr B        = 0xF0;    /* B REGISTER                                               */
sfr REFDACMD = 0xF1;    /* REFDAC MODE                                          *** */
sfr P1MDIN   = 0xF2;    /* PORT 1 INPUT MODE REGISTER                               */
sfr PIDKPCN  = 0xF3;    /* PID FILTER COEFFICIENT KP                            *** */
sfr PIDKICN  = 0xF4;    /* PID FILTER COEFFICIENT KI                            *** */
sfr PIDKDCN  = 0xF5;    /* PID FILTER COEFFICIENT KD                            *** */
sfr EIP1     = 0xF6;    /* EXTERNAL INTERRUPT PRIORITY 1                            */
sfr EIP2     = 0xF7;    /* EXTERNAL INTERRUPT PRIORITY 2                            */
sfr DPWMCN   = 0xF8;    /* DPWM CONTROL                                         *** */
sfr PCA0L    = 0xF9;    /* PCA0 COUNTER REGISTER LOW BYTE                           */
sfr PCA0H    = 0xFA;    /* PCA0 COUNTER REGISTER HIGH BYTE                          */
sfr PCA0CPL0 = 0xFB;    /* PCA MODULE 0 CAPTURE/COMPARE REGISTER LOW BYTE           */
sfr16  PCA0CP0 =   0xFB;/* PCA capture 0 reg  LOW/HIGH WORD                         */
sfr PCA0CPH0 = 0xFC;    /* PCA MODULE 0 CAPTURE/COMPARE REGISTER HIGH BYTE          */
sfr ADC1DAT  = 0xFD;    /* ADC 1 DATA                                           *** */
sfr ADC1CN   = 0xFE;    /* ADC 1 CONTROL                                        *** */
sfr VDM0CN   = 0xFF;    /* Vdd Monitor Control                                      */


/*  BIT Registers  */

/*  TCON  0x88 */
sbit IT0     = TCON ^ 0;   /* EXT INTERRUPT 0 TYPE (EDGE OR LEVEL)                  */
sbit IE0     = TCON ^ 1;   /* EXT INTERRUPT 0 DETECTION FLAG                        */
sbit IT1     = TCON ^ 2;   /* EXT ENABLE INTERRUPT TYPE (EDGE OR LEVEL)             */
sbit ENABX   = TCON ^ 3;   /* EXT ENABLE INTERRUPT DETECTION FLAG               *** */
sbit TR0     = TCON ^ 4;   /* TIMER 0 ON/OFF CONTROL                                */
sbit TF0     = TCON ^ 5;   /* TIMER 0 OVERFLOW FLAG                                 */
sbit TR1     = TCON ^ 6;   /* TIMER 1 ON/OFF CONTROL                                */
sbit TF1     = TCON ^ 7;   /* TIMER 1 OVERFLOW FLAG                                 */

/*  SCON0  0x98 */
sbit RI0     = SCON0 ^ 0;  /* RECEIVE INTERRUPT FLAG                                */
sbit TI0     = SCON0 ^ 1;  /* TRANSMIT INTERRUPT FLAG                               */
sbit RB80    = SCON0 ^ 2;  /* RECEIVE BIT 8                                         */
sbit TB80    = SCON0 ^ 3;  /* TRANSMIT BIT 8                                        */
sbit REN0    = SCON0 ^ 4;  /* RECEIVE ENABLE                                        */
sbit MCE0    = SCON0 ^ 5;  /* MULTIPROCESSOR COMMUNICATION ENABLE                   */
sbit S0MODE  = SCON0 ^ 7;  /* SERIAL MODE CONTROL BIT 0                             */

/*  IPKCN  0xA0 */
sbit HYST0   = IPKCN ^ 0;  /* PEAK COMPARATOR HYSTERESIS CONTROL                *** */
sbit HYST1   = IPKCN ^ 1;  /*                                                   *** */
sbit VT0     = IPKCN ^ 2;  /* PEAK CURRENT COMPARATOR VOLTAGE THRESHOLD CONTROL *** */
sbit VT1     = IPKCN ^ 3;  /*                                                   *** */
sbit VT2     = IPKCN ^ 4;  /*                                                   *** */
sbit VT3     = IPKCN ^ 5;  /*                                                   *** */
sbit ICYCIRQ = IPKCN ^ 6;  /* PEAK CURRENT COMPARATOR INTERRUPT OUTPUT          *** */
sbit IPKEN   = IPKCN ^ 7;  /* PEAK CURRENT COMPARATOR ENABLE                    *** */

/*  IE  0xA8 */
sbit EX0     = IE ^ 0;     /* EXTERNAL INT_INT0 ENABLE                              */
sbit EOCP    = IE ^ 1;     /* OVERCURRENT PROTECTION FAULT INTERRUPT ENABLE     *** */
sbit EAIN0_V = IE ^ 2;     /* AIN0/VIN WINDOW DETECTOR INTERRUPT ENABLE         *** */
sbit ES0     = IE ^ 3;     /* UART0 INTERRUPT ENABLE                                */
sbit ETRDET  = IE ^ 4;     /* TRANSIENT DETECTOR INTERRUPT ENABLE               *** */
sbit ECP0    = IE ^ 5;     /* COMPARATOR0 INTERRUPT ENABLE                      *** */
sbit ENINT   = IE ^ 6;     /* EXTERNAL INT_ENABLE ENABLE                        *** */
sbit EA      = IE ^ 7;     /* GLOBAL INTERRUPT ENABLE                               */

/*  EIE1(0xE6) and EIP1(0xF6) bitmaps */
#define IE1_EICYC   0x01;  /* PEAK CURRENT DETECTOR INTERRUPT ENABLE            *** */
#define IE1_EWADC0  0x02;  /* ADC0 WINDOW DETECTOR ENABLE                       *** */
#define IE1_EEOF    0x04;  /* DPWM END-OF-FRAME INTERRUPT ENABLE                *** */
#define IE1_EADC0   0x08;  /* ADC0 END-OF-CONVERSION INTERRUPT ENABLE           *** */
#define IE1_ET0     0x10;  /* TIMER 0 INTERRUPT ENABLE                          *** */
#define IE1_EVSENSE 0x20;  /* VSENSE WINDOW DETECTOR INTERRUPT ENABLE           *** */
#define IE1_EAIN1   0x40;  /* AIN1 WINDOW DETECTOR INTERRUPT ENABLE             *** */
#define IE1_EPCA0   0x80;  /* PCA0 INTERRUPT ENABLE                             *** */

/*  EIE2(0xE7) and EIP2(0xF7) bitmaps */
#define IE2_ET1     0x01;  /* TIMER 1 INTERRUPT ENABLE                          *** */
#define IE2_EAIN2   0x02;  /* AIN2 WINDOW DETECTOR INTERRUPT ENABLE             *** */
#define IE2_ET3     0x04;  /* TIMER 3 INTERRUPT ENABLE                          *** */
#define IE2_EAIN37T 0x08;  /* AIN[3-7] AND TEMPERATURE SENSOR INTERRUPT ENABLE  *** */
#define IE2_EADC1   0x10;  /* ADC1 END-OF-CONVERSION INTERRUPT ENABLE           *** */
#define IE2_ET2     0x20;  /* TIMER 2 INTERRUPT ENABLE                          *** */
#define IE2_ESMB0   0x40;  /* SMBUS INTERRUPT ENABLE                            *** */

/*  P0ODEN  0xB0 */
sbit ODEN0   = P0ODEN ^ 0; /* HIGH IMPEDANCE OVERDRIVE MODE ENABLE FOR P0.0 PIN *** */
sbit ODEN1   = P0ODEN ^ 1; /* HIGH IMPEDANCE OVERDRIVE MODE ENABLE FOR P0.1 PIN *** */
sbit ODEN2   = P0ODEN ^ 2; /* HIGH IMPEDANCE OVERDRIVE MODE ENABLE FOR P0.2 PIN *** */
sbit ODEN3   = P0ODEN ^ 3; /* HIGH IMPEDANCE OVERDRIVE MODE ENABLE FOR P0.3 PIN *** */
sbit ODEN4   = P0ODEN ^ 4; /* HIGH IMPEDANCE OVERDRIVE MODE ENABLE FOR P0.4 PIN *** */
sbit ODEN5   = P0ODEN ^ 5; /* HIGH IMPEDANCE OVERDRIVE MODE ENABLE FOR P0.5 PIN *** */
sbit ODEN6   = P0ODEN ^ 6; /* HIGH IMPEDANCE OVERDRIVE MODE ENABLE FOR P0.6 PIN *** */
sbit ODEN7   = P0ODEN ^ 7; /* HIGH IMPEDANCE OVERDRIVE MODE ENABLE FOR P0.7 PIN *** */

/*  IP  0xB8 */
sbit PINT0   = IP ^ 0;     /* EXTERNAL INT_INT0 PRIORITY CONTROL                    */
sbit POCP    = IP ^ 1;     /* OVERCURRENT PROTECTION FAULT INTERRUPT PRIORITY   *** */
sbit PAIN0_V = IP ^ 2;     /* AIN0/VIN WINDOW DETECTOR INTERRUPT PRIORITY CTRL  *** */
sbit PS0     = IP ^ 3;     /* UART0 INTERRUPT PRIORITY CONTROL                      */
sbit PTRDET  = IP ^ 4;     /* TRANSIENT DETECTOR INTERRUPT PRIORITY CONTROL     *** */
sbit PCP0    = IP ^ 5;     /* COMPARATOR0 INTERRUPT PRIORITY CONTROL            *** */
sbit PENAB   = IP ^ 6;     /* EXTERNAL INT_ENABLE PRIORITY CONTROL              *** */

/* SMB0CN 0xC0 */
sbit SI      = SMB0CN ^ 0; /* SMBUS0 INTERRUPT FLAG                                 */
sbit ACK     = SMB0CN ^ 1; /* ACKNOWLEDGE FLAG                                      */
sbit ARBLOST = SMB0CN ^ 2; /* ARBITRATION LOST INDICATOR                            */
sbit ACKRQ   = SMB0CN ^ 3; /* ACKNOWLEDGE REQUEST                                   */
sbit STO     = SMB0CN ^ 4; /* STOP FLAG                                             */
sbit STA     = SMB0CN ^ 5; /* START FLAG                                            */
sbit TXMODE  = SMB0CN ^ 6; /* TRANSMIT MODE INDICATOR                               */
sbit MASTER  = SMB0CN ^ 7; /* MASTER/SLAVE INDICATOR                                */

/*  TMR2CN 0xC8 */
sbit T2XCLK  = TMR2CN ^ 0; /* TIMER 2 EXTERNAL CLOCK SELECT                         */
sbit TR2     = TMR2CN ^ 2; /* TIMER 2 ON/OFF CONTROL                                */
sbit T2SPLIT = TMR2CN ^ 3; /* TIMER 2 SPLIT MODE ENABLE                             */
sbit TF2CEN  = TMR2CN ^ 4; /* TIMER 2 CAPTURE ENABLE                            *** */
sbit TF2LEN  = TMR2CN ^ 5; /* TIMER 2 LOW BYTE INTERRUPT ENABLE                     */
sbit TF2L    = TMR2CN ^ 6; /* TIMER 2 LOW BYTE OVERFLOW FLAG                        */
sbit TF2H    = TMR2CN ^ 7; /* TIMER 2 HIGH BYTE OVERFLOW FLAG                       */

/*  PSW 0xD0 */
sbit P       = PSW ^ 0;    /* ACCUMULATOR PARITY FLAG                               */
sbit F1      = PSW ^ 1;    /* USER FLAG 1                                           */
sbit OV      = PSW ^ 2;    /* OVERFLOW FLAG                                         */
sbit RS0     = PSW ^ 3;    /* REGISTER BANK SELECT 0                                */
sbit RS1     = PSW ^ 4;    /* REGISTER BANK SELECT 1                                */
sbit F0      = PSW ^ 5;    /* USER FLAG 0                                           */
sbit AC      = PSW ^ 6;    /* AUXILIARY CARRY FLAG                                  */
sbit CY      = PSW ^ 7;    /* CARRY FLAG                                            */

/* PCA0CN 0xD8H */
sbit CCF0    = PCA0CN ^ 0; /* PCA0 MODULE 0 CAPTURE/COMPARE FLAG                    */
sbit CCF1    = PCA0CN ^ 1; /* PCA0 MODULE 1 CAPTURE/COMPARE FLAG                    */
sbit CCF2    = PCA0CN ^ 2; /* PCA0 MODULE 2 CAPTURE/COMPARE FLAG                    */
sbit CR      = PCA0CN ^ 6; /* PCA0 COUNTER RUN CONTROL                              */
sbit CF      = PCA0CN ^ 7; /* PCA0 COUNTER OVERFLOW FLAG                            */

/* ADC0CN 0xE8H */
sbit AD0CM0  = ADC0CN ^ 0; /* ADC0 CONVERSION MODE SELECT 0                         */
sbit AD0CM1  = ADC0CN ^ 1; /* ADC0 CONVERSION MODE SELECT 1                         */
sbit AD0RBUFEN=ADC0CN ^ 2; /* ADC0 SAR BUFFER ENABLE                            *** */
sbit AD0WINT = ADC0CN ^ 3; /* ADC0 WINDOW COMPARE INTERRUPT FLAG                    */
sbit AD0BUSY = ADC0CN ^ 4; /* ADC0 BUSY FLAG                                        */
sbit AD0INT  = ADC0CN ^ 5; /* ADC0 CONVERISION COMPLETE INTERRUPT FLAG              */
sbit BURSTE  = ADC0CN ^ 6; /* ADC0 BURST MODE ENABLE                            *** */
sbit AD0EN   = ADC0CN ^ 7; /* ADC0 ENABLE                                           */

/* DPWMCN 0xF8H */
sbit EOFINT  = DPWMCN ^ 0; /* END-OF-FRAME INTERRUPT STATUS BIT                     */
sbit DPWMINPUT=DPWMCN ^ 1; /* DPWM INPUT MUX CONTROL BIT                            */
sbit DPWMAI  = DPWMCN ^ 2; /* DPWM ADDRESS AUTO-INCREMENT ENABLE                    */
sbit SWBP    = DPWMCN ^ 3; /* SOFTWARE DPWM BYPASS CONTROL                          */
sbit EMGY_EN = DPWMCN ^ 4; /* EMERGENCY SHUTDOWN MODE ENABLE BIT                    */
sbit HWBP_EN = DPWMCN ^ 5; /* HARDWARE DPWM BYPASS ENABLE                           */
sbit SYNC_EN = DPWMCN ^ 6; /* SYNC INPUT FUNCTION ENABLE BIT                        */
sbit DPWM_EN = DPWMCN ^ 7; /* DPWM ENABLE BIT                                       */
