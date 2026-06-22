/*  1/25/06
|=========================================================================
|
|  HCP_DBG.C
|
|  Debug Routines for TubeHandleDisplay
|
|  Routines in this module:
|    do_debug_menu() - process debug commands
|    DO_SW_RESET()  -   execute software reset
|    DO_DEBUG_EXIT()  -  exit to debug monitor
|    GET_INT()  -  enter integer value from keyboard
|=========================================================================
*/

#include <stdio.h>       // printf...
#include <ctype.h>       // toupper...
#include "reg_8250.h"     // SFR declarations
#include "hcp.h"         // RCP project defines
#include "hcp_uart.h"    // UART.C defines
#include "hcp_cfg.h"     // CFG defines


/*** Local Prototypes ***/
static BYTE  get_cal(void);

/*
|---------------------------------------------------
|   DO_DEBUG_MENU()  -  handle debug menu tasks
|---------------------------------------------------
*/
void do_debug_menu(void)
{
	char c;

#if ENB_SHOW
    static xdata BYTE db_timer = 0;
    xdata BYTE btemp;

    if(db_show_flag){
        btemp = LOWBYTE(timer);  /* global 10msec ticker.. */
        if (btemp-db_timer > 50) {  /* every 50x10msec = 1/2 second */
#if 1
            if((BYTE)config[CFG_DB_TERM_TYPE] == 1) {  /* ANSI terminal */
                putchar(ESC);
                putchar('H');
            }
            else {   /* TV920 terminal */
                putchar(0x1E);   /* home cursor (no clear screen) */
            }
#else
            putchar(0x1E);   /* home cursor (no clear screen) */
#endif
            show_debug_data();
            db_timer = btemp;
        }
    }
#endif  // ENB_SHOW

    c = if_getkey();  /* get character (if available) */
    if(c){
        switch(toupper(c)){
            case '?':
                show_vers();
                show_serno();
                printf("\n A - Show debug data ");
                printf("\n C - Enter Config values");
                printf("\n D - Enable DPWM activity");
                printf("\n U - CFG Utility menu");
#if ENB_SHOW
                printf("\n X - Clear screen");
                printf("\n^A - Toggle debug data show");
#endif
                printf("\n<space> - Halt DPWM activity");
                printf("\n^R - software RESET");
                break;

            case 'A':
                show_debug_data();
                break;

            case 'C': /* set Config values */
                cfg_enter();
                break;

            case 'D': /* Toggle Power Enable */
                pwr_enb = !pwr_enb;
                shw_pwr_enb();
                // Note: pwr_state() handles updates
                break;

            case 'U':  /* CFG util */
                cfg_util();
                break;

#if ENB_SHOW
            case 'X':
                clear_screen();
                break;

            case CNTL_A:  /* toggle continuous SHOW status */
                db_show_flag = !db_show_flag;
                if(db_show_flag) {
                    clear_screen();
                }
                break;
#endif

            case ' ':
                // disable power (if enabled)
                pwr_enb = 0;
                shw_pwr_enb();
                // Power is controlled from pwr_stat()
                break;

            case CNTL_R:  /* software RESET */
                printf("\n1=HW Reset, 2=Exit to BOOT loader: ");
                c=getchar();
                if(c == '1')
                    do_sw_reset();
                else if(c == '2')
                    do_debug_exit();
                break;

            default:
#if ENB_SHOW
                db_show_flag = 0;
#endif
                printf("\n");
                break;

        }
        putchar('\n');
    }
}




/*
|-------------------------------------------------------------------------
|  DO_SW_RESET()  -   execute software reset
|--------------------------------------------------------------------------
*/
void do_sw_reset(void)
{
    printf("\n** Software Reset...");
#if USE_IRQ
    while(tx_busy){};  /* wait for message to send. */
#endif
//    shut_down();  /* turn everything off */
    DPWM_EN = 0;	/* Disable DPWM */
    EA = 0;

    RSTSRC = 0x10;  /* force H/W reset, Make sure VDDMON reset is enabled */

}

/*
|-------------------------------------------------------------------------
|  DO_DEBUG_EXIT()  -  Exit to Boot Loader
|--------------------------------------------------------------------------
*/
void do_debug_exit(void)
{
    void (*f)(void);

//    shut_down();  /* turn everything off */

    printf("\n** Exiting to Boot Loader...");
#if USE_IRQ
    while(tx_busy){};  /* wait for message to send. */
#endif
    DPWM_EN = 0;	/* Disable DPWM */
    EA = 0;

    /* jump to absolute addr 0x00B3 */
    f = 0x00B3;
    f();
}



#if 0   /* not currently used */
/*
|--------------------------------------------------------------
|  GET_INT()  -  enter integer value from keyboard
|--------------------------------------------------------------
*/
BYTE get_int(int *val){
    int i_temp;

    i_temp = *val;
    gets(sbuf, SBUFLEN);
    if(sbuf[0] == ESC)
        return(0);  /* abort input */
    if(sscanf(sbuf, "%i", &i_temp)==1)
        *val = i_temp;
    return(1);  /* OK - new value entered or default accepted */
}
#endif


/* end HCP_DBG.C */

