/*
|==========================================================================
|   HCP.H   -   defines for HCP.C
|==========================================================================
*/

/*  Version numbers follow form of:  x.yy
 |      x = major version:  0..9
 |      y = minor version: 00..99
 */
#define Version_Name   "HCP Accuray HC Base "
#define Version_Major  0x01
#define Version_Minor  0x03   /* Ver 1.03 */
#define Version_Year     6    /* base year 2000 */
#define Version_Month    6    /* June */
#define Version_Day      7

#define USING_C8051F310     1
#define ENB_SHOW            1     /* 1=enable continuous show mode */
#define USE_IRQ             1        // 1=use interrupts for SIO
#define I2C_ENABLED         1
#define ADC0_BURST_MODE_EN  0

#define I2C_DEBUG           0
#define I2C_STATE_DEBUG     0

// BYTE type definition
#ifndef _BYTE_DEF_
#define _BYTE_DEF_
typedef unsigned char BYTE;
#endif   /* _BYTE_DEF_ */

#ifndef _WORD_DEF_              // Compiler Specific, written for Little Endian
#define _WORD_DEF_
typedef unsigned int WORD;
#endif   /* _WORD_DEF_ */

/*** Useful MACROS ***/
#if !defined(min)
  #define MAX(a,b) (((a) > (b)) ? (a) : (b))
  #define MIN(a,b) (((a) < (b)) ? (a) : (b))
  #define RANGE_LMT(a, l, h) (((a) > (h)) ? (h) : (((a) < (l)) ? (l) : (a)))
  /* note: this macro allows clean BYTE to WORD conversions (without hassles with sign extension */
  #define BTOW(msb, lsb)((((msb)&0xFF)<<8) | ((lsb)&0xFF))
#endif

#if !defined(LOWBYTE)
  #define LOWBYTE(word)   ((BYTE)( (word)&0xFF) )
  #define HIGHBYTE(word)  (LOWBYTE( (word)>>8 ) )
  #define DIM(x)          (sizeof(x) / sizeof(x[0]))
#endif



#ifdef HCP_C
  #define  _EXTRN_            // inside HCP.C module
#else
  #define  _EXTRN_  extern    // all other modules
#endif

/*  Global Values */
_EXTRN_ bit   ea_flg;           // holds copy of EA flag bit
_EXTRN_ bit   blink_flag;       // when to toggle blink LED

_EXTRN_ bit   sw_rst_flg;       // 1=execute Software reset
_EXTRN_ int   xdata cfg_demo;
_EXTRN_ bit   db_show_flag;     // 1=continous debug printouts
_EXTRN_ bit   tx_pkt_flag;      // 1=time to send TX packet

_EXTRN_ BYTE  xdata main_timer; // timer used by main loop
_EXTRN_ BYTE  xdata rx_timer;   // timeout if no packets rx's
_EXTRN_ WORD  xdata tx_timer;   // when to send I2C packets



_EXTRN_ WORD xdata adc0_p10;
_EXTRN_ WORD xdata adc0_p10_acc;
_EXTRN_ WORD xdata adc0_p11;
_EXTRN_ WORD xdata adc0_p11_acc;
_EXTRN_ WORD xdata adc0_p12;
_EXTRN_ WORD xdata adc0_p12_acc;
//_EXTRN_ WORD xdata adc0_vsense;
//_EXTRN_ WORD xdata adc0_vsense_acc;
//_EXTRN_ WORD xdata adc0_refdac;
//_EXTRN_ WORD xdata adc0_refdac_acc;
_EXTRN_ WORD xdata adc0_btemp;
_EXTRN_ WORD xdata adc0_btemp_acc;

_EXTRN_ WORD xdata mon_24;     // 24V monitor (x0.01volts)
_EXTRN_ WORD xdata mon_i_sup;  // Supply Current (milliamps)
_EXTRN_ int  xdata mon_i_drv;  // Drive Current (milliamps)
_EXTRN_ int  xdata mon_i_drv_voltage;  // Voltage representing Drive Current (x0.001volts)
_EXTRN_ int  xdata btemp_degc; // board temperature (Deg C)
_EXTRN_ int  xdata ctemp_degc; // Transformer Core temperature (Deg C)

_EXTRN_ WORD  xdata temp_accum;      /* Board Temperature ADC filter accumulator */
_EXTRN_ WORD  xdata temp_adc;        /* filtered board temp (ADC)  */

_EXTRN_   bit   adc0_fault;      /* 1=ADC0 timeout fault occurred */
_EXTRN_  volatile WORD  timer;            // global timer
_EXTRN_  volatile bit   timer_flg;       /* 1=5msec interrupt occurred */


_EXTRN_       BYTE xdata tmr_cnt, blink_cnt;
_EXTRN_       BYTE xdata new;

_EXTRN_ long  xdata filter_1024M;     // Gradient of V_out versus V_filter
_EXTRN_ long  xdata filter_1024C;     // Offset constant in V_out versus V_filter


_EXTRN_ float           xdata   temp_F;
_EXTRN_ unsigned long   xdata   temp_UL;
_EXTRN_ unsigned long   xdata   result_UL;
_EXTRN_ long            xdata   temp_L1;
_EXTRN_ long            xdata   temp_L2;
_EXTRN_ int             xdata   temp_I;
_EXTRN_ WORD            xdata   temp_W;
_EXTRN_ BYTE            xdata   temp_B;

_EXTRN_       WORD xdata   sw_cyc;
_EXTRN_       WORD xdata   ph1L;
_EXTRN_       WORD xdata   ph1T;
_EXTRN_       WORD xdata   ph2L;
_EXTRN_       WORD xdata   ph2T;
_EXTRN_       WORD xdata   ph3L;
_EXTRN_       WORD xdata   ph3T;
_EXTRN_       BYTE xdata   dpwm_sw_cyc;
_EXTRN_       BYTE xdata   dpwm_ph_pol;
_EXTRN_       BYTE xdata   dpwm_ph1_cntl[4];
_EXTRN_       BYTE xdata   dpwm_ph2_cntl[4];
_EXTRN_       BYTE xdata   dpwm_ph3_cntl[4];


_EXTRN_       WORD xdata   adc0_val[16];
   #define   ADC0_24VSEN   0x00    // P1_0  +24VSEN
   #define   ADC0_ISUP     0x01    // P1_1  ISUP (Supply Current)
   #define   ADC0_CTEMP    0x02    // P1_2  Core TEMP
// #define   ADC0_P1_3     0x03
// #define   ADC0_P1_4     0x04
// #define   ADC0_P1_5     0x05
// #define   ADC0_P1_6     0x06
// #define   ADC0_P1_7     0x07
   #define   ADC0_SENS_I   0x08    // VSENSE  SENS_I (Primary Current)
   #define   ADC0_REFDAC   0x0E    // Reference DAC
   #define   ADC0_BTEMP    0x0F    // Board Temp (chip)


//  Charger Status Array
//  Can be read from Master and written to via I2C
//
_EXTRN_   xdata   BYTE    i2c_si8250_stat[8];   // I2C data read by Master Device0
#define    SI_CTRL_0     0       // Control Reg  R/W
                                // bit 0 [0x01] = Enable Charger, 1=ON, 0=OFF (not currently implemented)
                                // bit 1 [0x02] = spare
                                // bit 2 [0x04] = spare
                                // bit 3 [0x08] = spare
                                // bit 4 [0x10] = spare
                                // bit 5 [0x20] = spare
                                // bit 6 [0x40] = spare
                                // bit 7 [0x80] = spare

#define    SI_CTRL_1    1       // Spare Control Reg R/W

#define    SI_STAT_2    2       // Status Register  R/O
                                // bit 0 [0x01] = CHR_STATE.0  |
                                // bit 1 [0x02] = CHR_STATE.1  | - charger state number
                                // bit 2 [0x04] = CHR_STATE.2  |
                                // bit 3 [0x08] = CHR_STATE.3  |
                                // bit 4 [0x10] = CHR_PWR, current power status, 0=OFF, 1=ON
                                // bit 5 [0x20] = spare
                                // bit 6 [0x40] = spare
                                // bit 7 [0x80] = spare

#define    SI_ISUP_3    3       // Charger Supply Current, (x2mA) R/O
#define    SI_CTEMP_4   4       // Core Temperature (DegC) R/O
#define    SI_STAT_5    5       // Spare Charger Status R/W
#define    SI_STAT_6    6       // Spare Charger Status R/W
#define    SI_STAT_7    7       // Spare Charger Status R/W


_EXTRN_   xdata   BYTE    pwr_state;   // Charger Power State
  #define   PWR_INIT_ST_0     0     // 0: Init state
  #define   PWR_OFF_ST_1      1     // 1: OFF state
  #define   PWR_LOW_ST_2      2     // 2: Low Power State
  #define   PWR_HIGH_ST_3     3     // 3: High Power State
  #define   PWR_OVRTEMP_ST_4  4     // 4: Overtemp State
  #define   PWR_OVRCUR_ST_5   5     // 5: Overcurrent Fault State
_EXTRN_   xdata   BYTE    pwr_substate;   // Charger Power Sub-State

_EXTRN_ code const char code *pwr_nam[]
  #ifdef HCP_C
    = {
   "Pwr_Init",          /* 0 */
   "Pwr_Off",           /* 1 */
   "Pwr_Low",           /* 2 */
   "Pwr_High",          /* 3 */
   "Pwr_OverTemp",      /* 4 */
   "Pwr_OverCur",       /* 5 */
   }
  #endif
  ;

_EXTRN_   xdata  WORD   pwr_timer;    // power state timer (x10msec)
_EXTRN_   xdata  WORD   pwr_chk_1;    // Supply Current at normal Pcnt (ma)
_EXTRN_   xdata  WORD   pwr_chk_2;    // Supply current at pchk pcnt (ma)
_EXTRN_   xdata  int    pwr_diff;     // delta supply current during pchk
_EXTRN_   bit  pwr_enb;               // 1=OK to run charger, 0=disabled 


/******  Port Usage   *****/
sbit   SDA          = P0^0;   /* P0.0 I2C DATA */
sbit   SCL          = P0^1;   /* P0.1 I2C CLOCK */
sbit   I2C_TP23     = P0^2;   /* P0.2 TP23 test blip */
sbit   I2C_TP24     = P0^3;   /* P0.3 TP24 test blip */
sbit   TX0          = P0^4;   /* P0.4 UART0 TX RS232 output */
sbit   RX0          = P0^5;   /* P0.5 UART0 RX RS232 input */
sbit   I2C_TP26     = P0^6;   /* P0.6 TP26 Test Blip */
sbit   P0_6         = P0^6;   /* P0.6 TP26 Test Blip */
sbit   P0_7         = P0^7;   /* P0.7  */

sbit   VSEN24       = P1^0;   /* P1.0 24V Voltage Sense (AIN0) */
sbit   ISUP         = P1^1;   /* P1.1 Supply Current sense (AIN1) */
sbit   CTEMP        = P1^2;   /* P1.2 Core Temperature Sense (AIN2) */
sbit   I2C_TP31     = P1^3;   /* P1.4 TP31 Test Blip */
sbit   I2C_TP32     = P1^4;   /* P1.5 TP32 Test Blip */
sbit   BLINK_LED_N  = P1^5;   /* P1.5 Blink LED (0=ON) */
sbit   DBG_LED_N    = P1^6;   /* P1.6 Debug LED (0=ON) */
sbit   I2C_TPC2D  	= P1^7;   /* P1.7 Test Points for I2C debugging */


#if I2C_ENABLED
/* routines in HCP_I2C.C */
void i2c_init(void);
void fill_i2c_debug_data_w_FF(void);
void display_i2c_debug_data(void);
#endif


/* Function prototypes */
void init(void);
void update_si8250_status(void);
void delay(int dly);
void delay_cyc(WORD dly);
void analog_init(void);
WORD  adc0_convert(BYTE sel);
void calibrate_filter_lmv321(void);
void adc_update(BYTE);
int adc2temp(WORD adc);
void set_op_mode(BYTE pgmsw);
void show_vers(void);
void show_serno(void);
void update_dpwm_reg(WORD new_pwm_period);
void show_debug_data(void);
void dpwm_enb(BYTE on);
void set_pwr_state(BYTE new_pwr_state);
void pwr_state_update(void);
void shw_pwr_state(void);
void adc_flt_init(void);
void shw_pwr_enb(void);
void shw_pwr_chk(void);



/* routines in HCP_DBG.C */
void do_debug_menu();
void do_sw_reset(void);
void do_debug_exit(void);
void do_touch_cal(void);
BYTE get_int(int *val);

/* routines in HCP_I2C.C */
void i2c_init(void);
BYTE i2c_pcf8574_wr(BYTE data_val);
BYTE i2c_lp3943_wr(BYTE reg_addr, BYTE data_val);

/* routines in HCP_UART.C */
char if_getkey(void);
#if ENB_SHOW
void clear_screen(void);
#endif
#if USE_IRQ
void low_putc(char c);
#endif

#undef  _EXTRN_


/* end HCP.H */


