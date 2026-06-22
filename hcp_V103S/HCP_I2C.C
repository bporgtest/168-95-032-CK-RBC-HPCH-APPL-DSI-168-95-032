/*  1/25/2006
 |=========================================================================
 |
 |  HCP_I2C.C  -  I2C handler routines for Silicon Labs SI8250
 |
 |  This module implements the I2C routines for the HC_base inductive
 |  charger control.   The SI8250 processor is configured as a slave
 |  I2C device which will report the current status of the device to
 |  the HC base master processor and will receive control values from
 |  the master.
 |
 |  This module contains the routines that handle I2C interrupts.
 |
 |  Functions included in this module:
 |     I2C_INIT()  - initialization of I2C routines
 |     I2C_ISR()   - I2C interrupt handler
 |     EE_WRITE()  - write value to EEPROM
 |     EE_READ()  - block read values from EEPROM
 |
 |  Debug Functions:
 |     FILL_I2C_DEBUG_DATA_W_FF() - Clears I2C isr's debug data array
 |     DISPLAY_I2C_DEBUG_DATA()   - displays I2C debug data
 |
 |
 |  General Notes of Interest:
 |
 |    1) I2C routines are interrupt-driven only.
 |       I2C communication will be driven by Timer1 overflow (for UART and I2C)
 |
 |          Timer1 clk = sysclk = 3062500 Hz
 |          BaudRate = 57600 = (Clk/2)/(256-Reload)
 |          => Reload = 256 - (Clk/2)/57600 = 256-(3062500/2/57600) = 256-26.6 = 229
 |          => Generated BaudRate for UART = 3062500/2/(256-229) = 56713
 |
 |          Timer1 overflows every 27counts/3062500Hz = 8.8usec
 |          Absolute minimum times for SCL low and SCL high are 8.8usec
 |          I2C Bit Rate is Tmr1_Overflow_Frequency / 3 = 1/(3*8.8usec) = 37.8 kilobaud
 |
 |
 |    2) I2C_ISR() supports SI8250 as I2C Master or Slave.
 |          As the master, SI8250 initiates I2C communication with one
 |          or more slave devices (eg. EEPROM, i/o port expander).
 |          The transfer modes used are Master TX and Master RX.
 |
 |          As a slave, SI8250 waits for communication from a Master.
 |
 |    3) Special function registers for I2C configuration:
 |          SMB0CF setup for SI8250 in slave mode with timer1 overflow for I2C bus clock
 |              bit7 = ENSMB    =1      1=i2c bus enabled, 0=i2c disabled
 |              bit6 = INH      =0      1=SI8250 is master, 0=SI8250 operates in slave mode
 |              bit5 = BUSY     =0(rd)  I2C Busy indicator is hardware-controlled
 |              bit4 = EXTHOLD  =0      1=extend SDC setup/hold times, 0=no extension
 |              bit3 = SMBTOE   =0      1=I2C SCLK Timeout Detection enabled, 0=disabled
 |              bit2 = SMBFTE   =1      1=I2C Bus Free Timeout Detection enabled, 0=disabled
 |              bit1 = SMBCS1   =0      SMBCS[1-0] = 01 to select timer1 overflow for I2C clock source
 |              bit0 = SMBCS0   =1
 |          SMB0CF              =85hex
 |
 |          SMB0CN sfr bits indicating Status of SMBus peripheral:
 |              bit7 = MASTER    (rd)   1=master mode,  0=slave mode
 |              bit6 = TXMODE    (rd)   1=transmitter mode, 0=receiver mode
 |              bit5 = STA              I2C Bus start flag
 |              bit4 = STO              I2C Bus stop flag
 |              bit3 = ACKRQ     (rd)   I2C Bus acknowledge request flag
 |              bit2 = ARBLOST   (rd)   I2C Bus arbitration lost flag
 |              bit1 = ACK              I2C Bus acknowledge flag
 |              bit0 = SI               I2C Bus interrupt flag
 |                                      (set in h/w, cleared by SMB0's isr in s/w)
 |
 |    4) The I2C addresses of a few slave devices are:
 |          a) 1010aaa Binary for 24LC64 (64K EEPROM)
 |            (1010000 Binary for UA Unit)
 |          b) 0111aaa Binary for PCF8574 (i/o port expander)
 |
 |    5) Before the transfer of data between the I2C device and
 |       the uC, address locations of data are specified by:
 |          a) I2C_ADDR_HIGH, I2C_ADDR_LOW for the I2C device,
 |          b) XRAM_PTR for the SI8250
 |
 |    6) The following constants below must be defined in the
 |       application's header file.
 |              #define I2C_E0_BUS_ERR             0x01
 |              #define I2C_E1_MASTER_LOST         0x02
 |              #define I2C_E2_ACK_POLL_FAILURE    0x04
 |              #define I2C_E3_DEVICE_FAILURE      0x08
 |              #define I2C_E4_EE_WRITE_VERIFY_ERR 0x10
 |              #define I2C_E5_BUS_ERR             0x20
 |              #define I2C_E6_BUS_ERR             0x40
 |              #define I2C_E7_ISR_STATE_ERROR     0x80
 |
 | ***  Slave Mode Notes  ***
 |   When configured as an I2C Slave, these routines allow an external
 |   I2C Master to Read or Write to a virtual register bank.
 |   After the Slave address, the master must write one ADDR byte,
 |   which specifies the starting "register" addr.   Then the
 |   master can continue to write bytes or it can restart and
 |   read bytes starting at this location.   The address is 
 |   automatically incremented after each read or write.
 |
 |   These sequences are supported:
 |     Read - new starting addr:
 |        S{SlaveAddr+WR}A{addr}A+S{SlaveAddr+RD}A{data0}A{data1}A..{dataN}N+P
 |     Write - new starting addr:
 |        S{SlaveAddr+WR}A{addr}A{data0}A{data1}A..{dataN}A+P
 |     Read - starting from previous addr:
 |        S{SlaveAddr+RD}A{data0}A{data1}A..{dataN}N+P
 |
 |   Where:
 |      S = Start
 |      A = ACK  {receiving device}
 |      A+S = ACK + Restart  (switch from write to read mode)
 |      N = NAK
 |      P = Stop
 |      {addr} = register address to begin read/write (autoinc)
 |               Note: {addr} is persistant.   A new read sequence
 |               will begin at the addr left from a previous operation
 |               (read or write).
 |   
 |   Up to 8 register locations can be accessed: 0..7.   It is the
 |   responsibility of other routines elsewhere to update these locations
 |   and to check for updates.
 |
 |=========================================================================
 */
#include <stdio.h>
#include "REG_8250.H"    /* SI8250 Registers */
#include "HCP.H"        /* project defines */

#define I2C_HW_DEBUG            1

#define I2C_EEPROM_ENB          0     /*  1=include EEPROM routines */
#define I2C_PCF8574_ENB         0     /*  1=include PCF8574 routines */
#define I2C_LP3943_ENB          0     /*  1=include LP3943 routines */

/* I2C Constants */
#if I2C_LP3943_ENB
   #define LP3943_SLAVE_ADDR0          0xC0    // Addr[2-0]=000
   #define LP3943_SLAVE_ADDR1          0xC2    // Addr[2-0]=001
#endif
#if I2C_PCF8574_ENB
   #define PCF8574_SLAVE_ADDR          0x40    // Plus A2..A0 pins
   #define PCF8574A_SLAVE_ADDR         0x70    // Alternate chip
#endif
#if I2C_EEPROM_ENB
   #define DEVICE_ADDRESS_24LC64       0xA0
   #define I2C_DATA_COUNT_FOR_EE_WORD  0x02 // Must be less than 32 (0x1F)
#endif
#define I2C_DEBUG_DATA_SIZE           40
#define I2C_DEBUG_DATA_WIDTH           8 // PTR,STAT,oldI2C,newI2C,ERR,DATA
#define I2C_MAXIMUM_DATA_COUNT      0x20


#define I2C_E0_BUS_ERR              0x01
#define I2C_E1_MASTER_LOST          0x02
#define I2C_E2_ACK_POLL_FAILURE     0x04
#define I2C_E3_DEVICE_FAILURE       0x08
#define I2C_E4_EE_WRITE_VERIFY_ERR  0x10
#define I2C_E5_BUS_ERR              0x20
#define I2C_E6_BUS_ERR              0x40
#define I2C_E7_ISR_STATE_ERROR      0x80


#define SI8250_SLAVE_ADDR           0x50
//#define SI8250_SLAVE_ADDR           0x90

//          SMB0CN sfr bits indicating Status of SMBus peripheral:
//              bit7 [0x80] = MASTER    (rd)   1=master mode,  0=slave mode
//              bit6 [0x40] = TXMODE    (rd)   1=transmitter mode, 0=receiver mode
//              bit5 [0x20] = STA              I2C Bus start flag
//                                             (reading 1 means start or repeated start detected)
//              bit4 [0x10] = STO              I2C Bus stop flag
//                                             (reading 1 means stop condition detected if operating in slave mode)
//                                             (reading 1 means stop condition pending if operating in master mode)
//              bit3 [0x08] = ACKRQ     (rd)   I2C Bus acknowledge request flag
//              bit2 [0x04] = ARBLOST   (rd)   I2C Bus arbitration lost flag
//              bit1 [0x02] = ACK              I2C Bus acknowledge flag
//              bit0 [0x01] = SI               I2C Bus interrupt flag
//                                      (set in h/w, cleared by SMB0's isr in s/w)
#define I2C_ST_MAS_TX_START_SENT            0xE0
#define I2C_ST_MAS_TX_START_SENT_           0xE2
#define I2C_ST_MAS_TX_NACK_RX               0xC0
#define I2C_ST_MAS_TX_ACK_RX                0xC2
#define I2C_ST_MAS_RX_ACK_REQD              0x88
#define I2C_ST_MAS_RX_ACK_REQD_             0x8A

#define I2C_ST_SLV_TX_NACK_RX               0x40    //Slave byte sent, NAK rcv'd (done sent no more)
#define I2C_ST_SLV_TX_ACK_RX                0x42    //Slave byte sent, ACK rcv'd (send next byte)
#define I2C_ST_SLV_TX_ERROR_RX              0x44    //Slave byte send, ERROR detected
#define I2C_ST_SLV_TX_ERROR_RX_             0x46    // (duplicate)
#define I2C_ST_SLV_TX_STOA_RX               0x50    //STOP detected while a slave (Done)
#define I2C_ST_SLV_TX_STOB_RX               0x52    // (duplicate)
#define I2C_ST_SLV_TX_STOC_RX               0x54    // (duplicate)
#define I2C_ST_SLV_TX_STOD_RX               0x56    // (duplicate)
#define I2C_ST_SLV_RX_STA_ADDR_ACKRQ        0x28    //Slave addr rcv'd, ACK requested
#define I2C_ST_SLV_RX_STA_ADDR_ACKRQ_       0x2A    // (duplicate)  
#define I2C_ST_SLV_RX_STA_ADDR_ACKRQ_MLA    0x2C    //lost arb as master, instead Slave Addr rcv'd, ACK requested
#define I2C_ST_SLV_RX_STA_ADDR_ACKRQ_MLA_   0x2E    // (duplicate)
#define I2C_ST_SLV_RX_STA_REPEAT_MLA        0x24    //Lost arb while attemping repeat START
#define I2C_ST_SLV_RX_STA_REPEAT_MLA_       0x26    // (duplicate)
#define I2C_ST_SLV_RX_STO_ATTEMPT_MLA       0x1C    //Lost arb while attemping a STOP
#define I2C_ST_SLV_RX_STO_ATTEMPT_MLA_      0x1E    // (duplicate)
#define I2C_ST_SLV_RX_STO                   0x10    //STOP was detected (done)
#define I2C_ST_SLV_RX_STO_                  0x12    // (duplicate)
#define I2C_ST_SLV_RX_STO_MLA               0x14    //Lost arb due to detected STOP
#define I2C_ST_SLV_RX_STO_MLA_              0x16    // (duplicate)
#define I2C_ST_SLV_RX_DATA_ACKRQ            0x08    //Slave Byte rcv'd
#define I2C_ST_SLV_RX_DATA_ACKRQ_           0x0A    // (duplicate)
#define I2C_ST_SLV_RX_DATA_ACKRQ_MLA        0x0C    //Lost arb while sending master byte 
#define I2C_ST_SLV_RX_DATA_ACKRQ_MLA_       0x0E    // (duplicate)

//**********************************************************
//      External Variables
//

//**********************************************************
//      Local Variables
//
        BYTE   xdata  *XRAM_ptr;
        BYTE                        bdata     bit_I2C;
        sbit    I2C_ISR_BLIP0               = bit_I2C^0;
        sbit    I2C_ISR_BLIP1               = bit_I2C^1;
        sbit    I2C_ISR_ERROR_EVENT         = bit_I2C^2;
        sbit    I2C_ISR_DONE                = bit_I2C^3;
        sbit    I2C_SLV_DEVICE_ADDR_L       = bit_I2C^4;
        sbit    I2C_SLV_DEVICE_ADDR_H       = bit_I2C^5;
        sbit    I2C_LAUNCH_SLV_DEVICE_RD    = bit_I2C^6;
        sbit    I2C_LAUNCH_SLV_DEVICE_WR    = bit_I2C^7;

        sbit    I2C_MASTER_READS_SI8250     = bit_I2C^6;

xdata   BYTE    i2c_st         ;
xdata   BYTE    i2c_device_addr;// equals (Device_Addr << 1) + RD
xdata   BYTE    i2c_addr_high  ;// Address of BYTE in I2C device
xdata   BYTE    i2c_addr_low   ;
xdata   BYTE    i2c_data_count ;// # of data bytes for transfer
xdata   BYTE    i2c_retry_count;// # of retries (for ACK polling)
xdata   BYTE    i2c_old_st     ;// Updated w/ SMB0STA sfr (p. 224)
xdata   BYTE    i2c_error_code ;// updated by ISR

//xdata   BYTE    i2c_data_byte[8];     // I2C data received from Master Device
//xdata   BYTE    i2c_si8250_stat[8];   // I2C data read by Master Device0
xdata   BYTE    i2c_si8250_stat_addr; // Address location of SI8250 status byte


xdata   BYTE    i2c_val;

/*** Local Prototypes ***/
BYTE i2c_wait_done(void);

//
//-------------------------------------------------------------------------
//-------------------------------------------------------------------------
//
//  Caller routine for SI8250 as I2C master
//  =======================================
//
//  Before initiating I2C communication, the calling routine
//  must setup by doing the following:
//        a) Setup the following I2C bits
//             1) Bring I2C_ISR's state machine to state #0.
//                  I2C_ISR_BLIP1 =0;   I2C_ISR_BLIP0 =0;
//
//             2) Specify length of I2C device data's address.
//                  I2C_SLV_DEVICE_ADDR_L     =0  =1  =0  =1
//                  I2C_SLV_DEVICE_ADDR_H     =0  =0  =1  =1
//                                             |   |   |   |
//                         no addr specified---+   |   |   |
//                    up to 8-bit addr(<256)-------+   |   |
//                                 UNDEFINED-----------+   |
//                   up to 16-bit addr(<64K)---------------+
//
//             3) Specify the I2C operation type.
//                  I2C_LAUNCH_SLV_DEVICE_WR  =0  =0  =1  =1
//                  I2C_LAUNCH_SLV_DEVICE_RD  =1  =0  =1  =0
//                                             |   |   |   |
//                                 UNDEFINED---+   |   |   |
//         UNIMPORTANT:-Simple Read (no address)---+   |   |
//                    Location Read (w/ address)-------+   |
//                   Location Write (w/ address)-----------+
//                  NOTE:  I2C_Device->XRAM for a "read"
//                  NOTE:  XRAM->I2C_Device for a "write"
//
//        b) Specify the number of data bytes that must be
//           transferred between the SI8250 and I2C device.
//              Update i2c_data_count;
//
//        c) Specify the address location for the data to
//           be written to or read from SI8250's XRAM.
//              Update XRAM_ptr;
//
//        d) Specify the address location for the data to
//           be written to or read from I2C device.
//              Update i2c_addr_high;
//              Update i2c_addr_low;
//
//        e) Specify the device address of the I2C Device.
//              Update i2c_device_addr = I2C_Device_Addr<<1;
//
//  The calling routine can now initiate I2C communication
//  by ordering a START condition:    STA = 1;
//
//  The calling routine monitors the state of the I2C_ISR
//  state machine as follows:
//      if (I2C_ISR_ERROR_EVENT) {
//          Read i2c_error_code for a description of error;
//          No more I2C comm;
//          Calling routine must prepare to try again later;
//      }
//      else proceed normally according to flowchart below.
//
//
//  FlowChart of I2C Comm Events separated by SMB0CN values
//         to decode SI8250's I2C Control Logic Status.
//         ============================================
//
//  +<----"Start"                      "GiveUp"<---------+
//  |                                                    |
//  +<---------------------------------------------------+
//  |                                                    |
//  |                                                    |
//  |                                                    |
//  +->E0h*->+-->I2C_COMM-->+-->C0h--->+-->ACK_POLLING-->+
//           |   (State#0)  |              (State#0)
//           |              |
//           |              |
//  +------->+              |          "GiveUp"<---C0h<--+
//  |                       |                            |
//  |                       |          "Stop"<-+         |
//  |                       |                  |         |
//  |                       |          +<------+---C2h<--+
//  |                       |          |                 |
//  |     +-----------+     +-->C2h--->+-->WRITING_DAT-->+--E0h*--->+
//  |     |State#3 is |     |              (State#1)                |
//  |     |reported if|     |                                       |
//  |     |I2C Comm is|     |                                       |
//  |     |completed  |     |          "Stop"<----88h*<--+          |
//  |     |w/ success.|     |                            |          |
//  |     |State# is  |     |          +<---------88h*<--+          |
//  |     |N/A if err |     |          |                 |          |
//  |     |or give-up.|     +-->88h*-->+-->READING_DAT-->+          |
//  |     +-----------+                    (State#2)                |
//  |                                                               |
//  +<--------------------------------------------------------------+
//
//
//  Any I2C device can be accessed using the flowchart above.
//  =========================================================
//
//
//  COMMUNICATION PROTOCOL B/N 24LC64 EEPROM AND SI8250:
//
//      SI8250 uC is Master and 24LC64 (8Kx8) is Slave.
//
//  Byte Wr:  S-DevW-A-AddrH-A-AddrL-A-Data-A-P
//  Page Wr:  S-DevW-A-AddrH-A-AddrL-A-Data-A-...-Data-A-P
//            |      |       |       |      |          |
//           E0h*   C2h     C2h     C2h    C2h        C2h
//
//  Byte Rd:  S-DevW-A-AddrH-A-AddrL-A-S-DevR-A-Data-N-P
//  Page Rd:  S-DevW-A-AddrH-A-AddrL-A-S-DevR-A-Data-A-...-Data-N-P
//            |      |       |       | |      |      |  |       |
//           E0h*   C2h     C2h     C2 E0*   88h*  88h* 88h*   88h*
//
//    note:  E0h* means E0h or E2h
//    note:  88h* means 88h or 8Ah
//


//
//  Caller routine for SI8250 as I2C slave
//  ======================================
//  COMMUNICATION PROTOCOL B/N ZiLOG's uC and SI8250:
//
//      ZiLOG uC is Master and SI8250 is Slave.
//
//  ZiLOG writes one byte to location ADDRL in SI8250 slave:
//      note:   "data byte transferred" interrupts happen before the
//              ACK cycle because slave SI8250 generates ACK.
//
//  Byte Wr:  S-DevW-+   -A-AddrL-+  -A-Data-+  -A----P
//                   |    |       |   |      |   |    |
//                   |    |       |   |      |   |    |
//                  28h*->+      08h->+     08h->+   10h*
//
//
//
//  ZiLOG reads one or more bytes from SI8250 slave:
//      note:   "data byte transferred" interrupts happen after the
//              ACK cycle because slave SI8250 generates ACK.
//
//  Byte Rd:  S-DevR-+   -A---Data-A---Data-A---Data-N----P
//                   |    |        |        |        |    |
//                   |    |        |        |        |    |
//                  28h*->+       42h      42h      40h  50h***
//
//
//    note:  28h*   means 28h or 2Ah
//    note:  10h*   means 10h or 12h
//    note:  50h*** means 50h, 52h, 54h or 56h
//
//-------------------------------------------------------------------------
//-------------------------------------------------------------------------
//


#if I2C_ENABLED

/*----------------------------------------------------------------------
 *  i2c_init()
 *
 *  Initialization for the I2C routines and isr.
 *----------------------------------------------------------------------*/
void i2c_init(void)
{
//    printf("\nI2C Init...");

    //----------------------------------------------------------------
    //
    //  SMBus Configuration in SI8250 uC (pages 227, 229)
    //
    //
    //  SMB0DAT sfr is data register
    //      Sends/Receives I2C data and slave addresses
    //
    //----------------------------------------------------------------
    SMB0CF = 0x85; // SMBus Enabled, Slave not inhibited, Timeout enabled, Timer1
    SMB0CN = 0x00; // SMBus Control Register (p.229 of SI8250 uC)
    // Note in slave mode, I2C clk source isn't used ??

    I2C_ISR_DONE  =0;
    I2C_ISR_BLIP1 =0;   I2C_ISR_BLIP0 =0;

    i2c_error_code = 0x00;

    EIP2 &= ~IE2_ESMB0;    /* PSMB0=0, low priority interrupt */
    EIE2 |=  IE2_ESMB0;    /* ESMB0=1, enable I2C interrupts */
}

/*
 *----------------------------------------------------------------------
 *  i2c_isr()
 *
 *  Services all I2C interrupts.
 *  Uses register bank #1 - may not have to ???????????
 *  SMBus Interface's Interrupt Vector is 0x00AB (#21)
 *----------------------------------------------------------------------
 */
void i2c_isr(void) interrupt 21 using 1
{
#if I2C_DEBUG
#if I2C_STATE_DEBUG
#else
    P0_7=0;
#endif
#endif

    i2c_st = SMB0CN & 0xFE;
    switch (i2c_st) {

//////////
////////// Master Case for START condition TXed
//////////              (NOTE: no repeated start TXed condition for SI8250)
//////////
        case I2C_ST_MAS_TX_START_SENT:         // START Condition TXed.
        case I2C_ST_MAS_TX_START_SENT_:        //
            I2C_ISR_BLIP1 =0;   I2C_ISR_BLIP0 =0;
            if (i2c_old_st==I2C_ST_MAS_TX_NACK_RX)
                i2c_retry_count++; // for ACK-polling
            else
                i2c_retry_count = 0x00;
            if (I2C_LAUNCH_SLV_DEVICE_WR) {
                SMB0DAT = i2c_device_addr & ~0x01;
                // I2C_LAUNCH_SLV_DEVICE_WR = 0;
            }
            else {
                SMB0DAT = i2c_device_addr | 0x01;
                if (i2c_data_count == 0x00)
                    i2c_data_count = 0x01;
            }
            STO = 0;
            STA = 0;
            break;

//////////
////////// Master Case for NACK received
//////////
        case I2C_ST_MAS_TX_NACK_RX:  // SlvAddr+W TXed and NACK RXed.
            I2C_ISR_BLIP1 =0;   I2C_ISR_BLIP0 =0;
            if (i2c_old_st==I2C_ST_MAS_TX_START_SENT  ||
                i2c_old_st==I2C_ST_MAS_TX_START_SENT_) {
                if (i2c_retry_count > 0x09) {
                    I2C_ISR_ERROR_EVENT = 1;
                    i2c_error_code |= I2C_E2_ACK_POLL_FAILURE;
                    I2C_ISR_DONE = 1;
                    STA = 0;    // Abort
                    STO = 1;
                }
                else {
                    STA = 1;    // Restart (retry) transfer
                    STO = 0;
                }
            }
            else if (i2c_old_st==0xC2) {  //
                I2C_ISR_ERROR_EVENT = 1;
                i2c_error_code |= I2C_E3_DEVICE_FAILURE;
                I2C_ISR_DONE = 1;
                STA = 0;    // Abort
                STO = 1;
            }
            else {
                I2C_ISR_ERROR_EVENT = 1;  // Halt I2C comm
                i2c_error_code |= I2C_E7_ISR_STATE_ERROR + I2C_E3_DEVICE_FAILURE;
                I2C_ISR_DONE = 1;
                STA = 0;    // Abort
                STO = 1;
            }
            break;



//////////
////////// Master Case for ACK received after address/data TXed.
//////////
        case I2C_ST_MAS_TX_ACK_RX: //(Master) data or address TXed and ACK RXed.
            I2C_LAUNCH_SLV_DEVICE_WR = 0;
            I2C_ISR_BLIP1 =0;   I2C_ISR_BLIP0 =1;

            switch (i2c_old_st) {
                // Checking START condition if ACK=1 or =0 (see SI8250's p.236)
                case I2C_ST_MAS_TX_START_SENT_:
                case I2C_ST_MAS_TX_START_SENT:
                case I2C_ST_MAS_TX_ACK_RX:
                    /* Need to send address bytes? */
                    if (I2C_SLV_DEVICE_ADDR_H) {
                        SMB0DAT = i2c_addr_high;
                        I2C_SLV_DEVICE_ADDR_H = 0;
                            STA = 0;
                            STO = 0;
                    }
                    else if (I2C_SLV_DEVICE_ADDR_L) {
                        SMB0DAT = i2c_addr_low;
                        I2C_SLV_DEVICE_ADDR_L = 0;
                            STA = 0;
                            STO = 0;
                    }
                    else if (I2C_LAUNCH_SLV_DEVICE_RD) {
                        STO = 0;  //Initiate repeated START
                        STA = 1;
                        I2C_LAUNCH_SLV_DEVICE_RD = 0;
                    }
                    /* Send Data Bytes */
                    else {
                        if (i2c_data_count--) {
                            SMB0DAT = *XRAM_ptr++;
                            STA = 0;
                            STO = 0;
                        }
                        else {
                            /* no more data to send */
                            STA = 0;
                            STO = 1;
                            I2C_ISR_BLIP1 =1;    I2C_ISR_BLIP0 =1;
                            I2C_ISR_DONE = 1;
                        }
                    }
                    break;
                default:
                    I2C_ISR_ERROR_EVENT = 1;  // Halt I2C comm
                    i2c_error_code |= I2C_E7_ISR_STATE_ERROR;
                    STA = 0;
                    STO = 1;
                    I2C_ISR_DONE = 1;
                    break;
            }
            break;




//////////
////////// Master Case for data received and a request from sender to be ACKed.
//////////
        case I2C_ST_MAS_RX_ACK_REQD:  //Data RXed, sender waiting for ACK or NACK
        case I2C_ST_MAS_RX_ACK_REQD_:  //
            I2C_ISR_BLIP1 =1;    I2C_ISR_BLIP0 =0;
            switch (i2c_old_st) {
                case I2C_ST_MAS_TX_START_SENT:
                case I2C_ST_MAS_TX_START_SENT_:
                case I2C_ST_MAS_RX_ACK_REQD:
                case I2C_ST_MAS_RX_ACK_REQD_:
                    if (i2c_data_count) {
                        i2c_data_count--;
                        *XRAM_ptr = SMB0DAT;
                        if (i2c_data_count == 0x00) {
                            STA = 0;
                            STO = 1;
                            ACK = 0;
                        }
                        else {
                            XRAM_ptr++;
                            STA = 0;
                            STO = 0;
                            ACK = 1;
                        }
                    }
                    else {
                        I2C_ISR_ERROR_EVENT = 1;  // Halt I2C comm
                        i2c_error_code |= I2C_E7_ISR_STATE_ERROR;
                        STA = 0;
                        STO = 1;
                        ACK = 0;
                        I2C_ISR_DONE = 1;
                    }
                    break;

                default:
                    I2C_ISR_ERROR_EVENT = 1;  // Halt I2C comm
                    i2c_error_code |= I2C_E7_ISR_STATE_ERROR;
                    STA = 0;
                    STO = 1;
                    ACK = 0;
                    I2C_ISR_DONE = 1;
                    break;
            }
            break;


/////////////////////////// Slave Cases ////////////////////////////// Slave Cases /////////////

//////////
////////// Slave address received with a request from MAster sender to be ACKed.
//////////
        case I2C_ST_SLV_RX_STA_ADDR_ACKRQ:   //Slave address RXed, sender waiting for ACK or NACK
        case I2C_ST_SLV_RX_STA_ADDR_ACKRQ_:  //
#if I2C_DEBUG
            I2C_TP24 = 0;  
#endif
            i2c_device_addr = SMB0DAT;
            if (i2c_device_addr & 0x01)
                I2C_MASTER_READS_SI8250 = 1;
            else
                I2C_MASTER_READS_SI8250 = 0;
            i2c_device_addr = i2c_device_addr >> 1;
            if (i2c_device_addr == SI8250_SLAVE_ADDR) {
#if I2C_DEBUG
                I2C_TP31 = 0;  // I2C_ST_SLV_RX_STA_ADDR_ACKRQ and matching slave address
#endif
                STA=0;  STO=0;  ACK=1;
                if (I2C_MASTER_READS_SI8250) {
                    // Send first data byte, starting at last known addr
                    SMB0DAT = i2c_si8250_stat[i2c_si8250_stat_addr];
                    i2c_si8250_stat_addr++;  // auto increment
                    i2c_si8250_stat_addr &= 0x07;  // wrap if needed
                }
                // Else if Write - wait for next BYTE = reg addr
                i2c_data_count = 0;
            }
            else {   // not our slave addr - NAK
                STA=0;  STO=0;  ACK=0;
            }
            break;

//////////
////////// Data received with a request from Master sender to be ACKed.
//////////
        case I2C_ST_SLV_RX_DATA_ACKRQ:   //Slave data RXed, sender waiting for ACK or NACK
        case I2C_ST_SLV_RX_DATA_ACKRQ_:  //
#if I2C_DEBUG
            I2C_TP24 = 0;  
#endif
            if (!I2C_ISR_BLIP1 || !I2C_ISR_BLIP0)  {I2C_ISR_BLIP1 =0; I2C_ISR_BLIP0 =1;}
#if I2C_DEBUG
            I2C_TP23 = 0;  //I2C_ST_SLV_RX_DATA_ACKRQ
#endif
            //
            // Master can write one address byte plus one or more data bytes
            // The first data byte will be written to address location in slave SI8250
            // The next data byte (if there is one) will be written to (address) location in slave.
            //
            if (I2C_MASTER_READS_SI8250 == 0) {  // Write mode
                // First data byte is register addr
                if (i2c_data_count == 0) {
                    i2c_si8250_stat_addr = SMB0DAT;
                    i2c_si8250_stat_addr &= 0x07;  // only 8 locations allowed
                    STA=0;  STO=0;  ACK=1;
                }
                else {  // after that we get register data values
                    if(i2c_si8250_stat_addr <= SI_CTRL_1){  // only write to Reg 0 and 1 
                        i2c_si8250_stat[i2c_si8250_stat_addr] = SMB0DAT;
                        i2c_si8250_stat_addr++;  // autoinc
                        i2c_si8250_stat_addr &= 0x07;  // wrap if needed
                    }
                    STA=0;  STO=0;  ACK=1;
                }
                i2c_data_count++;
            }
            else {  // read mode? shouldn't get here 
                i2c_error_code |= I2C_E7_ISR_STATE_ERROR;
                I2C_ISR_DONE = 1;
                STA=0;  STO=0;  ACK=0;
                I2C_ISR_BLIP1 =1;    I2C_ISR_BLIP0 =1;
            }
            break;

//////////
////////// STOP condition detected while slave is in receiver mode
//////////
        case I2C_ST_SLV_RX_STO:   //STOP condition RXed
        case I2C_ST_SLV_RX_STO_:  //
            // Preserve error indicator (whenever I2C_ISR_BLIP1=1 and I2C_ISR_BLIP0=1)
            if (!I2C_ISR_BLIP1 || !I2C_ISR_BLIP0)  {I2C_ISR_BLIP1 =0; I2C_ISR_BLIP0 =0;}
#if I2C_DEBUG
//            I2C_TP29 = 0;  // I2C_ST_SLV_RX_STO
#endif
            I2C_ISR_DONE = 1;
            STA=0;  STO=0;  ACK=0;
            break;

//////////
////////// Next data byte sent from Slave to Master followed by ACK from Master.
////////// Next data byte sent from Slave to Master followed by no ACK from Master.
//////////
        case I2C_ST_SLV_TX_ACK_RX:   //Slave data TXed followed by ACK received for transmission
        case I2C_ST_SLV_TX_NACK_RX:   //Slave data TXed followed by no ACK received for transmission
            if (I2C_MASTER_READS_SI8250==1) {
                if (!I2C_ISR_BLIP1 || !I2C_ISR_BLIP0)  {I2C_ISR_BLIP1 =1; I2C_ISR_BLIP0 =0;}
#if I2C_DEBUG
                if (i2c_st == I2C_ST_SLV_TX_ACK_RX)     I2C_TP32=0;   // I2C_ST_SLV_TX_ACK_RX
                if (i2c_st == I2C_ST_SLV_TX_NACK_RX)    I2C_TP26=0;   // I2C_ST_SLV_TX_NACK_RX
#endif
                // If master sent ACK after last byte, then send next byte
                if (i2c_st==I2C_ST_SLV_TX_ACK_RX) { 
                    SMB0DAT = i2c_si8250_stat[i2c_si8250_stat_addr];
                    i2c_data_count++;   
                    i2c_si8250_stat_addr++;  // autoinc
                    i2c_si8250_stat_addr &= 0x07;  // wrap if needed
                }
                // Else if Master sent NAK, then stop sending
                STA=0;  STO=0;  ACK=0;
            }
            else {
                i2c_error_code |= I2C_E7_ISR_STATE_ERROR;
                I2C_ISR_DONE = 1;
                STA=0;  STO=0;  ACK=0;
                I2C_ISR_BLIP1 =1;    I2C_ISR_BLIP0 =1;
            }
            break;

//////////
////////// STOP condition detected while slave was in transmitter mode
//////////
        case I2C_ST_SLV_TX_STOA_RX:   //STOP condition while slave is in transmitter mode
        case I2C_ST_SLV_TX_STOB_RX:
        case I2C_ST_SLV_TX_STOC_RX:
        case I2C_ST_SLV_TX_STOD_RX:
            // Preserve error indicator (whenever I2C_ISR_BLIP1=1 and I2C_ISR_BLIP0=1)
            if (!I2C_ISR_BLIP1 || !I2C_ISR_BLIP0)  {I2C_ISR_BLIP1 =0; I2C_ISR_BLIP0 =0;}
            I2C_ISR_DONE = 1;
            STA=0;  STO=0;  ACK=0;
            break;

//////////
////////// I2C bus error condition.
//////////      SI8250 slave will not reschedule a failed transfer.
//////////
        case I2C_ST_SLV_RX_STA_ADDR_ACKRQ_MLA :
        case I2C_ST_SLV_RX_STA_ADDR_ACKRQ_MLA_:
        case I2C_ST_SLV_RX_DATA_ACKRQ_MLA     :
        case I2C_ST_SLV_RX_DATA_ACKRQ_MLA_    :
            i2c_error_code |= I2C_E2_ACK_POLL_FAILURE;
            I2C_ISR_ERROR_EVENT = 1;  // Halt I2C comm
            i2c_error_code |= I2C_E7_ISR_STATE_ERROR;
            I2C_ISR_DONE = 1;
            STA=0;  STO=0;  ACK=0;
            I2C_ISR_BLIP1 =1;    I2C_ISR_BLIP0 =1;
            break;
        case I2C_ST_SLV_TX_ERROR_RX           :
        case I2C_ST_SLV_TX_ERROR_RX_          :
            i2c_error_code |= I2C_E3_DEVICE_FAILURE;
        case I2C_ST_SLV_RX_STA_REPEAT_MLA     :
        case I2C_ST_SLV_RX_STA_REPEAT_MLA_    :
        case I2C_ST_SLV_RX_STO_ATTEMPT_MLA    :
        case I2C_ST_SLV_RX_STO_ATTEMPT_MLA_   :
        case I2C_ST_SLV_RX_STO_MLA            :
        case I2C_ST_SLV_RX_STO_MLA_           :
            I2C_ISR_ERROR_EVENT = 1;  // Halt I2C comm
            i2c_error_code |= I2C_E7_ISR_STATE_ERROR;
            I2C_ISR_DONE = 1;
            STA=0;  STO=0;  ACK=0;
            I2C_ISR_BLIP1 =1;    I2C_ISR_BLIP0 =1;
            break;
    }
    i2c_old_st = i2c_st;

    SI = 0;                 // Clearing I2C interrupt.

#if I2C_DEBUG
    /* Test Points for I2C debugging */

    I2C_TP23  = 1;
    I2C_TP24  = 1;
    I2C_TPC2D = 1;
    I2C_TP32  = 1;
    I2C_TP31  = 1;
//    I2C_TP29  = 1;
    I2C_TP26  = 1;
#if I2C_STATE_DEBUG
  //P0_7 = I2C_ISR_BLIP1;
  //P0_6 = I2C_ISR_BLIP0;
#else
    P0_7=1;
#endif
#endif
}


#if I2C_EEPROM_ENB
/* Wait until done */
BYTE i2c_wait_done(void)
{
    BYTE tick;

    tick = (BYTE)timer;
    while (!I2C_ISR_DONE) {
        if((BYTE)timer - tick > 10){  /* 100msec */
            return(1);  /* timeout */
        }
    }
    return(0);  /* success */
}


/*
 |--------------------------------------------------------------------
 |  EE_WRITE()  - write value to EEPROM
 |
 |  Write one 2-byte integer value to EEPROM
 |  The caller of ee_write() must have already written the
 |  new value into the config[] array.
 |
 |  Steps:
 |    a) read data from eeprom
 |    b) if data is different from new value, write to eeprom
 |    c) read back eeprom and check if its data matches the new value
 |--------------------------------------------------------------------
 */
BYTE ee_write(BYTE addr, int val)
{
//    printf("\nEE_WR addr:%bd val:%d", addr, val);

    /* only do write if needed */
    if(config[addr] != val){

        config[addr] = val;

        /* write 2-byte value to EEPROM */
        SFRPAGE = 0;
        i2c_error_code = 0;
        i2c_device_addr = DEVICE_ADDRESS_24LC64;
        I2C_SLV_DEVICE_ADDR_L = 1;  // 24LC64 uses a 10-bit addr
        I2C_SLV_DEVICE_ADDR_H = 1;
        i2c_data_count = 2;  /* 2 bytes per value */
        I2C_ISR_BLIP1 =0;    I2C_ISR_BLIP0 =0;
        I2C_LAUNCH_SLV_DEVICE_WR = 1;
        I2C_LAUNCH_SLV_DEVICE_RD = 0;
        i2c_addr_high = 0x00;      // 1 left-shift for BYTE->INTEGER
        if (addr & 0x80)
            i2c_addr_high = 0x01;
        i2c_addr_low = addr << 1;
        XRAM_ptr = (BYTE xdata *) &config[addr];
        I2C_ISR_DONE = 0;
        STA = 1;
        /* wait for state machine to finish */
        if(i2c_wait_done() != 0){
            printf("\nI2C Timeout");
            goto ee_wr_err;
        }
        if (I2C_ISR_ERROR_EVENT) {
            goto ee_wr_err;
        }

        /* Delay 10msec to allow EEPROM write to complete */
        /* *** Need to change this to do proper ACK polling instead! *** */
        delay(2);

        /* Read data back from EEPROM to verify */
        if(ee_read(addr, 1) != 0)
            goto ee_wr_err;
        if(config[addr] != val){
            i2c_error_code |= I2C_E4_EE_WRITE_VERIFY_ERR;
            goto ee_wr_err;
        }
    }

    return(0);  /* success */

ee_wr_err:
    config[addr] = 0xFF;  /* don't know what's really there */
    return(i2c_error_code);
}



/*
 |--------------------------------------------------------------------
 |  EE_READ()  - block read values from EEPROM
 |
 |  Read specified number of 2-byte integer values from EEPROM into
 |  config[] array.
 |
 |--------------------------------------------------------------------
 */
BYTE ee_read(
    BYTE addr,    /* starting config[] index */
    WORD cnt      /* number of values to read */
    )
{

//    printf("\nEE_RD addr:%bd cnt:%d", addr, cnt);
    if(cnt > CONFIG_SIZE)
        cnt = CONFIG_SIZE;   /* largest size currently supported */

    i2c_error_code = 0;
    i2c_device_addr = DEVICE_ADDRESS_24LC64;
    I2C_SLV_DEVICE_ADDR_L = 1;  // 24LC64 uses a 10-bit addr
    I2C_SLV_DEVICE_ADDR_H = 1;  // send both low & high addr bytes
    I2C_LAUNCH_SLV_DEVICE_WR = 1;
    I2C_LAUNCH_SLV_DEVICE_RD = 1;

    SFRPAGE = 0;
    while(cnt > 0){  /* repeat until all values read (or error) */
        //
        // Read data from eeprom (eeprom[addr++]) into config[addr++]
        //

        /* how many BYTES to read this pass... */
        if(cnt >= 16)  /* 16 words or more left */
            i2c_data_count  = 32;  /* read 32 bytes */
        else
            i2c_data_count = cnt << 1;  /* bytes to read */

        I2C_ISR_BLIP1 =0;    I2C_ISR_BLIP0 =0;

        /* setup eeprom addr bytes - (currently support only 8-bit addr) */
        i2c_addr_high = 0x00;       // Since BYTE->INTEGER
        if (addr & 0x80)            // i2c_addr = 2 * addr
            i2c_addr_high = 0x01;
        i2c_addr_low = addr << 1;

        XRAM_ptr = (BYTE xdata *)&config[addr];

        /* where to store bytes... */
        I2C_ISR_DONE = 0;
        STA = 1;      /* start i2c reads */

        /* wait for state machine to finish */
        if(i2c_wait_done() != 0){
            printf("\nI2C Timeout");
            return(0xFF);
        }
        if (I2C_ISR_ERROR_EVENT)
            return(i2c_error_code);

        if(cnt >= 16){
            addr += 16;
            cnt -= 16;
        }
        else{
            cnt = 0;
        }
    }
    return(0x00);
}

#endif /*  I2C_EEPROM_ENB  */

#if I2C_PCF8574_ENB
/*
|-----------------------------------------------------
|  I2C_PCF8274_WR() - write to PCF8574 I/O port
|-----------------------------------------------------
*/
BYTE i2c_pcf8574_wr(BYTE data_val){

  //printf("\ni2c_pcf8574_wr: %02bX", data_val);

    i2c_val = data_val;

    /* Setup I2C Interrupt routine values */
    i2c_error_code = 0;
    i2c_device_addr = PCF8574_SLAVE_ADDR;
    I2C_SLV_DEVICE_ADDR_L = 0;  // no 1st Addr byte
    I2C_SLV_DEVICE_ADDR_H = 0;  // no 2nd addr byte
    i2c_data_count = 1;  /* 1 bytes per value */
    I2C_ISR_BLIP1 =0;    I2C_ISR_BLIP0 =0;
    I2C_LAUNCH_SLV_DEVICE_WR = 1;
    I2C_LAUNCH_SLV_DEVICE_RD = 0;

    XRAM_ptr = (BYTE xdata *) &i2c_val;   /* Ptr to data array to send */
    I2C_ISR_DONE = 0;
    STA = 1;  /* Start Xfer */
    /* wait for state machine to finish */
    if(i2c_wait_done() != 0){
        printf("\nI2C Timeout");
        return(0xFF);  /* fail */
    }
    if (I2C_ISR_ERROR_EVENT) {
        return(i2c_error_code);  /* fail */
    }

#if 0   // old logic
    i2c_start();
    if(i2c_wr(PCF8574_SLAVE_ADDR)){
        i2c_stop();     /* no ACK - fail */
        return(0xFF);
    }
    if(i2c_wr(data_val)){
        i2c_stop();     /* no ACK - fail */
        return(0xFF);
    }
    i2c_stop();
#endif

    return(0);  /* success */
}

#endif /* I2C_PCF8574_ENB */


#if I2C_LP3943_ENB
/*
|-----------------------------------------------------
|  I2C_LP3943_WR() - write to LC3943 display driver
|-----------------------------------------------------
*/
BYTE i2c_lp3943_wr(BYTE reg_addr, BYTE data_val) {

  //printf("\ni2c_lp3943_wr: %02bX", data_val);

    i2c_val = data_val;
    if (reg_addr & 0xF0)
        i2c_device_addr = LP3943_SLAVE_ADDR1;
    else
        i2c_device_addr = LP3943_SLAVE_ADDR0;
    i2c_addr_low = reg_addr & 0x0F;

    /* Setup I2C Interrupt routine values */
    i2c_error_code = 0;
    I2C_SLV_DEVICE_ADDR_L = 1;  // Address (1-byte) of LP3943 register to be accessed
    I2C_SLV_DEVICE_ADDR_H = 0;  //
    i2c_data_count = 1;  /* 1 bytes per value */
    I2C_ISR_BLIP1 =0;    I2C_ISR_BLIP0 =0;
    I2C_LAUNCH_SLV_DEVICE_WR = 1;
    I2C_LAUNCH_SLV_DEVICE_RD = 0;

    XRAM_ptr = (BYTE xdata *) &i2c_val;   /* Ptr to data array to send */
    I2C_ISR_DONE = 0;
    STA = 1;  /* Start Xfer */
    /* wait for state machine to finish */
    if(i2c_wait_done() != 0){
        printf("\nI2C Timeout");
        return(0xFF);  /* fail */
    }
    if (I2C_ISR_ERROR_EVENT) {
        return(i2c_error_code);  /* fail */
    }

#if 0   // old logic
    i2c_start();
    if(i2c_wr(PCF8574_SLAVE_ADDR)){
        i2c_stop();     /* no ACK - fail */
        return(0xFF);
    }
    if(i2c_wr(data_val)){
        i2c_stop();     /* no ACK - fail */
        return(0xFF);
    }
    i2c_stop();
#endif

    return(0);  /* success */
}

#endif /* I2C_LP3943_ENB */


#endif /* I2C_ENABLED */