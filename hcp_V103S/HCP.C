/*
|====================================================================
|
|  HCP.C  -  HCP Hand Controller firmware
|
|  This firmware implements the logic for the inductive charger
|  for the HC Base Controller.   The inductive charger allows a
|  the battery of the NOIB device to be charged when it is placed
|  in the HC Base cradle, by means of inductive coupling.
|
|  Target:  Silicon Labs SI8250
|  Board:   HCP 168-96-063
|
|  By:  S. Taylor
|       Data Spectrum, Inc
|       Redondo Beach CA 90278
|
|  Modified by AGA
|
|  Tools:
|     Cygnal IDE
|     Keil  C51
|
|  Routines included here:
|    MAIN() -  Main Loop
|    INIT() - hardware initialization
|    TIMER2_ISR()  -  Timer 2 interrupt service routine
|    INT0_ISR()  -  External Interrupt 0 service routine
|    DELAY() -  delay 10msec x N
|    DELAY_CYC() - delay N x 268nsec (approx) cycles
|    ADC0_CONVERT() - execute ADC convertion
|    SHOW_VERS()  - print program version string on debug port
|    SHOW_SERNO()  -  show unit serial number
|    ADC2DEGC()  -  scale ADC0 temp sensor to Deg C units
|    SHOW_DEBUG_DATA() - show Debug data values
|  PWR_STATE_UPDATE()  -   Charger Power State hanlding
|  SET_PWR_STATE()  -  change power state
|  DPWM_ENB() - turn charger ON/OFF
|  SHW_PWR_STATE() -  print power state
|  ADC_FLT_INIT() -  initialize ADC fiters
|  SHW_PWR_ENB() - show power enable ON/OFF state
|
|
|====================================================================
*/

#include "REG_8250.H"    /* SI8250 Registers */
#define  HCP_C
#include "HCP.H"        /* project defines */
#include "HCP_HSDEG.H"  /* Thermistor LUT */
#undef   HCP_C

#include "hcp_uart.h"   /* UART routines */
#include "hcp_cfg.h"    /* CFG routines */
#include <stdio.h>
#include <math.h>


/*** Global Values ***/

/*
|--------------------------------------------------------------------
|  MAIN() -  Main Loop
|--------------------------------------------------------------------
*/
void main(void)
{

    BYTE adc_cnt;
    BYTE xdata old_ctrl0, old_ctrl1;

    temp_B = RSTSRC;
    init();   /* init hardware registers etc */
    show_vers();
    printf("\nRSTSRC: %02bX", temp_B);
    show_serno();

    tmr_cnt = 0x01;
    temp_B = 0;

    DBG_LED_N = 1;  /* DBG off = !comm_active */

    delay(50);  /* delay 500msec to allow ADC ref to wakeup */
    adc_flt_init();    // Preloading ADC filters
    
    set_pwr_state(PWR_INIT_ST_0);  // Setup DPWM registers

    calibrate_filter_lmv321();   // calc cal values

    update_si8250_status();
    i2c_init();

    while(1){

        do_debug_menu();

        // LED follows DPWM Enable
        if (DPWM_EN)
            DBG_LED_N = 0;
        else
            DBG_LED_N = 1;

        // Every 10.0msec run time based tasks...
        if (main_timer==0x00) {
            main_timer = 0x01;
            adc_cnt++;
            if(adc_cnt > 3)
                adc_cnt = 0;
            /* Cycle through all A/D channels  */
            switch (adc_cnt) {
                case 0: 
                    adc_update(ADC0_24VSEN); 
                    break;
                case 1: 
                    adc_update(ADC0_ISUP); 
                    break;
                case 2: 
                    adc_update(ADC0_CTEMP);  
                    break;
                case 3: 
                    adc_update(ADC0_BTEMP); 
                    break;
            }

            /* Every 50msec run slow tasks */
            if(--tmr_cnt == 0){
                tmr_cnt = 5;
                blink_cnt++;
                // update Power States 
                pwr_state_update();
                update_si8250_status();
                // Show any changes in control register (from hub processor) 
                if((i2c_si8250_stat[SI_CTRL_0] != old_ctrl0)
                 || (i2c_si8250_stat[SI_CTRL_1] != old_ctrl1)){
                    printf("\nsi8250_ctrl: %02bX.%02bX", i2c_si8250_stat[SI_CTRL_1], i2c_si8250_stat[SI_CTRL_0]);
                    old_ctrl0 = i2c_si8250_stat[SI_CTRL_0];
                    old_ctrl1 = i2c_si8250_stat[SI_CTRL_1];
                }
                if(blink_cnt >= 5){  /* every 250msec */
                    blink_cnt = 0;
                    BLINK_LED_N = !BLINK_LED_N;
                }

                /* end 250msec tasks */
            }
        }
    }
}


/*
|--------------------------------------------------------------------
|   INIT() - hardware initialization
|--------------------------------------------------------------------
*/
void init(void){

    // disable watchdog timer
    PCA0MD &= ~0x40;     /* disable watchdog timer */

    // Disable *all* interrupts
    IE = 0x00;          /* EA = 0 */

    // SI8250 begins running on Low-Frequency Internal Oscillator.
    // Enable High-Frequency Internal Oscillator as soon as possible
    // to give it time to stabilize at the programmed frequency of 24.5MHz
    OSCICN = 0x87;  // bit7: IOSCEN = 1 to enable internal oscillator
                    // bit6: IFRDY reads 0=internal osc not running at programmed freq
                    //                   1=internal osc is running at programmed freq
                    // bit5: SUSPEND = 0 (not suspended)
                    //b[2-0]: IFCN[2-0] = 111 for SYSCLK freq = OSC freq / 1 (24.5Mhz)

    // Disable remaining interrupts
    EIE1 = 0x00;        /* disabled all extended interrupts */
    EIE2 = 0x00;        /* disabled all extended interrupts */
    IP = 0x00;          /* all low priority */
    EIP1 = 0x00;
    EIP2 = 0x00;

    //  Enable VDD Monitor
    VDM0CN = 0x80;    /* VDMEN = 1 */

    /* Configure I/O Ports and crossbar
     |
     |     P0.7 = test point tp27 (init:1)
     |     P0.6 = test point tp26 (init:1)
     |     P0.5 = RX0 = UART0 recieve input (init:1)
     |     P0.4 = TX0 = UART0 transmit output (init:1)
     |     P0.3 = test point tp24 (init:1)
     |     P0.2 = test point tp23 (init:1)
     |     P0.1 = SCL I2C clock output
     |     P0.0 = SDA bidirectional I2C data
     |
     |     All others are simple I/O
     */
    P0 = 0xFF;       /* all outputs high  */
    P0MDOUT = 0xDE;  /* P0.7,P0.6,P0.4, P0[3-1] outputs (1=push-pull), rest are inputs (0=open drain) */
    P0SKIP = 0x00;   /* skip none */

    /*
     |     P1.7 = C2D (for programming) or test point (init:1)
     |     P1.6 = STAT_LED_N = output (init:0)
     |     P1.5 = BLINK_LED_N = output (init:0)
     |     P1.4 = test point tp32 (init:1)
     |     P1.3 = test point tp31 (init:1)
     |     P1.2 = CTEMP = analog input (init:1)
     |     P1.1 = ISUP = analog input (init:1)
     |     P1.0 = +24VSEN = analog input (init:1)
     |
     */
    P1 = 0x9F;       /* all outputs high, except P1.5, P1.6 */
    P1MDIN = 0xF8;   /* analog (0), all others digital (1) */
    P1MDOUT = 0xF8;  /* P1[7-2] outputs (1=push-pull), others are input/output (0=open drain) */
    P1SKIP = 0x07;   /* skip P1.2, P1.1, P1.0 (three analog inputs used) */

    /*
    |      XBR0.7 = Not Used = 0
    |      XBR0.6 = Not used = 0
    |      XBR0.5 = CP0AE, 0=disable Async CP0
    |      XBR0.4 = CP0E, 0=Disable CP0
    |      XBR0.3 = SYSCKE, 0=Disable SYSCLK output
    |      XBR0.2 = SMB0E, 0=Disable SMB
    |      XBR0.1 = DPWM SYNC, 0=Disable DPWM SYNC
    |      XBR0.0 = URT0E, 1=Enable UART0
    */
    XBR0 = 0x05;     /* enable: SMB and UART0 */
    /*
    |      XBR1.7 = WEAKPUD, 0=enable weak pullups
    |      XBR1.6 = XBARE, 1=Enable Crossbar
    |      XBR1.5 = T1E, 0=disable T1
    |      XBR1.4 = T0E, 0=disable T0
    |      XBR1.3 = ECIE, 0 =disable PCA0 External counter input
    |      XBR1.2 = PCA0ME.2, 0    000=CEX0, CEX1, CEX2 disabled
    |      XBR1.1 = PCA0ME.1, 0
    |      XBR1.0 = PCA0ME.0, 0
    */
    XBR1 = 0x40;     /* enable: crossbar.  All CEX (CEX[0-2]) are disabled */

    /*
     |  Setup for high-frequency internal oscillator:
     |
     |   Up till now we have been running on 80kHz low-frequency internal oscillator
     |   Register values: CLKSEL=0x03, OSCLCN=11xxxx11bin (OSCLD[1-0]=11 for divide-by-1)
     |
     |   We'll setup for:
     |      High-Freq Internal Oscillator = 24.5MHz
     |      Register values: OSCICN = 0x80, OSCICL = not modified (OSCICL is for calibration)
     |
     |      SYSCLK is derived from internal osc  (SFR reg CLKSEL = 0x00)
     |      SYSCLK = HIGH_FREQ_INTERNAL_OSC / 1   (SFR reg OSCICN = 0x80)
     |      SYSCLK = 24.50MHz 
     */
    while ((OSCICN & 0x40)==0x00){} // Wait for high-freq internal oscillator to stabilize
    CLKSEL = 0x00;                  // Switch to high-freq internal oscillator

    /*
     |    Sysclk = 24,500,000Hz
     |
     |  Timer Usage:
     |     Timer 0      - not used
     |     Timer 1      - Baud Rate for UART0 & I2C Bus Clk
     |     Timer 2      - 10msec periodic interrupt
     |     Timer 3      - not used
     */
    CKCON = 0x2C;   // T1.clk=sysclk,  T0.clk=prescaled_clk=sysclk/4
                    // (bit6) T3ML=0     T3.clk=sysclk/12
                    // (bit5) T2MH=1     T2High.clk is n/a
                    // (bit4) T2ML=0     T2.clk=sysclk/12,
                    // (bit3) T1M=1      T1.clk=sysclk
                    // (bit2) T0M=1      T0.clk=sysclk
                    // (bit1) SCA1=0     Prescaled clk = sysclk/12
                    // (bit0) SCA0=0     SCA[1-0] updated by init_uart()

    TCON = 0x00;    // Begin with Tmr0 and Tmr1 turned off!
    TMOD = 0x22;    // Timer1 operates as 8-bit autoreload (mode2)
                    // Timer0 operates as 8-bit autoreload (mode2)

    TMR2CN = 0x00;  // (bit5) TF2LEN=0   T2Low ovflw interrupt disabled
                    // (bit3) T2SPLIT=0, 16-bit auto-reload timer.
                    // (bit2) TR2=1      Tmr2 enabled to run
                    // (bit0) T2XCLK=0
                    // (10E-3)*SYSCLK/12 = 10E-3*24E6/12=20416.67=20417
    TMR2RLH = 0xB0; // 65536-20417=45119 (B03Fh)
    TMR2RLL = 0x3F; // 
    TMR2H = 0x00;
    TMR2L = 0x01;
    TF2H = 0;
    TMR2CN = 0x04;  /* TR2=1(run), 16-bit mode, sysclk/12 */

    EIE2 |=  IE2_ET2;    // Tmr2 interrupt enabled
    EIP2 &= ~IE2_ET2;

#if I2C_ENABLED
    EIE2 |=  IE2_ESMB0;  // I2C interrupt enabled
#endif


    /*
     |  Setup ANALOG Devices:
     */
    ADC0STA0 = 0x00;    // ADC0 New_Data flag register0
    ADC0STA1 = 0x00;    // ADC0 New_Data flag register1
#if ADC0_BURST_MODE_EN
    ADC0CF   = 0x0E;    // CLKSAR = FCLK/(ADC0SC+1) = FCLK/2;
                        // AD0RPT[1-0]=11  for 16 conversions performed and accumulated
    ADC0CN   = 0xC1;    // AD0CM[b1-0]= 01 for ADC0 conversion initiated by Timer3 overflow
                        // AD0RBUFEN(b2)=0 for ADC0 SAR buffer disabled
                        // AD0WINT(b3) = 0 for ADC0 window interrupt not active
                        // BURSTEN(b6) = 1 for ADC0 burst mode enabled
                        // AD0EN(b7)   = 1 for ADC0 enabled and ready for data conversions
    ADC0TK   = 0xFD;    // AD0PWR(b7-4)= 1111 => TSTARTUP_TIME = (AD0PWR+1)*200nsec = 3.2usec
                        // AD0TM(b3-2) = 11 for ADC0 configured to dual-tracking mode
                        // AD0TK(b1-0) = 01 for post-tracking time = 4 SAR clk cycles + 2 Fclk cycles
                        //                  NOTE: conversion time = 13 SAR clk cycles + 2 Fclk cycles
    TMR3CN = 0x04;      // (bit5) TF3LEN=0   T3Low ovflw int. disabled
                        // (bit3) T3SPLIT=0, One 16-bit auto-reload timer.
                        // (bit2) TR3=1      Tmr3 enabled to run
                        // (bit0) T3XCLK=0
    TMR3RLH = 0xF6;     // 2552 counts takes 10msec (=2552/(3062500/12))
    TMR3RLL = 0x08;     // 65536-2552=62984 = 0xF608
#else
    ADC0CF   = 0xF8;    // CLKSAR = FCLK/(ADC0SC+1) = FCLK/32;   Only 1 conversion is performed
    ADC0CN   = 0x80;    // AD0CM[1-0] = 00 for ADC0 conversion initiated by ADC0BUSY=1
                        // AD0RBUFEN(b2)=0 for ADC0 SAR buffer disabled
                        // AD0WINT(b3) = 0 for ADC0 window interrupt not active
                        // BURSTEN(b6) = 0 for ADC0 burst mode disabled
                        // AD0EN(b7)   = 1 for ADC0 enabled and ready for data conversions
    ADC0TK   = 0x06;    // AD0TM(b3-2) = 01 for ADC0 configured to post-tracking mode
                        // AD0TK(b1-0) = 10 for 8 clks track time
#endif
    ADC0MX   = 0x00;    // Select MUX ch0 (P1.0)
                        // Channels to be measured are:
                        //  ADCOMX = 0x00 for +24VSEN
                        //  ADCOMX = 0x01 for ISUP (FET drain current)
                        //  ADCOMX = 0x08 for VSENSE
                        //  ADCOMX = 0x0E for REF_DAC
                        //  ADCOMX = 0x0F for TEMPERATURE_SENSOR
                        //
    REF0CN   = 0x07;    // Enable Temperature Sensor and Analog Bias Generation of 1.20V
                        // Enable 1.20V reference voltage buffer for VREF pin 6 of SI8250


    init_uart();     /* setup UART for 19200 baud debug terminal */
    TB80=0;         /* TB80=1 for UART0 & TIMER0 IRQ's sent to BOOT ISR's */
                    /* TB80=0 for UART0 & TIMER0 interrupts serviced by application*/

    while ((VDM0CN & 0x40)==0) {}  // Wait for VDD monitor to stabilize and for VDD_voltage > VDD_threshold */
    RSTSRC = 0x02;   /* Enable VDD monitor RESET source (Must execute after VDD monitor is enabled) */
    EA = 1;          /* from now on, interrupts enabled */

    cfg_init();      /* Init CONFIG[] array from flash */

#if I2C_ENABLED
    i2c_init();      /* init I2C handler */
#endif
}


/*
|---------------------------------------------------------------------
|   UPDATE_SI8250_STATUS()  -  update status for I2C link
|
|   This routine is called periodically from the main loop (every
|   50msec) and will place the current status in the I2C buffer
|   which can be read by the I2C master
|
|   The values are stored:
|   Byte 0:  Charger Status
|        bit 0-3: [0x0F]  Pwr_State
|        bit 4: [0x10]  ON/OFF
|                       0=Charger power is OFF
|                       1=Charger power is ON
|        remaining bits are Spare
|   Byte 1:  Isup  - charger supply current (x5ma) 
|   Byte 2:  ctemp - core temperature (DegC)
|   Byte 3-7: 0's
|
|---------------------------------------------------------------------
*/
void update_si8250_status(void)
{
    BYTE btemp;
    btemp = pwr_state & 0x0F;
    if (DPWM_EN)
        btemp |= 0x10;
    i2c_si8250_stat[SI_STAT_2] = btemp;

    // Report Charger Supply Current
    if(mon_i_sup > (255*5))
        i2c_si8250_stat[SI_ISUP_3] = 255;  // saturate at 5x255 = 1275mA
    else
        i2c_si8250_stat[SI_ISUP_3] = mon_i_sup / 5;  // x5ma

    // report Core Temperature
    if(ctemp_degc > 255)
        i2c_si8250_stat[SI_CTEMP_4] = 255;
    else if(ctemp_degc < 0)
        i2c_si8250_stat[SI_CTEMP_4] = 0;
    else
        i2c_si8250_stat[SI_CTEMP_4] = ctemp_degc;   // 0-255 DegC

        
    // rest are spare 
    i2c_si8250_stat[SI_STAT_5] = 0x00;
    i2c_si8250_stat[SI_STAT_6] = 0x00;
    i2c_si8250_stat[SI_STAT_7] = 0x00;
}




/*
|-------------------------------------------------------------------------
|  TIMER2_ISR()  -  Timer 2 interrupt service routine
|
|  This ISR is executed every 10.0msec.
|-------------------------------------------------------------------------
*/
void Timer2_ISR (void) interrupt 20 using 2
{
    static BYTE         sec_scaler;
//  WORD                adc_val;


    TF2H = 0;  // Clear Tmr2 overflow flag (TMR2CN.7)
    P0_6 = 1;

    if (main_timer)
        main_timer--;

    timer++;   /* global tick timer */

    tx_timer++;
    if(tx_timer >= (BYTE)config[CFG_TX_TIM]){
        tx_pkt_flag = 1;  /* time to send TX packet */
        tx_timer = 0;
    }

    /* increment 1/4 second timer */
    sec_scaler++;
    if(sec_scaler >= 25){  /* every 250msec */
        sec_scaler = 0;
        blink_flag = 1;
    }

    // Decrement Power State Timer until zero is reached 
    if(pwr_timer < 0xFFFF)
        pwr_timer++;

    P0_6 = 0;
}



/*
|-------------------------------------------------------------------------
|   SHOW_VERS()  - print program version string on debug port
|--------------------------------------------------------------------------
*/
void show_vers(void)
{
    /* Show version string in format of
     |   "Version Name, 1.23 3/15/02 - Mar 15 08:19:50 2002"
     |   where Version Name and version #'s are defined
     |   in project.h file.
     */
    printf("\n%s, V%bd.%02bd - %bd/%02bd/%02bd",
        Version_Name,
        Version_Major,
        Version_Minor,
        Version_Month,
        Version_Day,
        Version_Year);
    printf(" (%s %s)",
        __TIME__,
        __DATE__);
}

/*
|-----------------------------------------------
|   SHOW_SERNO()  -  show unit serial number
|-----------------------------------------------
*/
void show_serno(void)
{
    printf("\nUnit Serial Number: %u", config[CFG_SERNO]);
}

/*
|---------------------------------------
|   DELAY() -  delay 10msec x N
|---------------------------------------
*/
void delay(int dly)
{
    int t1, t2;
    EA = 0;
    t1 = timer;
    EA = 1;
    do {
        EA = 0;
        t2 = timer;
        EA = 1;
    }
    while(t2 - t1 < dly);
}




/*
|--------------------------------------------------------------------------------------------
|  update_dpwm_reg()  -  calc and update DPWM registers based on configuration values
|
|  Update DPWM registers
|--------------------------------------------------------------------------------------------
*/
void update_dpwm_reg(WORD new_pwm_period)
{
#define USE_CONFIG_FOR_DPWM     1
#define USE_PRD_DIV_2_MARKERS   1

    //
    // FREQUENCY RANGE REQUIRED: 100kHz - 250kHz
    // =========================================
    //      PLL generates 8*HIGH_FREQ_INT_OSC clock = 8*24.5 = 196MHz (49MHz & 24.5MHz also available)
    //      100kHz requires 490ticks at 20.4ns/tick  (or  2000t @ 5ns/t    or   244t @41ns/t)
    //      250kHz requires 196ticks at 20.4ns/tick  (or   800t @ 5ns/t    or    98t @41ns/t)
    //
    //      Best value for adjusting range of DPWM switching frequency (b/n 100kHz & 250kHz) is 20.4ns.
    //      DPWM clock is generated by PLL (Phase Lock Loop)
    //      PLLCN.7 = 1             to operate PLL
    //      PLLCN.6 = 1             to enable PLL
    //      PLLCN.5 = (read-only)   PLL lock status to enable PLL
    //      PLLCN.4-3 = 01          to select 49MHz (resolution is 20.4ns) clock for DPWM
    //      PLLCN.2 = (don't care)  1 = 5MHz ADC1 clock,     0 = 10MHz ADC1 clock
    //      PLLCN.1 = 0             reserved
    //      PLLCN.0 = 0             to select internal high-freq osc for PLL clock multiplier
    //  reg PLLCN   = 0xC8
    //
    //      SWCYC[8-0] = 499max     for 100kHz DPWM switching frequency
    //      SWCYC[8-0] = 199min     for 250kHz DPWM switching frequency
    //      PH[6-1]POL = 000000b    for PH[1-6] logic low outputs at beginning of switching cycle
    //  reg SW_CYC     = ssssssssB  for 1/((S+1)*20.4ns) DPWM switching frequency
    //  reg PH_POL     = s0000000B
    //  reg ENABX_OUT  = 00000000B  for PH[1-6] outputs forced low if supply shutdown by Enable ctrl input
    //  reg OCP_OUT    = 00000000B  for PH[1-6] outputs forced low if supply shutdown by overcurrent pr. fault
    //  reg SWBP_OUT   = 00000000B  for PH[1-6] outputs forced low if supply shutdown by firmware
    //  reg SWBP_OUTEN = 00000011B  for PH[1-2] outputs forced to state specified by SWBP_OUT
    //
    //
    // SQUARE WAVE REQUIRED:
    // =====================
    //      Leading (rising) edge happens at beginning of DPWM switch cycle (tick #0)
    //      PHnL[8-0]       = 0     for tick #0
    //      PHnL_SEL[2-0]   = 111b  for absolute value of PHnL
    //      PHnL_EDGE       = x     don't care because of PHnL absolute value
    //      PHnL_PH[2-0]    = xxx   don't care because of PHnL absolute value
    //  reg PHn_CNTL0       = 70h
    //  reg PHn_CNTL1       = 00h
    //
    //      Trailing (falling) edge happens at tick# (SW_CYC+1)*(DUTY_CYCLE/100) in DPWM switch cycle
    //      PHnT[8-0]       = 40    for tick #40 if SW_CYC=199 and DUTY_CYCLE=20%
    //      PHnT_SEL[2-0]   = 100b  for relative value of PHnT to another timing edge
    //      PHnT_EDGE       = 0     for relative value of PHnT referenced to a leading edge
    //      PHnT_PH[2-0]    = nnn   trailing edge timing relative to PHn
    //  reg PHn_CNTL2       = 4Nh   where N = phase number (1,2,3,4,5 or 6)
    //  reg PHn_CNTL3       = 28h   for tick#40
    //
    //
    // DPWM'S INITIALIZATION:
    // ======================
    //      Setup DPWM's switching frequency (configurable using config[DPWM_SWITCH_PERIOD])
    //      Setup DPWM's square wave phases  (configurable using config[DPWM_SQ_WAVE_DUTY_C])
    //      Setup DPWM configuration
    //      DPWMCN.7 = 1 (DPWM_EN)  to enable DPWM
    //      DPWMCN.6 = 0 (SYNC_EN)  to disable Sync Input Function
    //      DPWMCN.5 = 0 (HWBP_EN)  to disable Hardware DPWM Bypass
    //      DPWMCN.4 = 0 (EMGY_EN)  to disable Emergency Shutdown Mode
    //      DPWMCN.3 = 0 (SWBP)     to disable Software DPWM Bypass
    //      DPWMCN.2 = 1 (DPWMAI)   to enable auto-increment addressing
    //      DPWMCN.1 = 0 (DPWM_IN)  to select filter output for U(n) (high speed h/w modulates DPWM)
    //      DPWMCN.0 = 0 (EOF_INT)  software must clear this end-of-frame interrupt status bit.
    //  reg DPWMCN   = 0x84
    //
    //
    // DPWM'S REMAINING REGISTERS:
    // ===========================
    //  reg DPWMTLLTn       = 00h(rst)  trim/limit low limit control register N   (where N = 0,1,2,3)
    //  reg DPWMTLGTn       = 11h(rst)  trim/limit high limit control register N  (where N = 0,1,2,3)
    //  reg DPWMTLCDn       = 00h(rst)  trim & limit correction data register N   (where N = 0,1,2,3)
    //  reg DPWMULOCK       = 00h(rst)  symmetry lock control register
    //  reg DPWMOUT                     DPWM output register (read-only)
    //
    //



    //
    // Parameters                             Default   Notes
    // ======================================|=======|=========================
    // SW_CYC + 1 = cfg[PERIOD]                 211    232kHz DPWM switching freq. (=1/211*20.4ns)
    //              cfg[DUTY]                    30%
    //              cfg[DBAND]                    2    Deadband width [units of 20.4nsec]
    //
    // PH1POL = 0 = PH_POL.0                           Initial PH1 polarity = low => rising leading edge
    // PH1L   = cfg[DBAND]                    (  =2)   abs value for PH1 leading edge, deadband=40.8ns
    // PH1L_SEL  = 111b,                               absolute timing for PH1 leading edge
    // PH1T   = cfg[PERIOD]*cfg[DUTY]/200     ( =32)   value for falling trailing edge
    // PH1T  < (cfg[PERIOD]/2 - cfg[DBAND])    ****    Boundary check to preserve dead-band regions
    // PH1T_SEL  = 100b,                               relative to another timing edge
    // PH1T_EDGE = 0                                   referenced to leading edge
    // PH1T_PH   = 001b                                falling trailing edge relative to PH1
    //
    // PH2POL = 0 = PH_POL.1                           Initial PH2 polarity = low => rising leading edge
    // PH2L   = cfg[PERIOD]/2 + cfg[DBAND]    (=108)   abs value for PH2 leading edge, midpoint+deadband
    // PH2L_SEL  = 111b,                               absolute timing for PH2 leading edge
    // PH2T   = cfg[PERIOD]*cfg[DUTY]/200     ( =32)   value for falling trailing edge
    // PH2T  < (cfg[PERIOD]/2 - cfg[DBAND])    ****    Boundary check to preserve dead-band regions
    // PH2T_SEL  = 100b,                               relative to another timing edge
    // PH2T_EDGE = 0                                   referenced to leading edge
    // PH2T_PH   = 010b                                falling trailing edge relative to PH2
    //
    // Arithmetic:
    //  n/100 = 10.24n/1024 ~= 10.25n/1024 = (10*n + n/4)/1024 = (10*n + n>>2)>>10
    //
#if USE_CONFIG_FOR_DPWM

#if USE_PRD_DIV_2_MARKERS
#else
    WORD limit;
#endif

    int  temp;
    static BYTE dpwm_clk_resolution = -1;  /* Force update for the first time */


    P0_7 = 1;      // Test BLIP
    if (dpwm_clk_resolution != config[CFG_DP_CLK_RES]) {
        switch (config[CFG_DP_CLK_RES]) {
            default:
            case 1:     PLLCN = 0xC8; break;    /* DPWM clock period = 20.4nsec */
            case 0:     PLLCN = 0xC0; break;    /* DPWM clock period =  5.1nsec */
            case 2:     PLLCN = 0xD0; break;    /* DPWM clock period = 40.8nsec */
        }
        while (!(PLLCN & 0x20)) {}  // Wait for PLL frequency to be locked
        dpwm_clk_resolution  = config[CFG_DP_CLK_RES];
    }


    // Setup commanded PWM period
    sw_cyc = new_pwm_period - 1;
    if (sw_cyc > 511)
        sw_cyc = 511;
    dpwm_sw_cyc = (BYTE) (0x00FF & sw_cyc);
    dpwm_ph_pol = 0x00;  // PH6_POL=PH5_POL=PH4_POL=PH3_POL=PH2_POL=PH1_POL=0
    if (sw_cyc > 255)
        dpwm_ph_pol |= 0x80; // SW_CYC.8 = PH_POL.7 = 1,

    //
    // Phase1 Update
    //
#if USE_PRD_DIV_2_MARKERS
    ph1L = 0;
#else
    ph1L = 0x00FF & config[CFG_DP_DEADBAND];  // Deadband is <= 255 ticks
#endif
    dpwm_ph1_cntl[1] = (BYTE) (0x00FF & ph1L);
    dpwm_ph1_cntl[0] = 0x70;    // b[6-4]=111(absolute timing),  b[3-0]=XXXX  ???  000 or 001 ???
    if (ph1L > 255)
        dpwm_ph1_cntl[0] |= 0x80;

    // ph1T = cfg[PERIOD]*cfg[DUTY]/200  Use formula: n/200 = (10*n + n>>2)>>11;
    result_UL = (long)new_pwm_period;
    result_UL *= config[CFG_DP_DUTY_CYC];
    temp_UL  = result_UL >> 2;
    temp_UL += result_UL * 10;
    temp_UL  = temp_UL >> 11;
#if USE_PRD_DIV_2_MARKERS
    // Enforce deadband region if on-time section in the semi-period overlaps the deadband section.
    temp = (new_pwm_period >> 1) - (int)temp_UL;
    if (config[CFG_DP_DEADBAND] > temp)
        temp_UL = (new_pwm_period >> 1) - config[CFG_DP_DEADBAND];
    ph1T = (WORD) temp_UL;
#else
    ph1T = (WORD) temp_UL;
    limit = (new_pwm_period >> 1) - config[CFG_DP_DEADBAND];
    if (ph1T > limit)   // Enforce dead-band region
        ph1T = limit;
#endif
    dpwm_ph1_cntl[3] = (BYTE) (0x00FF & ph1T);
    dpwm_ph1_cntl[2] = 0x41;  //b[6-4]=100(relative -> edge), b3=0(leading edge ref), b[2-0]=001(ph1)
    if (ph1T > 255)
        dpwm_ph1_cntl[2] |= 0x80;

    //
    // Phase2 Update
    //
#if USE_PRD_DIV_2_MARKERS
    ph2L = new_pwm_period >> 1;
#else
    ph2L = new_pwm_period >> 1;
    ph2L = ph2L + (0x00FF & config[CFG_DP_DEADBAND]);  // Deadband is <= 255 ticks
#endif
    dpwm_ph2_cntl[1] = (BYTE) (0x00FF & ph2L);
    dpwm_ph2_cntl[0] = 0x70;    // b[6-4]=111(absolute timing),  b[3-0]=XXXX  ???  000 or 001 ???
    if (ph2L > 255)
        dpwm_ph2_cntl[0] |= 0x80;

    ph2T = ph1T;
    dpwm_ph2_cntl[3] = (BYTE) (0x00FF & ph2T);
    dpwm_ph2_cntl[2] = 0x42;  //b[6-4]=100(relative -> edge), b3=0(leading edge ref), b[2-0]=010(ph2)
    if (ph2T > 255)
        dpwm_ph2_cntl[2] |= 0x80;

    //
    // Phase3 Update (Phase3 is a reference used for debugging)
    //
    ph3L = 0;
    dpwm_ph3_cntl[1] = (BYTE) (0x00FF & ph3L);
    dpwm_ph3_cntl[0] = 0x70;    // b[6-4]=111(absolute timing),  b[3-0]=XXXX  ???  000 or 001 ???
    if (ph3L > 255)
        dpwm_ph3_cntl[0] |= 0x80;

    ph3T = (WORD) (temp_UL >> 1);  if(ph3T < 4) ph3T=4;
    dpwm_ph3_cntl[3] = (BYTE) (0x00FF & ph3T);
    dpwm_ph3_cntl[2] = 0x43;  //b[6-4]=100(relative -> edge), b3=0(leading edge ref), b[2-0]=011(ph3)
    if (ph3T > 255)
        dpwm_ph3_cntl[2] |= 0x80;

    temp_B = DPWMCN;       // save Enable ON/OFF
    DPWMCN     = 0x04;     // DPWM OFF, AutoInc ON
    DPWMADDR   = 0x01;
    DPWMDATA   = dpwm_sw_cyc;
    DPWMDATA   = dpwm_ph_pol;
    DPWMDATA   = 0x00;  // ENABX_OUT  = 0x00;
    DPWMDATA   = 0x00;  // OCP_OUT    = 0x00;
    DPWMDATA   = 0x00;  // SWBP_OUT   = 0x00;
    DPWMDATA   = 0x07;  // SWBP_OUTEN = 0x07;
    DPWMDATA   = dpwm_ph1_cntl[0];
    DPWMDATA   = dpwm_ph1_cntl[1];
    DPWMDATA   = dpwm_ph1_cntl[2];
    DPWMDATA   = dpwm_ph1_cntl[3];
    DPWMDATA   = dpwm_ph2_cntl[0];
    DPWMDATA   = dpwm_ph2_cntl[1];
    DPWMDATA   = dpwm_ph2_cntl[2];
    DPWMDATA   = dpwm_ph2_cntl[3];
    DPWMDATA   = dpwm_ph3_cntl[0];
    DPWMDATA   = dpwm_ph3_cntl[1];
    DPWMDATA   = dpwm_ph3_cntl[2];
    DPWMDATA   = dpwm_ph3_cntl[3];

    DPWMCN = (temp_B & 0x80) | 0x04;   //restore ENABLE on/off

#else    // hardcoded DPWM values

    PLLCN      = 0xC8;
    while (!(PLLCN & 0x20)) {}  // Wait for PLL frequency to be locked

    DPWMCN     = 0x04;

    DPWMADDR   = 0x01;
    DPWMDATA   = 0xD3;  // SW_CYC=0xD3; for 232kHz DPWM switching freq. 1/(SW_CYC*20.4ns) = DPWM_SW_FREQ
    DPWMDATA   = 0x00;  // PH_POL=0x00;

    DPWMDATA   = 0x00;  // ENABX_OUT  = 0x00;
    DPWMDATA   = 0x00;  // OCP_OUT    = 0x00;
    DPWMDATA   = 0x00;  // SWBP_OUT   = 0x00;
    DPWMDATA   = 0x03;  // SWBP_OUTEN = 0x03;

    DPWMDATA   = 0x70;  // PH1_CNTL0   = 70h;
    DPWMDATA   = 0x02;  // PH1_CNTL1   = 02h;
    DPWMDATA   = 0x41;  // PH1_CNTL2   = 41h;
    DPWMDATA   = 0x20;  // PH1_CNTL3   = 20h;   for tick#32

    DPWMDATA   = 0x70;  // PH2_CNTL0   = 70h;
    DPWMDATA   = 0x6C;  // PH2_CNTL1   = 6Ch;
    DPWMDATA   = 0x42;  // PH2_CNTL2   = 42h;
    DPWMDATA   = 0x20;  // PH2_CNTL3   = 20h;   for tick#32

    DPWMDATA   = 0x70;  // PH3_CNTL0   = 70h;
    DPWMDATA   = 0x00;  // PH3_CNTL1   = 00h;
    DPWMDATA   = 0x43;  // PH3_CNTL2   = 43h;
    DPWMDATA   = 0x04;  // PH3_CNTL3   = 04h;   for tick#04

#endif
    P0_7 = 0;   // Test BLIP
}


/*
|-----------------------------------------------------------------------
|   ADC0_CONVERT()  -  initiate an ADC conversion and return result
|
|   This routine will initiate a conversion using ADC0, then
|   wait for and return the 12-bit result.
|
|   These channels are available:
|     0 = +24VDC sense
|     1 = ISUP (FET drain current)
|     2 = Core Temperature
|     3 = not used
|     4 = not used
|     5 = not used
|     6 = not used
|     7 = not used
|     8 = VSENSE  (Primary Current)
|    14 = REF_DAC
|    15 = TEMPERATURE_SENSOR (on chip)
|
|   Result is returned as 12-bit unsigned value, right justified
|
|--------------------------------------------------------------------
*/
WORD  adc0_convert(BYTE sel)
{
    WORD  tick;

    ADC0MX   = 0x0F & sel;    /* select MUX channel */
    AD0INT = 0;
    AD0BUSY = 1;    /* start conversion */
    tick = 0x8000;
    while(!AD0INT){
        tick--;         // Is countdown too fast for conversion time ????
        if(tick == 0){
            adc0_fault = 1;  /* global flag to show fault */
            return(0xFFFF);
        }
    };
    adc0_fault = 0;
    return(0x0FFF & ADC0);   /* return 12-bit value */
}


void calibrate_filter_lmv321(void)
{
    if (config[CFG_CLB_FILT_ADC_H] != config[CFG_CLB_FILT_ADC_L]) {

        temp_F = (float)(config[CFG_CLB_LOAD_I_RMS_H] - config[CFG_CLB_LOAD_I_RMS_L]);
        temp_I = config[CFG_CLB_FILT_ADC_H] - config[CFG_CLB_FILT_ADC_L];
        temp_F = temp_F / temp_I;
        temp_F = temp_F * 1024;
        filter_1024M = (long) temp_F;

        temp_L1 = (long)config[CFG_CLB_LOAD_I_RMS_L] * (long)config[CFG_CLB_FILT_ADC_H];
        temp_L2 = (long)config[CFG_CLB_LOAD_I_RMS_H] * (long)config[CFG_CLB_FILT_ADC_L];
        temp_F = (float) (temp_L1 - temp_L2);
        temp_F = temp_F / temp_I;
        temp_F = temp_F * 1024;
        filter_1024C = (long) temp_F;
    }
}


/*
|-------------------------------------------------------------
|   ADC_UPDATE()  -  read & convert ADC values
|
|   Read ADC for selected channel and update values according.
|
|   Pass ADC Channel Number:
|      0 [0x00] = Update Supply Voltage Measurement
|      1 [0x01] = Update Supply Current Measurement
|      2 [0x02] = Update Core Temperature Measurement
|      8 [0x08] = Update Primary Current Measurement (not used)
|     15 [0x0F] = Update Temperature Measurement
|
|   Scale factors are derived such that:
|     value = (adc * scaler) / 4096
|       NOTE: units of value is  0.01volts
|             scaler = 1.20v * 100
|
|   24V monitor:
|           24V_Sen = 24V_value * 2/(2+37.4)
|           24V_Sen = (adc/4096) * Vref = (adc/4096) * 1.2
|        => 24V_value = (adc/4096) * 1.2 * (2+37.4)/2
|        =>    scaler = 100 * 1.20v * 39.4/2 = 2364
|
|   Supply Current monitor[mA]:
|           I_Sup_Voltage = 50 * (Vrs_pos - Vrs_neg) = 50 * Rsense * I_Sup_value
|           I_Sup_Voltage = 0.2088 * I_Sup_Sen  -  0.0418
|           I_Sup_Sen = (adc/4096) * Vref = (adc/4096) * 1.2
|        => 50 * 0.01 * I_Sup_value = 0.2088 * ((adc/4096) * 1.2)  -  0.0418
|           I_Sup_value = (0.2088*1.2/0.5)*(adc/4096) - 0.0418/0.5
|        =>    scaler = 1000 * 1.20v * 0.2088 / (50*0.01) = 501mA
|        =>    offset = 1000 * 0.0418v/(50*0.01) = 84mA
|
|   Transformer Core Temperature [DegC]:
|           A lookup table is used to convert from ADC to DegC.
|           The most significant 8-bits of 12-bit result is used as 
|             an index into the table.
|
|
|   Ch 15:  Board Temperature
|           scaling is TBD.....
|
|  General Filtering Routines follow form of...
|
|    itemp = adc0_val[ADC0_XPOT] = adc0_convert(ADC0_XPOT);
|    x_pot_acc += itemp;
|    x_pot = x_pot_acc >> (BYTE)config[CFG_POT_FLT];
|    x_pot_acc -= x_pot;
|
| Be sure at startup you pre-load the filter:
|
|    * pre-load pot filters *
|    x_pot = adc0_val[ADC0_XPOT] = adc0_convert(ADC0_XPOT);
|    x_pot_acc = x_pot << (BYTE)config[CFG_POT_FLT];
|
|-------------------------------------------------------------
*/
void adc_update(BYTE ch)
{
    switch (ch) {
        case ADC0_24VSEN: // CH 0
            //
            // use ADC0's ch0 to measure 24V supply = mon_24 [units of 0.01volts]
            //
            temp_I = adc0_val[ADC0_24VSEN] = adc0_convert(ADC0_24VSEN);
            temp_I = temp_I - config[CFG_ADC0_OFFSET_P10];
            adc0_p10_acc += temp_I;
            adc0_p10 = adc0_p10_acc >> (BYTE)config[CFG_ADC0_FILTER_P10];
            adc0_p10_acc -= adc0_p10;
            temp_L1 = (long)adc0_p10;
            temp_L1 *= config[CFG_ADC0_SCALER_P10];
            temp_L1 = temp_L1 >> 12;
            if(temp_L1 < 0)
                mon_24 = 0;
            else
                mon_24 = (int)temp_L1;
            break;

        case ADC0_ISUP:  // Ch 1
            //
            // use ADC0's ch1 to measure Supply Current [units of milliAmps]
            //
            temp_I = adc0_val[ADC0_ISUP] = adc0_convert(ADC0_ISUP);
            adc0_p11_acc += temp_I;
            adc0_p11 = adc0_p11_acc >> (BYTE)config[CFG_ADC0_FILTER_P11];
            adc0_p11_acc -= adc0_p11;
            temp_L1 = (long)adc0_p11  *  filter_1024M;
            temp_L1 = temp_L1 + filter_1024C;
            temp_I = (int) (temp_L1 >> 10);   // Divide by 1024
            if(temp_I < 0)
                mon_i_sup = 0;
            else
                mon_i_sup = temp_I;
            break;

        case ADC0_CTEMP: // CH 2
            //
            // use ADC0's ch2 to measure Core Temperature
            //
            temp_I = adc0_val[ADC0_CTEMP] = adc0_convert(ADC0_CTEMP);
            adc0_p12_acc += temp_I;
            adc0_p12 = adc0_p12_acc >> (BYTE)config[CFG_ADC0_FILTER_P12];
            adc0_p12_acc -= adc0_p12;
            ctemp_degc = (int)adc2degc[adc0_p12>>4];
            break;


        case ADC0_BTEMP:  // CH F: Temperature Sensor
            //
            //
            //
            temp_I = adc0_val[ADC0_BTEMP]  = adc0_convert(ADC0_BTEMP);
            adc0_btemp_acc += temp_I;
            adc0_btemp = adc0_btemp_acc >> (BYTE)config[CFG_TEMP_FILTER];
            adc0_btemp_acc -= adc0_btemp;
            btemp_degc = adc2temp(adc0_btemp);
            break;
    }

}



/*
|------------------------------------------------------------
|   ADC2DEGC()  -  scale ADC0 temp sensor to Deg C units
|
|   ADC0 channel 15 returns a die temperature sensor reading.
|   This routine will scale that ADC value to Deg C units
|   using an approximation of the formula given in the
|   data sheet:
|        Vtemp (mv) = (1.353mV/DegC * TempC) + 488mV
|
|   With Vref = 1.20V and full scale ADC = 4095
|
|   The approximation is ( < 1% err):
|        DegC = (ADC - 1665) * 887 / 4095
|
|   Usable range is approximately -50DegC to +100DegC
|
|   *** Note these gain/offset terms don't seem to be correct.
|       At 25Deg C, then ADC = 1665 which is 0 Deg C
|       Therefore we fudge the offset to compensate (hoping
|       that the gain is correct).
|------------------------------------------------------------
*/
int adc2temp(WORD adc)
{
    #define  BTEMP_SCALE   887L   // must be LONG mult
//    #define  BTEMP_OFFS   1665
    #define  BTEMP_OFFS   1550

    /* convert to Deg C */
    return( ( ((int)adc - BTEMP_OFFS) * BTEMP_SCALE ) >> 12);
}

/*
|-------------------------------------------------------------------------
|   SHOW_DEBUG_DATA() - show Debug data values
|
|  Note: Assuming buffered serial port, this routine requires
|  approximately 5msec to execute (includes mtr data).
|--------------------------------------------------------------------------
*/
void show_debug_data(void)
{
    printf("\n*** Debug Data ***");
    printf("\nTimer:%5u  P0:%02bX  P1:%02bX ", timer, P0, P1);

    printf("\nADC0: 0=%4u  1=%4u  2=%4u  F=%4u ", adc0_val[ADC0_24VSEN],   adc0_val[ADC0_ISUP],
                                 adc0_val[ADC0_CTEMP], adc0_val[ADC0_BTEMP]);
    printf("\nFILT: 0=%4u  1=%4u  2=%4u  F=%4u ", adc0_p10, adc0_p11, adc0_p12, adc0_btemp);
    printf("\nMON: 24v=%2u.%02u", mon_24/100, mon_24%100);
    printf("  Isup=%3umA  ", mon_i_sup);
    // printf("  Idrv=%3dmA", mon_i_drv);
    printf("  Ctemp=%2dDegC", ctemp_degc);
    printf("  Btemp=%2dDegC    ", btemp_degc);
    printf("\nCAL: Filt:M=%ld,C=%ld  Pwm:dc=%d%%   ", filter_1024M, filter_1024C, config[CFG_DP_DUTY_CYC]);
    printf("\nSW_CYC=%d  DPWM_sw_cyc=%02bXh ph_pol=%02bXh", sw_cyc, dpwm_sw_cyc, dpwm_ph_pol);

    shw_pwr_state();
    printf("  pwr_timer:%u  pwr_chk_1:%u  pwr_chk_2:%u  ", pwr_timer, pwr_chk_1, pwr_chk_2);
    printf("\nI2C_Stat: 0:%02bX 1:%02bX 2:%02bX 3:%02bX",
                        i2c_si8250_stat[0], i2c_si8250_stat[1], i2c_si8250_stat[2], i2c_si8250_stat[3]);
    printf(" 4:%02bX 5:%02bX 6:%02bX 7:%02bX",
                        i2c_si8250_stat[4], i2c_si8250_stat[5], i2c_si8250_stat[6], i2c_si8250_stat[7]);

    printf("\nDPWM PH1cntl[0-3]:  %02bXh  %02bXh  %02bXh  %02bXh",
                dpwm_ph1_cntl[0], dpwm_ph1_cntl[1], dpwm_ph1_cntl[2], dpwm_ph1_cntl[3]);
    printf("  PH1L=%d PH1T=%d", ph1L, ph1T);
    printf("\nDPWM PH2cntl[0-3]:  %02bXh  %02bXh  %02bXh  %02bXh",
                dpwm_ph2_cntl[0], dpwm_ph2_cntl[1], dpwm_ph2_cntl[2], dpwm_ph2_cntl[3]);
    printf("  PH2L=%d PH2T=%d", ph2L, ph2T);
    printf("\nDPWM PH3cntl[0-3]:  %02bXh  %02bXh  %02bXh  %02bXh",
                dpwm_ph3_cntl[0], dpwm_ph3_cntl[1], dpwm_ph3_cntl[2], dpwm_ph3_cntl[3]);
    printf("  PH3L=%d PH3T=%d", ph3L, ph3T);
}



#if 0

/*
|--------------------------------------------------------------------
|  DELAY_CYC() - delay N x 268nsec (approx) cycles
|--------------------------------------------------------------------
*/
void delay_cyc(WORD dly)
{
    int x;
    x = dly;
    while (x)
        x--;
}

#endif




/*
|--------------------------------------------------------------------
|  PWR_STATE_UPDATE()  -   Charger Power State hanlding
|
|  This routine is called periodically from the main too to check
|  and maintain the charger power states.
|
|  Its primary task is to disable the charger if the load device
|  is removed (otherwise it will overtemp).
|
|  When the device is present and actually charging, the supply
|  current will be fairly high (> 100ma) and this is OK.   We call
|  this the high power state.
|
|  When the device is present, but not charging, the supply current
|  is fairly low (< 100mA).   As long as the device is present 
|  inductance of the primary+secondary is high enough that the 
|  primary current will be low enough to not cause temperature 
|  problems.
|
|  However if the device is removed, then the core inductance
|  drops and the primary current rises and causes the core to
|  run fairly hot (50 DegC).    Therefore it is desirable to turn
|  off the power when the device is removed.
|
|  We can detect the absense of the device by measuring the supply
|  current at the normal PWM frequency and also at a lower test
|  frequency.   When the device is present there is only a small
|  increase in supply current.  However if the device is absent,
|  there is a markedly larger change in supply current (due to the
|  loss of inductance).
|
|
|--------------------------------------------------------------------
*/
void pwr_state_update(void)
{

    // Do State Specific Logic
    switch(pwr_state){
        case  PWR_INIT_ST_0:
            // one time only INIT
            if((BYTE)config[CFG_AUTO_ENB] == 1)
                pwr_enb = 1;
            else   // also includes case of 0xFFFF before config[] is loaded...
                pwr_enb = 0;
            // first time DPWM init
            DPWMCN     = 0x04;   //  DPWMEN = OFF, AutoInc = ON
            update_dpwm_reg(config[CFG_DP_PERIOD]);  // init for normal PWM freq

            set_pwr_state(PWR_OFF_ST_1);
            break;
 
        case  PWR_OFF_ST_1:
            //------------------------------------------------------------------
            // OFF State 
            //  every 1.0 sec turn ON to check for device
            //  If no device then turn OFF again
            //  Else If device detected, then goto LOW power state
            //------------------------------------------------------------------

            // Check for Overtemp
            if(ctemp_degc >= config[CFG_MAX_CTEMP]){
                set_pwr_state(PWR_OVRTEMP_ST_4);
            }

            // if supply current > Fault Limit - goto Fault State
            else if(mon_i_sup > config[CFG_OVRCUR_LMT]){
                set_pwr_state(PWR_OVRCUR_ST_5);
            }

            else if(pwr_substate == 0){   // IDLE
                //  every 1.0 second turn ON and check for device present
                if(pwr_enb && (pwr_timer > config[CFG_PCHK_TIME])){
                    dpwm_enb(1);
                    pwr_timer = 0;
                    pwr_substate = 1;
                }
                
            }
            else if(pwr_substate == 1){  // normal freq PWR_CHK
                // wait for settling delay, then record power
                if(pwr_timer > config[CFG_PCHK_DLY]){
                    pwr_chk_1 = mon_i_sup;  // save supply current
                    // if supply current > 100mA - goto High Power State
                    if(mon_i_sup > config[CFG_PCHK_THRES]){
                       set_pwr_state(PWR_LOW_ST_2);
                    }
                    else {  // 
                        update_dpwm_reg(config[CFG_PCHK_PCNT]);  // special test PWM freq.
                        pwr_substate = 2;
                        pwr_timer = 0;
                    }
                }
            }
            else {   // (substate == 3)  // test freq
                // wait setting delay then check power
                if(pwr_timer > config[CFG_PCHK_DLY]){
                    pwr_chk_2 = mon_i_sup;  // save supply current
                    // If supply power has increased sharply, then
                    // assume no load device and go to OFF state for awhile
                    pwr_diff = pwr_chk_2 - pwr_chk_1;

                    if(pwr_diff > config[CFG_PCHK_LIMIT]){
                        if((BYTE)config[CFG_DB_PRT] & PRT_PWRCHK_02)  
                            shw_pwr_chk();
                        // stay in OFF state
                        dpwm_enb(0);  // return to OFF
                        update_dpwm_reg(config[CFG_DP_PERIOD]);  // return to normal PWM freq
                    }
                    else{  //  goto Low Power state
                        shw_pwr_chk();  // always show on change of state
                        update_dpwm_reg(config[CFG_DP_PERIOD]);  // init for normal PWM freq
                        set_pwr_state(PWR_LOW_ST_2);
                    }
                    pwr_substate = 0; 
                    pwr_timer = 0;
                }
            }
            break;
 
        case  PWR_LOW_ST_2:
            //------------------------------------------------------------------
            // Low Power State 
            //   If current > 100mA goto High Power State
            //   else every 30sec check for no device
            //     if no device return to OFF state
            //     
            //------------------------------------------------------------------

            // manual disable?
            if(!pwr_enb){  
                set_pwr_state(PWR_OFF_ST_1);
            }

            // Check for Overtemp
            else if(ctemp_degc >= config[CFG_MAX_CTEMP]){
                set_pwr_state(PWR_OVRTEMP_ST_4);
            }

            // if supply current > Fault Limit - goto Fault State
            else if(mon_i_sup > config[CFG_OVRCUR_LMT]){
                set_pwr_state(PWR_OVRCUR_ST_5);
            }


            // Every 30 secs - Check Power factor
            else if(pwr_substate == 0){
                if(pwr_timer > config[CFG_PCHK_TLOW]){
                    pwr_chk_1 = mon_i_sup;    // save supply current
                    update_dpwm_reg(config[CFG_PCHK_PCNT]);  // special test PWM freq.
                    pwr_timer = 0;
                    pwr_substate = 1;
                }
                // if supply current > 100mA - goto High Power State
                // (only check at normal freq)
                else if(mon_i_sup > config[CFG_PCHK_THRES]){
                    set_pwr_state(PWR_HIGH_ST_3);
                }
            }
            else {   // pwr_substate == 2
                // wait setting delay then check power
                if(pwr_timer > config[CFG_PCHK_DLY]){
                    pwr_chk_2 = mon_i_sup;  // save supply current
                    // If supply power has increased sharply, then
                    // assume no load device and go to OFF state for awhile
                    pwr_diff = pwr_chk_2 - pwr_chk_1;


                    if(pwr_diff > config[CFG_PCHK_LIMIT]){
                        shw_pwr_chk();  // always show on change of state
                        // return to OFF state
                        dpwm_enb(0);   // turn OFF again until next check
                        set_pwr_state(PWR_OFF_ST_1);
                    }
                    else {  // stay in Low Power state
                        if((BYTE)config[CFG_DB_PRT] & PRT_PWRCHK_02)  
                             shw_pwr_chk();
                    }
                               
                    update_dpwm_reg(config[CFG_DP_PERIOD]);  // return to normal PWM freq
                    pwr_substate = 0; 
                    pwr_timer = 0;
                }
            }
            break;
 
        case  PWR_HIGH_ST_3:
            //------------------------------------------------------------------
            // High Power State 
            //  stay here as long as supply current > 100mA
            //------------------------------------------------------------------

            // manual disable?
            if(!pwr_enb){  
                set_pwr_state(PWR_OFF_ST_1);
            }

            // Check for Overtemp
            else if(ctemp_degc >= config[CFG_MAX_CTEMP]){
                set_pwr_state(PWR_OVRTEMP_ST_4);
            }

            // if supply current > Fault Limit - goto Fault State
            else if(mon_i_sup > config[CFG_OVRCUR_LMT]){
                set_pwr_state(PWR_OVRCUR_ST_5);
            }

            // if supply current drops below 100mA for 10 sec - goto back to Low Power State
            else if(mon_i_sup > config[CFG_PCHK_THRES]){
                pwr_timer = 0;   
            }
            else if(pwr_timer >= 1000){  // 10.00 sec  
                set_pwr_state(PWR_LOW_ST_2);
            }
            break;
 
        case  PWR_OVRTEMP_ST_4:
            //------------------------------------------------------------------
            // Overtemp State 
            //  wait for temperature to fall below limit - 5Deg
            //  and a minimum of time has elasped.
            //------------------------------------------------------------------
            // Wait for temp to fall at least 5 DegC
            if( (ctemp_degc < (config[CFG_MAX_CTEMP]-config[CFG_OVRTEMP_DROP]))
              && (pwr_timer > config[CFG_OVRTEMP_TIME])){   // minimum off time
                set_pwr_state(PWR_OFF_ST_1);
            }
            break;

        case PWR_OVRCUR_ST_5:
            //------------------------------------------------------------------
            // Over Current State 
            //   wait for 1 minute then start over
            //------------------------------------------------------------------
            if(pwr_timer > 6000){   // 60.00 sec off time
                set_pwr_state(PWR_OFF_ST_1);
            }
            break;
         
    }
}



/*
|--------------------------------------------------------------------
|  SET_PWR_STATE()  -  change power state
|--------------------------------------------------------------------
*/
void set_pwr_state(BYTE new_pwr_state)
{

    // ensure legal state value..
    if(new_pwr_state > PWR_OVRCUR_ST_5)
        new_pwr_state = PWR_OFF_ST_1;

    // show state changes
    pwr_state = new_pwr_state;
    shw_pwr_state();
    printf("  Isup:%umA Ctemp:%dDegC", mon_i_sup, ctemp_degc);  // also show supply current 

    switch(new_pwr_state){
        case  PWR_INIT_ST_0:
            break;

        case  PWR_OFF_ST_1:
            dpwm_enb(0);   // OFF
            update_dpwm_reg(config[CFG_DP_PERIOD]);  // init for normal PWM freq
            break;
 
        case  PWR_LOW_ST_2:
            update_dpwm_reg(config[CFG_DP_PERIOD]);  // init for normal PWM freq
            dpwm_enb(1);
            break;
 
        case  PWR_HIGH_ST_3:
            update_dpwm_reg(config[CFG_DP_PERIOD]);  // init for normal PWM freq
            dpwm_enb(1);
            break;
 
        case  PWR_OVRTEMP_ST_4:
            dpwm_enb(0);  // OFF
            break;

        case  PWR_OVRCUR_ST_5:
            dpwm_enb(0);  // OFF
            break;
    }
    // all states
    pwr_timer = 0;
    pwr_substate = 0;
}


/*
|--------------------------------------------------------------------
|  DPWM_ENB() - turn charger ON/OFF
|--------------------------------------------------------------------
*/
void dpwm_enb(BYTE on)
{

    if(on){
        if (!(DPWMCN & 0x80)){
            DPWM_EN = 1;
//            printf("\nDPWM Enabled");
        }
    }
    else {
        if (DPWMCN & 0x80) {
            DPWM_EN = 0;
//            printf("\nDPWM Disabled");
        }
    }
}


/*
|--------------------------------------------------------------------
|  SHW_PWR_STATE() -  print power state
|--------------------------------------------------------------------
*/
void shw_pwr_state(void)
{
    printf("\nPwr_State: %bd-%s",
            pwr_state, pwr_nam[pwr_state]);
}

/*
|--------------------------------------------------------------------
|  SHW_PWR_ENB() - show power enable ON/OFF state
|--------------------------------------------------------------------
*/
void shw_pwr_enb(void)
{
    printf("\nPwr_Enb: %bd", (BYTE)pwr_enb);
}

/*
|--------------------------------------------------------------------
|  SHW_PWR_CHK() - show power check values
|--------------------------------------------------------------------
*/
void shw_pwr_chk(void)
{
    printf("\nPwrChk: I1:%u I2:%u delta:%d mA ", pwr_chk_1, pwr_chk_2, pwr_diff);
}

/*
|--------------------------------------------------------------------
|  ADC_FLT_INIT() -  initialize ADC fiters
|--------------------------------------------------------------------
*/
void adc_flt_init(void)
{
    //
    // Preloading ADC filters
    //
    adc0_p10        = adc0_val[ADC0_24VSEN] = adc0_convert(ADC0_24VSEN);
    adc0_p10_acc    = adc0_p10 << (BYTE)config[CFG_ADC0_FILTER_P10];
    adc0_p11        = adc0_val[ADC0_ISUP] = adc0_convert(ADC0_ISUP);
    adc0_p11_acc    = adc0_p11 << (BYTE)config[CFG_ADC0_FILTER_P11];
    adc0_p12        = adc0_val[ADC0_CTEMP] = adc0_convert(ADC0_CTEMP);
    adc0_p12_acc    = adc0_p12 << (BYTE)config[CFG_ADC0_FILTER_P12];
    adc0_btemp      = adc0_val[ADC0_BTEMP] = adc0_convert(ADC0_BTEMP);
    adc0_btemp_acc  = adc0_btemp << (BYTE)config[CFG_TEMP_FILTER];
#if 0
    // *** debug only***
    printf("\nP10:%u P11:%u P12:%u btemp:%u", 
       adc0_p10, adc0_p11, adc0_p12, adc0_btemp_acc);
#endif
}

/* end of HCP.C */

