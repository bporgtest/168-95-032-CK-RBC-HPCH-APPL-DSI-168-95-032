/*  01/25/06
|========================================================
|  HCP_CFG.H   -   Configuration Parameter Defines
|========================================================
*/


// *** Global Values ***
// Values defined here are owned by CFG.C module and
// are "extern" to other modules.
//
#ifdef  CFG_C
  #define   _EXTRN_          // inside CFG.C
#else
  #define   _EXTRN_  extern
// all other modules
#endif
#if !defined(_BYTE_DEF_)
  typedef unsigned char BYTE;
  typedef unsigned int WORD;
  typedef unsigned long;
  #define _BYTE_DEF_
#endif

#if !defined(LOWBYTE)
  #define LOWBYTE(word)   ((BYTE)( (word)&0xFF) )
  #define HIGHBYTE(word)  (LOWBYTE( (word)>>8 ) )
  #define DIM(x)          (sizeof(x) / sizeof(x[0]))
#endif

//  config[] array holds parameter values which are
//  accessed by various program routines at run time.
//  They are initialized to the values stored in FLASH and
//  can be updated using enter_config() routines.
//
#define  CONFIG_SIZE    64         /* smallest FLASH sector is 512 bytes, be don't need that much */
_EXTRN_  int xdata config[CONFIG_SIZE];
// Define locations of CONFIG[] array
#define   CFG_DB_RATE              0
#define   CFG_DB_TERM_TYPE         1
#define   CFG_DB_PRT               2     /* debug printout enable flags */
   #define   PRT_TICKLER_01             0x01   /* 0x01 = Enable Tickler prints */
   #define   PRT_PWRCHK_02              0x02   /* 0x02 = Show Power Check data */
   #define   PRT_04                     0x04   /* 0x04 = spare */
   #define   PRT_08                     0x08   /* 0x08 = spare */
   #define   PRT_10                     0x10   /* 0x10 = spare */
   #define   PRT_20                     0x20   /* 0x20 = spare */
   #define   PRT_40                     0x40   /* 0x40 = spare */
   #define   PRT_80                     0x80   /* 0x80 = spare */
#define   CFG_ADC0_SCALER_P10      3   /* ADC0.0 Scaler */
#define   CFG_ADC0_OFFSET_P10      4   /* VAL = (ADC-offset)*scalar/4096  */
#define   CFG_ADC0_SCALER_P11      5   /* ADC0.1 Scaler */
#define   CFG_ADC0_OFFSET_P11V     6   /* VAL = (ADC*scalar/4096) + offset  */
#define   CFG_ADC0_FILTER_P10      7   /* ADC0 filter (2^N) for 24VMON */
#define   CFG_ADC0_SCALER_VSEN 	   8   /* ADC0_VSENSE Scaler */
#define   CFG_ADC0_OFFSET_VSEN 	   9   /* ADC0_VSENSE Offset */
#define   CFG_ADC0_FILTER_P11     10   /* ADC0 filter (2^N) for I_SUP */
#define   CFG_ADC0_FILTER_P12     11   /* ADC0 filter (2^N) for I_CTEMP */

#define   CFG_TX_TIM              12   /* */
#define   CFG_TEMP_FILTER         13   /* Temperature ADC filter (2^N) */
#define   CFG_TEMP_OFFS           14   /* Temperature sensor offset (DegC) */

#define   CFG_DP_PERIOD           15   /* DPWM Switching Period [unit = 4.1nsec], Freq=1/(Prd*20.4ns) */
#define   CFG_DP_DUTY_CYC         16   /* Square Wave's Duty Cycle [%] */
#define   CFG_DP_DEADBAND         17   /* Deadband width [unit = 4.1nsec] */
#define   CFG_DP_CLK_RES          18   /* DPWM clock resolution: 0=5.1nsec, 1=20.4nsec, 2=40.8nsec*/
#define   CFG_DP_SPARE1           18
#define   CFG_DP_SPARE2           19

#define   CFG_CLB_LOAD_I_RMS_H    20   /* High Calib Pt for Load RMS Current */
#define   CFG_CLB_LOAD_I_RMS_L    21   /* Low Calib Pt for Load RMS Current */
#define   CFG_CLB_FILT_ADC_H      22   /* High Calib Pt for ADC reading of Filter output voltage */
#define   CFG_CLB_FILT_ADC_L      23   /* Low Calib Pt for ADC reading of Filter output voltage */

#define   CFG_PCHK_THRES          24   /* Low Power Threshold (mA) */
#define   CFG_PCHK_TIME           25   /* How often to check for shutoff (x10msec, 0=never) */
#define   CFG_PCHK_PCNT           26   /* DPWM period used in Power Check (pcnt) */
#define   CFG_PCHK_LIMIT          27   /* Max current rise in Pwr Check (mA) */
#define   CFG_AUTO_ENB            28   /* 1=AutoEnable on init */
#define   CFG_MAX_CTEMP           29   /* Max Core Temp (DegC) */
#define   CFG_OVRTEMP_TIME        30   /* Min OFF Time for overtemp (x10msec) */
#define   CFG_PCHK_DLY            31   /* Power Check Delay (x10msec) */
#define   CFG_PCHK_TLOW           32   /* Time between Low Power Checks (x10msec) */
#define   CFG_OVRTEMP_DROP        33   /* Core Temp drop after overtemp (DegC) */
#define   CFG_OVRCUR_LMT          34   /* Overcurrent Limit (mA) */

/* rest are spare till end */
#define   CFG_VERS                62   /* CFG Default Version # */
#define   CFG_SERNO               63   /* Unit Serial Number */


typedef  struct {
    char   desc[50];    /* prompt string */
    BYTE   cfg_addr;    /* config[] addr  */
    int    min_data;    /* low limit */
    int    max_data;    /* high limit */
    BYTE   disp_format; /* 0=unsigned decimal (%6u) */
                        /* 1=signed decimal (% 6d) */
                        /* 2=hex byte (%02X) */
                        /* 3=hex word (%04X) */
    BYTE   action;      /* update action code */
} CFG_DEF;


//
//  Define an array in CODE space, starting at loc. 0x3C00.
//  This is the last available FLASH 512 byte block available,
//  which is used here for nv data.
//
//  Note: Last usable CODE memory is 0x39FF.
//
//  It can then be read as a simple array:
//     val = cfg_dat_rd[i];
//  or written
//     cfg_dat_wr[i] = val;
//
//  Note special bits in PSCTL reg must be enabled for
//  access to be allowed.  When enabled, reads
//  are from CODE memory.  When enabled writes are to
//  XDATA memory.
//
//  Note: Page from 0x3C00-3DFF is reserved for the Security LOCK byte
//        and connot be used for normal data or code storage.
//
//  Values can be READ from this sector
#define  cfg_dat_rd ((int code *) 0x7A00)
//  Values can be WRITTEN to this sector (PSWE=1) (one byte at a time!)
#define  cfg_dat_wr ((BYTE xdata *) 0x7A00)



/*
|-----------------------------------------------------
|  Each config parameter has these values:
|
|  typedef  struct {
|      char   desc[50];       prompt string
|      BYTE   size;           # of bytes:  1 or 2
|      BYTE   ee_addr;        EEPROM addr
|      int    min_data;       low limit
|      int    max_data;       high limit
|      BYTE   disp_format;    0=unsigned decimal (%6u)
|                             1=signed decimal (% 6d)
|                             2=hex byte (%02X)
|                             3=hex word (%04X)
|      BYTE   action;         update action code
|  } CFG_DEF;
|
|-----------------------------------------------------
*/

_EXTRN_ CFG_DEF code cfg[]
    #ifdef CFG_C
    = {


   "DPWM SwitchPeriod=1/(Freq*CK_RES).......[pcnt]",
   CFG_DP_PERIOD,             /* config addr */
   1,                         /* min data */
   512,                       /* max data */
   0,                         /* disp format: unsigned */
   1,                         /* update action: DPWM init */

   "PwrCheck Low Power Threshold..............[mA]",
   CFG_PCHK_THRES,            /* config addr */
   0,                         /* min data */
   1000,                      /* max data */
   0,                         /* disp format: unsigned */
   0,                         /* update action: none */

   "PwrCheck Current Rise Threshold...........[mA]",
   CFG_PCHK_LIMIT,            /* config addr */
   0,                         /* min data */
   1000,                      /* max data */
   0,                         /* disp format: unsigned */
   0,                         /* update action: none */

   "PwrCheck DPWM Period ...................[pcnt]",
   CFG_PCHK_PCNT,             /* config addr */
   1,                         /* min data */
   512,                       /* max data */
   0,                         /* disp format: unsigned */
   0,                         /* update action: none */

   "PwrCheck Interval....................[x10msec]",
   CFG_PCHK_TIME,             /* config addr */
   0,                         /* min data */
   50000,                     /* max data */
   0,                         /* disp format: unsigned */
   0,                         /* update action: none */

   "PwrCheck Settling Delay..............[x10msec]",
   CFG_PCHK_DLY,              /* config addr */
   0,                         /* min data */
   50000,                     /* max data */
   0,                         /* disp format: unsigned */
   0,                         /* update action: none */

   "PwrCheck Low Pwr Interval............[x10msec]",
   CFG_PCHK_TLOW,            /* config addr */
   0,                         /* min data */
   50000,                     /* max data */
   0,                         /* disp format: unsigned */
   0,                         /* update action: none */

   "Auto Enable @Init........................[1/0]",
   CFG_AUTO_ENB,              /* config addr */
   0,                         /* min data */
   1,                         /* max data */
   0,                         /* disp format: unsigned */
   0,                         /* update action: none */

   "Max Xformr Core Temperature.............[DegC]",
   CFG_MAX_CTEMP,             /* config addr */
   0,                         /* min data */
   100,                       /* max data */
   0,                         /* disp format: unsigned */
   0,                         /* update action: none */

   "Xformr Core Temperature Drop............[DegC]",
   CFG_OVRTEMP_DROP,          /* config addr */
   0,                         /* min data */
   100,                       /* max data */
   0,                         /* disp format: unsigned */
   0,                         /* update action: none */

   "Overtemp Cool Time...................[x10msec]",
   CFG_OVRTEMP_TIME,          /* config addr */
   0,                         /* min data */
   50000,                     /* max data */
   0,                         /* disp format: unsigned */
   0,                         /* update action: none */

   "Overcurrent Limit.........................[mA]",
   CFG_OVRCUR_LMT,            /* config addr */
   0,                         /* min data */
   10000,                     /* max data */
   0,                         /* disp format: unsigned */
   0,                         /* update action: none */

   "DPWM Clk = CK_RES  0=5.1ns, 1=20.4ns, 2=40.8ns",
   CFG_DP_CLK_RES,            /* config addr */
   0,                         /* min data */
   2,                         /* max data */
   0,                         /* disp format: unsigned */
   1,                         /* update action: none */

   "DPWM Square Wave Duty Cycle................[%]",
   CFG_DP_DUTY_CYC,           /* config addr */
   0,                         /* min data */
   100,                       /* max data */
   0,                         /* disp format: unsigned */
   1,                         /* update action: none */

   "DPWM Square Wave Deadband Width.......[CK_RES]",
   CFG_DP_DEADBAND,           /* config addr */
   1,                         /* min data */
   255,                       /* max data */  // Increased from 20 to 255
   0,                         /* disp format: unsigned  */
   1,                         /* update action: none */

   "ADC0 V24_Scaler = .....................[0.01v]",
   CFG_ADC0_SCALER_P10,       /* config addr */
   0,                         /* min data */
   32000,                     /* max data */
   0,                         /* disp format: unsigned  */
   0,                         /* update action: none */

   "ADC0 V24 Filter (2^N) ..................[0..4]",
   CFG_ADC0_FILTER_P10,       /* config addr */
   0,                         /* min data */
   4,                         /* max data */
   0,                         /* disp format: unsigned  */
   3,                         /* update action: preload filter */

   "ADC0 I_Sup: High Cal Pt for I_Sup.........[mA]",
   CFG_CLB_LOAD_I_RMS_H,      /* config addr */
   0,                         /* min data */
   32000,                     /* max data */
   0,                         /* disp format: unsigned  */
   2,                         /* update action: none */

   "ADC0 I_Sup: High Cal Pt for I_Sup........[adc]",
   CFG_CLB_FILT_ADC_H,        /* config addr */
   0,                         /* min data */
   32000,                     /* max data */
   0,                         /* disp format: unsigned  */
   2,                         /* update action: none */

   "ADC0 I_Sup:  Low Cal Pt for I_Sup.........[mA]",
   CFG_CLB_LOAD_I_RMS_L,      /* config addr */
   0,                         /* min data */
   32000,                     /* max data */
   0,                         /* disp format: unsigned  */
   2,                         /* update action: none */

   "ADC0 I_Sup:  Low Cal Pt for I_Sup........[adc]",
   CFG_CLB_FILT_ADC_L,        /* config addr */
   0,                         /* min data */
   32000,                     /* max data */
   0,                         /* disp format: unsigned  */
   2,                         /* update action: none */

   "ADC0 I_SUP Filter (2^N) ................[0..4]",
   CFG_ADC0_FILTER_P11,       /* config addr */
   0,                         /* min data */
   4,                         /* max data */
   0,                         /* disp format: unsigned  */
   3,                         /* update action: preload filter */

#if 0 
   "ADC0 I_Sup Scaler ........................[mA]",
   CFG_ADC0_SCALER_P11,       /* config addr */
   0,                         /* min data */
   32000,                     /* max data */
   0,                         /* disp format: unsigned  */
   0,                         /* update action: none */

   "ADC0 I_Sup Offset ........................[mA]",
   CFG_ADC0_OFFSET_P11V,      /* config addr */
   0,                         /* min data */
   32000,                     /* max data */
   0,                         /* disp format: unsigned  */
   0,                         /* update action: none */
#endif
   "ADC0 I_Drv Scaler ........................[mA]",
   CFG_ADC0_SCALER_VSEN,      /* config addr */
   0,                         /* min data */
   32000,                     /* max data */
   0,                         /* disp format: unsigned  */
   0,                         /* update action: none */

   "ADC0 I_Drv Offset .......................[adc]",
   CFG_ADC0_OFFSET_VSEN,      /* config addr */
   0,                         /* min data */
   32000,                     /* max data */
   0,                         /* disp format: unsigned  */
   0,                         /* update action: none */

   "ADC0 C_TEMP Filter (2^N) ...............[0..4]",
   CFG_ADC0_FILTER_P12,       /* config addr */
   0,                         /* min data */
   4,                         /* max data */
   0,                         /* disp format: unsigned  */
   3,                         /* update action: preload filter */

   "ADC0 B_TEMP Filter (2^N) ...............[0..4]",
   CFG_TEMP_FILTER,           /* config addr */
   0,                         /* min data */
   4,                         /* max data */
   0,                         /* disp format: unsigned  */
   3,                         /* update action: preload filter */

   "Debug Print Enable Flags................(bits)",
   CFG_DB_PRT,                /* config addr */
   0,                         /* min data */
   255,                       /* max data */
   2,                         /* disp format: hex byte */
   0,                         /* update action: none */

   "Debug Terminal...0=XTalk, 1=HyperTml.....[1/0]",
   CFG_DB_TERM_TYPE,          /* config addr */
   0,                         /* min data */
   1,                         /* max data */
   0,                         /* disp format: unsigned  */
   0,                         /* update action: none */

    }
    #endif
    ;


/* total number of config parameters */
_EXTRN_ const BYTE code NUM_CFG_DEF
   #ifdef CFG_C
   = sizeof(cfg)/
     sizeof(cfg[0])
   #endif
   ;


/*
|   Array of default values for CONFIG[]
|
|   This values are to be loaded into the config[] array once
|   when system is first initialized.
|
|   Unused locations are 0xFFFF to avoid extra FLASH writes.
*/
_EXTRN_ const int code cfg_def[CONFIG_SIZE]
    #ifdef CFG_C
     = {
/*  CFG_DB_RATE          0  */     50,     /* debug screen refresh rate */
/*  CFG_DB_TERM_TYPE     1  */      1,     /* 0=VT920 (XTALK), 1=ANSI debug terminal (HyperTerminal) */
/*  CFG_DB_PRT           2  */      0,     /* debug printout enable flags */
/*  CFG_ADC0_SCALER_P10  3  */   2950,     /* ADC0.0 Scaler */  /* VAL = (ADC-offset)*scalar/4096  */
/*  CFG_ADC0_OFFSET_P10  4  */      0,     /* ADC0.0 Offset */
/*  CFG_ADC0_SCALER_P11  5  */    501,     /* ADC0.1 Scaler */  /* VAL = (ADC*scalar/4096) + offset */
/*  CFG_ADC0_OFFSET_P11V 6  */     84,     /* ADC0.1 Voltage Offset */
/*  CFG_ADC0_FILTER_P10  7  */      4,     /* ADC0 filter (2^N) for 24VMON */
/*  CFG_ADC0_SCALER_VSEN 8  */   1200,     /* ADC0_VSENSE Scaler */  /* VAL = (ADC-offset)*scalar/4096 */
/*  CFG_ADC0_OFFSET_VSEN 9  */   2048,     /* ADC0_VSENSE Offset */
/*  CFG_ADC0_FILTER_P11 10  */      1,     /* ADC0 filter (2^N) for I_SUP */
/*  CFG_ADC0_FILTER_P12 11  */      4,     /* ADC0 filter (2^N) for CTEMP */

/*  CFG_TX_TIM          12  */   6000,     /* How often to send I2C packet to ZiLog uC (x10msec) */
/*  CFG_TEMP_FILTER     13  */      4,     /* Temperature ADC filter (2^N) */
/*  CFG_TEMP_OFFS       14  */      0,     /* Temperature sensor offset (DegC) */

/*  CFG_DP_PERIOD       15   */    340,    /* DPWM Switching Period [unit = 4.1nsec], Freq=1/(Prd*20.4ns) */
/*  CFG_DP_DUTY_CYC     16   */    100,    /* Square Wave's Duty Cycle [%] */
/*  CFG_DP_DEADBAND     17   */      2,    /* Deadband width [unit = 4.1nsec] */
/*  CFG_DP_CLK_RES      18   */      1,    /* DPWM clock resolution: 0=5.1nsec, 1=20.4nsec, 2=40.8nsec*/
/*  CFG_DP_SPARE2       19   */ 0xFFFF,

/*  CFG_CLB_LOAD_I_RMS_H  20 */    500,    /* High Calib Pt for Load RMS Current [mA] */
/*  CFG_CLB_LOAD_I_RMS_H  21 */      0,    /* Low Calib Pt for Load RMS Current [mA] */
/*  CFG_CLB_FILT_ADC_H    22 */   2979,    /* High Calib Pt for ADC reading of Filter output voltage [adc] */
/*  CFG_CLB_FILT_ADC_H    23 */    812,	   /* Low Calib Pt for ADC reading of Filter output voltage [adc] */

/*  CFG_PCHK_THRES        24 */    100,    /* Low Power Threshold (mA) */
/*  CFG_PCHK_TIME         25 */    100,    /* How often to check for shutoff (x10msec, 0=never) */
/*  CFG_PCHK_PCNT         26 */    500,    /* DPWM period used in Power Check (pcnt) */
/*  CFG_PCHK_LIMIT        27 */     50,    /* Max current rise in Pwr Check (mA) */
/*  CFG_AUTO_ENB          28 */      1,    /* 1=AutoEnable on init */
/*  CFG_MAX_CTEMP         29 */     60,    /* Max Core Temp (DegC) */
/*  CFG_OVRTEMP_TIME      30 */   1000,    /* Min OFF Time for overtemp (x10msec) */
/*  CFG_PCHK_DLY          31 */     10,    /* Power Check Delay (x10msec) */
/*  CFG_PCHK_TLOW         32 */   1000,    /* Time between Low Power Checks (x10msec) */
/*  CFG_OVRTEMP_DROP      33 */      1,    /* Core Temp drop after overtemp (DegC) */

/*  CFG_OVRCUR_LMT        34 */    500,    /* Overcurrent Limit (mA) */
/*                      35   */ 0xFFFF,
/*                      36   */ 0xFFFF,
/*                      37   */ 0xFFFF,
/*                      38   */ 0xFFFF,
/*                      39   */ 0xFFFF,

/*                      40   */ 0xFFFF,
/*                      41   */ 0xFFFF,
/*                      42   */ 0xFFFF,
/*                      43   */ 0xFFFF,
/*                      44   */ 0xFFFF,
/*                      45   */ 0xFFFF,
/*                      46   */ 0xFFFF,
/*                      47   */ 0xFFFF,
/*                      48   */ 0xFFFF,
/*                      49   */ 0xFFFF,

/*                      50   */ 0xFFFF,
/*                      51   */ 0xFFFF,
/*                      52   */ 0xFFFF,
/*                      53   */ 0xFFFF,
/*                      54   */ 0xFFFF,
/*                      55   */ 0xFFFF,
/*                      56   */ 0xFFFF,
/*                      57   */ 0xFFFF,
/*                      58   */ 0xFFFF,
/*                      59   */ 0xFFFF,

/*                      60   */ 0xFFFF,
/*                      61   */ 0xFFFF,
/* CFG_VERS             62   */      1, /* CFG Default Version # */
/* CFG_SERNO            63   */      0  /* Unit Serial Number */

}
#endif
;

// *** function prototypes ***
void cfg_enter(void);
void cfg_util(void);
void cfg_save(void);
void cfg_init(void);
void cfg_load_def(void);


#undef  _EXTRN_

/* end HCP_CFG.H */


