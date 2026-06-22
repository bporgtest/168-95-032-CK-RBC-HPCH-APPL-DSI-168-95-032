/*  HCP_UART.C  -  1/25/06
|=========================================================================
|
|  HCP_UART.C  - Uart routines for SI8250 in Base section of HC Base Board (168-96-063)
|
|  Routines to handle Serial Port UART task using Silicon Labs SI8250 UART0.
|
|  Routines in this module:
|   INIT_UART()  -  initialize serial debug channel
|   if_getchar()  - return serial character (if available)
|   _getkey() - low level get character (no echo)
|   gets() - input string
|   clear_screen()  -  clear debug terminal screen
|   PUTCHAR() - send char to terminal
|
|  These routines are setup to work in conjunction with the
|  Keil library routines:
|    getchar()
|    printf()
|    scanf()
|    etc...
|
|  Notes:
|    1)  CAUTION!!! - these routines set the SFRPAGE register to 0
|        to access the serial registers.   Calling routines must remember
|        to restore SFRPAGE values as needed between printouts.
|
|
|  Created:  4/28/03  S. Taylor
|  Updated:  4/29/03  S. Taylor
|
|  Updated:  1/25/06  AGA
|
|=========================================================================
*/

#include <REG_8250.H>     // SFR declarations
#include <ctype.h>       // isprint()
#include "HCP.H"
#include "hcp_cfg.h"    /* CFG routines */


#define UART_C
#include "HCP_UART.H"     // global defines
#undef  UART_C



/*
|-------------------------------------------------------------------------
|   INIT_UART()  -  initialize serial debug channel
|--------------------------------------------------------------------------
*/
void init_uart(void)
{
    //
    //    Timer1 operates in mode 2 (8-bit auto-reload) for baud clock.
    //
    CKCON = (CKCON & 0xF4) | 0x09;   // T1M=1, Timer1CLK=SYSCLK
    TMOD = (TMOD & 0x0F) | 0x20;  // Timer1=8-bit autoreload (mode2)
    //
    //  Timer1 clk = sysclk = 24,500,000
    //  BaudRate = 57600 = (Clk/2)/(256-Reload)
    //  => Reload = 256 - (Clk/2)/57600 = 256-(24500000/2/57600) = 256-212.67 = 43
    //  Generated BaudRate = 24500000/2/(256-43) = 57511.7
    //  Generated BaudRate Error is (57600-57511.7)/57600 = 0.15%
    //
    TL1 = 0xFF;      // immediate reload
    TH1 = 43;        // 57600 baud

    TR1 = 1;         // go  (TCON.6)
    SCON0 = 0x30;    // mode 1: 8-bit UART

#if USE_IRQ
    TI0 = 0;         // ready to send
    RI0 = 0;         // none received
    PS0 = 1;          // high priority
  //rx_char = 0;     // none char received
    tx_in = 0;       // FIFO head pointer
    tx_out = 0;      // FIFO tail pointer
    tx_busy = 0;
    rx_in = 0;       // FIFO head pointer
    rx_out = 0;      // FIFO tail pointer (empty)
    ES0 = 1;         // enable UART0 interrupts (RX & TX)
#else  // use polled mode
    TI0 = 1;         // start with TX Ready
    RI0 = 0;         // none received
    ES0 = 0;         // disable UART0 interrupts
#endif

}


/*
 |--------------------------------------------------------------
 |  _getkey() - low level get character (no echo)
 |
 |  return next character - wait if needed
 |--------------------------------------------------------------
 */
char _getkey (void)
{
    char c;

#if USE_IRQ   // interrupt version
    while(rx_in == rx_out){};  /* wait for character ready */
    c = rx_buf[rx_out];
    rx_out = (rx_out + 1) & (RX_BUF_LEN-1);
//  while(rx_char == 0){};  /* wait for character ready */
//  c = rx_char;
//  rx_char = 0;
#else   // polled mode
    while(!RI0){};  /* wait for character ready */
    c = SBUF0;
    RI0 = 0;
#endif
    return(c);
}



/*
|--------------------------------------------------------------
|  if_getkey()  - check if character is ready without ECHO
|
|  return next character if available, otherwise
|  return NULL (0);
|--------------------------------------------------------------
*/
char if_getkey(void)
{
    char c;

#if USE_IRQ
    if(rx_in != rx_out)
        c = _getkey();   /* no echo */
    else
        c = 0;  /* none ready */
#else  // polled mode
    if(RI0){
        c = _getlkey();
    }
    else{
        c = 0;
    }
#endif
    return(c);
}


#if 0
/*
|--------------------------------------------------------------
|  if_key()  - check if character is ready
|
|  Return: 1 if one or more characters are available in serial buffer.
|  Return: 0 if buffer is empty
|--------------------------------------------------------------
*/
char if_key(void)
{
#if USE_IRQ
    if(rx_in != rx_out)
        return(1);
    else
        return(0);
#else  // polled mode
    SFRPAGE = UART0_PAGE;   /* page 0 */
    if(RI0){
        return(1);
    }
    else{
        return(0);
    }
#endif
}
#endif

/*
|--------------------------------------------------------------
|  gets() - input string
|
|  This routine replaces the standard library version of gets().
|  This version will abort on any <ESC> or <Cntrl-C> key and
|  will leave an <ESC> character in the first string position.
|  Otherwise it works the same as the normal gets().
|
|  Note:  this routine includes MXLEN parameter to match the
|         verion in the Keil library, even though this isn't
|         standard ANSI.
|--------------------------------------------------------------
*/
char *gets(char *s, int mxlen)
{
    char c;
    char *ps;

    ps = s;   /* mark beginning of string */
    while(1){
        c = _getkey();  /* no echo */
#if 1
        if(c == '\r'){
            putchar('\n');   /* also echo's '\r' */
            break;
        }
#else
        if(c == '\n'){
            putchar(c);
            break;
        }
#endif
        else if(c == ESC){  /* abort on <ESC> */
            s = ps;  /* dump any char's so far */
            *s++ = ESC;
            break;
        }
        else if(c == CNTL_C){
            s = ps;
            *s++ = ESC;
            break;
        }
        else if(c == '\b'){  /* BKSP */
            if(s > ps){  /* any char in string? */
                putchar('\b');
                putchar(' ');
                putchar('\b');
                s--;
            }
            else{   /* return with just <BKSP> in buffer */
                s = ps;
                *s++ = c;
                break;
            }
        }
        else if((s-ps) >= mxlen) {   /* stop when full */
            break;
        }
        else{
            *s++ = c;
            putchar(c);  /* echo */
        }
    }
    *s = '\0';
    if((c == ESC)||(c == CNTL_C))
        return(0);
    else
        return(s);
}


#if ENB_SHOW
/*
|-------------------------------------------------------------------------
|   clear_screen()  -  clear debug terminal screen
|--------------------------------------------------------------------------
*/
void clear_screen(void)
{

#if 1
    if((BYTE)config[CFG_DB_TERM_TYPE] == 1){    /* VT52 terminal (Hyperterminal) */
        putchar(ESC);
        putchar('H');  /* home */
        putchar(ESC);
        putchar('J');  /* clr screen */
    }
    else{    /* TV910/920 terminal (XTALK) */
        putchar(26);   /* ^Z = home & clr screen */
    }
#else
//    putchar(26);   /* ^Z = home & clr screen */
    putchar(ESC);
    putchar('H');  /* home */
    putchar(ESC);
    putchar('J');  /* clr screen */
#endif
}
#endif

/*
|-------------------------------------------------------------------------
|  PUTCHAR() - send char to terminal
|     expands '\n' into CR LF
|--------------------------------------------------------------------------
*/
char putchar (char c)  {

#if USE_IRQ  //  Interrupt version
    if (c == '\n')
        low_putc('\r');
    low_putc(c);
    return (c);

#else  // use simple polled mode
    if (c == '\n')  {
        while (!TI0);
        TI0 = 0;
        SBUF0 = '\r';                /* output CR  */
    }
    while (!TI0);
    TI0 = 0;
    return (SBUF0 = c);

#endif
}


#if USE_IRQ
/*
|--------------------------------------------------------------------
|   LOW_PUTC()  -  low level PUTC for IRQ mode
|--------------------------------------------------------------------
*/
void low_putc(char c)
{

    if(tx_busy){
        // if buffer is full then wait for room
        while((tx_in+1 & (TX_BUF_LEN-1)) == tx_out){};

        // push into FIFO
        tx_buf[tx_in] = c;
        tx_in = (tx_in+1) & (TX_BUF_LEN-1);
    }
    else{
        /* if empty then send directly (will get interrupt when done) */
        tx_busy = 1;
        SBUF0 = c;
    }
}

/*
|--------------------------------------------------------------------
|   SIO0_ISR()  -   UART0 interrupt service routine
|
|   This routine is executed either at the completion of
|   a TX operation or when a new character is received.
|
|   For TX interrupts, send next character from FIFO, if available.
|   For RX interrupts, grab character and store in RX_BUFF.
|
|--------------------------------------------------------------------
*/
void sio0_isr(void) interrupt 3   /* vector at 0x001B */
{
//  P2_5_BLIP = 1;
    int temp;

    if(TI0){  /* previous TX complete - now ready for next char? */
        TI0 = 0;
        if(tx_in != tx_out){  /* not empty */
            SBUF0 = tx_buf[tx_out];
            tx_out = (tx_out + 1) & (TX_BUF_LEN-1);
            tx_busy = 1;
        }
        else{  /* nothing more to send */
            tx_busy = 0;
        }
    }

    if(RI0) {
        RI0 = 0;
        // rx_char = SBUF0;  /* hold in single character buffer */

        // push into FIFO
        rx_buf[rx_in] = SBUF0;

        // Advance buffer (unless already full)
        temp = (rx_in+1) & (RX_BUF_LEN-1);
        if(temp != rx_out)  /* equal means full */
            rx_in = temp;
    }
//  P2_5_BLIP = 0;
}

#endif

/* end hcp_uart.c */
