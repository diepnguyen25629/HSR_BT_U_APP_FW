#ifndef IIC_H_
#define IIC_H_

#include <xparameters.h>

#define IIC_NUM_BUS 1

#define IIC_BASE_0    XPAR_EXTERNAL_CONTROLLER_AXI_IIC_TOP_0_BASEADDR
#define IIC_INTC_ID_0 XPAR_MICROBLAZE_0_AXI_INTC_EXTERNAL_CONTROLLER_AXI_IIC_TOP_0_IRQ_INTR

struct iic_dev {
	u32 base_addr;
	u8 intr_id;
	u32 freq;
	/* Flags set by ISR, cleared by iic_wait() after read */
	volatile u8 flag_tx_done;
	volatile u8 flag_rx_done;
	volatile u8 flag_bus_idle;
	volatile u8 flag_error;
};

extern struct iic_dev iic_bus[IIC_NUM_BUS];

void iic_init(struct iic_dev *dev);
void iic_ext_init(void);
int iic_set_scl_freq(struct iic_dev *dev, u32 freq_hz);
int iic_master_send(struct iic_dev *dev, u8 slave_addr, const u8 *buf, u32 len);
int iic_master_recv(struct iic_dev *dev, u8 slave_addr, u8 *buf, u32 len);
u8 iic_get_num_bus(void);

#endif /* IIC_H_ */
