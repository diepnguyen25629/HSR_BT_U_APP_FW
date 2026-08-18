#ifndef FLASH_APP_H_
#define FLASH_APP_H_

/*
 * ID for Parameter configuration
 */
#define ID_SERIAL_NUMBER "serial_number"

#define ID_WAVELENGTH_COEFF1 "wavelength_1"
#define ID_WAVELENGTH_COEFF2 "wavelength_2"
#define ID_WAVELENGTH_COEFF3 "wavelength_3"
#define ID_WAVELENGTH_COEFF4 "wavelength_4"

#define ID_NONLINEAR_COEFF1 "nonlinear_1"
#define ID_NONLINEAR_COEFF2 "nonlinear_2"
#define ID_NONLINEAR_COEFF3 "nonlinear_3"
#define ID_NONLINEAR_COEFF4 "nonlinear_4"
#define ID_NONLINEAR_COEFF5 "nonlinear_5"
#define ID_NONLINEAR_COEFF6 "nonlinear_6"
#define ID_NONLINEAR_COEFF7 "nonlinear_7"
#define ID_NONLINEAR_COEFF8 "nonlinear_8"

#define ID_STRAYLIGHT_COEFF1 "straylight_1"
#define ID_STRAYLIGHT_COEFF2 "straylight_2"

#define ID_BOOTMODE "boot_mode"

#define ID_SPICLK_CONFIGURE            "spiclk_config"
#define ID_I2CCLK_CONFIGURE            "i2cclk_config"
#define ID_DEVICE_ALIAS                "deice_alias"
#define ID_SLIT_WIDTH                  "slit_width"
#define ID_BENCH_GRATING_DESC          "bench_grating"
#define ID_BENCH_FILTER_DESC           "bench_filter"
#define ID_BENCH_COATING_DESC          "bench_coating"
#define ID_DETECTOR_SERIAL_NUMBER      "detector"
#define ID_FPGA_FINISHED_LOAD_FIRMWARE "fpga_load_firm"

#define ID_USER_STRING_SLOT1 "user_string_1"
#define ID_USER_STRING_SLOT2 "user_string_2"
#define ID_USER_STRING_SLOT3 "user_string_3"
#define ID_USER_STRING_SLOT4 "user_string_4"

#define ID_RS232_BAUDRATE    "rs232_baudrate"
#define ID_RS232_HW_FLOW_CTL "rs232_flow_ctl"

/*
 * ID for OTA value
 */
#define ID_OTA_VALUE "ota_value"

int flash_init(void);
int flash_set(const char *key, const void *data, size_t len);
size_t flash_get(const char *key, void *out_buf, size_t buf_size);
int flash_delete(const char *key);
int flash_get_len(const char *key);

#endif /* FLASH_H_ */
