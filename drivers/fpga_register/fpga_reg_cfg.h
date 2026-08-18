#ifndef _FPGA_REG_CFG_H_
#define _FPGA_REG_CFG_H_

#include "xil_types.h"
#include "FPGA_registers.h"
#include "xparameters.h"

#define FPGA_REGISTER_ADDR XPAR_DEVICE_CONTROLLER_FPGA_REGISTERS_0_S00_AXI_BASEADDR
//#define FPGA_REGISTER_ADDR 0x44A30000

/* ==========================================================================
 * FPGA REGISTERS
 * ========================================================================== */

#define FPGA_VERSION               0x04
#define FPGA_CONTPERIOD            0x08
#define FPGA_CONTWIDTH             0x0C
#define FPGA_INTEGTIME             0x10
#define FPGA_ACQUIDELAY            0x28
#define FPGA_TRIGGERMODE           0x2C
#define FPGA_SSHIGHDELAY           0x38
#define FPGA_SSLOWDELAY            0x3C
#define FPGA_LAMPENABLE            0x40
#define FPGA_GPIO_ENABLE_VECTOR    0x48
#define FPGA_GPIO_VALUE_VECTOR_OUT 0x50
#define FPGA_GPIO_VALUE_VECTOR_IN  0x54

#define FPGA_SPECCOUNT      0xC8
#define FPGA_READ_SPEC_EN   0xD0
#define FPGA_TICKCOUNT_HIGH 0xD4
#define FPGA_TICKCOUNT_LOW  0xD8
#define FPGA_DELAY_RD_EN    0xDC

#define FPGA_SINGLE_STROBE_EN 0xE0
#define FPGA_CON_STROBE_EN    0xE4
#define FPGA_ISBUFFEREMPTY    0xE8
#define FPGA_BUFFER_SIZE      0xEC
#define FPGA_CLR_ALLBUFFER    0xF0

#define FPGA_RM_SPEC 0xF4

#define FPGA_NUM_SPEC 0xF8
#define FPGA_STATUS   0xFC

#define FPGA_OFFSET_LEVEL     FPGA_REGISTERS_S00_AXI_SLV_REG0_OFFSET
#define FPGA_SATURATION_LEVEL FPGA_REGISTERS_S00_AXI_SLV_REG0_OFFSET
/*
#define FPGA_RD_ADDR
FPGA_REGISTERS_S00_AXI_SLV_REG19_OFFSET
*/

#define GET_SPECTRUM      1
#define STOP_GET_SPECTRUM 0

/*For FPGA_STATUS REG*/
#define DEVICE_IDLE_STATE         1
#define ACQUIRE_SPECTRA_INTO_BUFF 0

/*For FPGA_CLR_ALLBUFFER REG*/
#define CLR_ALLBUFFER_ON  1
#define CLR_ALLBUFFER_OFF 0

/*for FPGA_INTEGTIME REG*/
#define INTEGRATION_TIME_MINIMUM   1000
#define INTEGRATION_TIME_MAXIMUM   3600000000U
#define INTEGRATION_TIME_INCREMENT 1000

/*for FPGA_ACQUIDELAY REG*/
#define ACQUISITION_DELAY_MINIMUM   0
#define ACQUISITION_DELAY_MAXIMUM   1360
#define ACQUISITION_DELAY_INCREMENT 1

/*for FPGA_SSLOWDELAY and FPGA_SSHIGHDELAY REGS*/
#define SINGLE_STROBE_DELAY_MIN   0
#define SINGLE_STROBE_DELAY_MAX   65000000U
#define SINGLE_STROBE_DELAY_INCRE 1

/*For FPGA_Continuous strobe mode */
#define COUTINUOUS_STROBE_PERIOD_MIN   1
#define COUTINUOUS_STROBE_PERIOD_MAX   65000000U
#define COUTINUOUS_STROBE_PERIOD_INCRE 1
/*Pixel number*/
#define PIXEL_NUMBER                   2048

/*Define maximum and minimum buffer due to hardware limitation*/
#define MAX_BUFFER 7500
#define MIN_BUFFER 1

#define NUMB_RD_SPEC 1

void fpga_reg_initialize(void);
void fpga_reg_write(u8 addr, u32 data);
u32 fpga_reg_read(u8 addr);
u32 get_single_strobe_width(void);
void set_single_strobe_pulse_delay(u32 pulse_delay);
void set_single_strobe_width(u32 width);

#endif
