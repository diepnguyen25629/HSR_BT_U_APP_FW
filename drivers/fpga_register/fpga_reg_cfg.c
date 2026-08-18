#include "fpga_reg_cfg.h"
#include "FPGA_registers.h"
#include "xil_io.h"

void fpga_reg_initialize(void)
{
	Xil_AssertVoid(FPGA_REGISTERS_Reg_SelfTest((void *)FPGA_REGISTER_ADDR) == XST_SUCCESS);
}

void fpga_reg_write(u8 addr, u32 data)
{
	FPGA_REGISTERS_mWriteReg(FPGA_REGISTER_ADDR, addr, data);
}

u32 fpga_reg_read(u8 addr)
{
	return (u32)FPGA_REGISTERS_mReadReg(FPGA_REGISTER_ADDR, addr);
}

u32 get_single_strobe_width(void)
{
	u32 low_delay, high_delay, width;
	low_delay = fpga_reg_read(FPGA_SSLOWDELAY);
	high_delay = fpga_reg_read(FPGA_SSHIGHDELAY);
	width = low_delay - high_delay;
	return width;
}

void set_single_strobe_pulse_delay(u32 pulse_delay)
{
	u32 high_delay, low_delay, width;
	high_delay = fpga_reg_read(FPGA_SSHIGHDELAY);
	low_delay = fpga_reg_read(FPGA_SSLOWDELAY);
	width = low_delay - high_delay;
	fpga_reg_write(FPGA_SSHIGHDELAY, pulse_delay);
	fpga_reg_write(FPGA_SSLOWDELAY, pulse_delay + width);
}

void set_single_strobe_width(u32 width)
{
	u32 high_delay, low_delay;
	high_delay = fpga_reg_read(FPGA_SSHIGHDELAY);
	low_delay = width + high_delay;
	fpga_reg_write(FPGA_SSLOWDELAY, low_delay);
}
