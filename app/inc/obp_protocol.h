#ifndef PROTOCOL_H_
#define PROTOCOL_H_

#include "xil_types.h"
#include "fpga_register/fpga_reg_cfg.h"
#include <stdint.h>
#include "ievent.h"
#include "xparameters.h"

#define MAX(a, b)          ((a) > (b)) ? (a) : (b)
#define MIN(a, b)          ((a) < (b)) ? (a) : (b)
#define CLAMP(x, min, max) (MIN(MAX((x), (min)), (max)))

/*HSR_BT_U system parameters */
#define PROTOCOL_DEFAULT_PROTOCOL_VERSION   0x1100
#define PROTOCOL_SERIAL_NUMBER_LEN          16
#define PROTOCOL_HARDWARE_VERSION           0x02
#define PROTOCOL_FIRMWARE_VERSION           0x1009
#define PROTOCOL_NUMBER_OF_AVAILABLE_STRING 4
#define PROTOCOL_MAX_STRING_LEN             64
#define PROTOCOL_DEVICE_ALIAS_LEN           16

/*HSR_BT_U frame*/
#define OCT_REQUEST_MAX_SIZE 1280

/*For temperature sensor */
#define PROTOCOL_TEMP_SENSOR_COUNT 4

#define PROTOCOL_NUM_WAVELENGTH_COEFF 4
#define PROTOCOL_NUM_NON_LINEAR_COEFF 8
#define PROTOCOL_NUM_STRAYLIGHT_COEFF 2

#define PROTOCOL_HEADER_LEN      40
#define PROTOCOL_BYTE_REMAIN_LEN 4
#define PROTOCOL_CHECKSUM_LEN    16
#define PROTOCOL_FOOTER_LEN      4
#define PROTOCOL_END_LEN         (PROTOCOL_CHECKSUM_LEN + PROTOCOL_FOOTER_LEN)
#define PROTOCOL_MIN_BYTE_REMAIN PROTOCOL_END_LEN
#define PROTOCOL_MIN_LEN         (PROTOCOL_HEADER_LEN + PROTOCOL_BYTE_REMAIN_LEN + PROTOCOL_END_LEN)
#define PROTOCOL_META_LEN        32

#define PROTOCOL_TX_MAX_LEN (PROTOCOL_MIN_LEN + PIXEL_NUMBER * 4 + PROTOCOL_META_LEN)
#define PROTOCOL_RX_MAX_LEN 2048

/* The previous command completed successfully */
#define OBP_ERRNO_SUCCESS                0
/* The protocol number in the previous message header is not supported */
#define OBP_ERRNO_BAD_PROTOCOL           1
/* The message type in the previous message header was not recognized */
#define OBP_ERRNO_BAD_MSG_TYPE           2
/* The last message was rejected because the provided checksum and the checksum computed from the
 * message did not match. */
#define OBP_ERRNO_BAD_CHECKSUM           3
/* The number of bytes remaining after the message header is larger than the device can buffer and
 * process */
#define OBP_ERRNO_MSG_TO_LARGE           4
/* The number of bytes for the payload do not match what is expected for the given message type.
 * Note that this usually means that the payload was too short */
#define OBP_ERRNO_INVALID_PAYLOAD_LENGTH 5
/* The parameter(s) encoded in the payload are invalid for the message type. This might mean that an
 * input value was out of range */
#define OBP_ERRNO_INVALID_PAYLOAD        6
/* The device is not in the correct state to process the message. Some message types may require
 * certain configuration commands to be sent first. This could also indicate that the device is busy
 * executing previously queued requests and is not yet able to accept more */
#define OBP_ERRNO_DEVICE_BUSY            7
/* The type of checksum specified in the last message header is not supported */
#define OBP_ERRNO_UNKNOWN_CHECKSUM_TYPE  8
/* The device has spontaneously reset. This may be due to a watchdog timer. Note that this may not
 * be reliably generated due to the nature of the error, and may only be receivable over certain
 * stateless buses (e.g. RS232) */
#define OBP_ERRNO_DEVICE_RESET           9
/* Requests have come from too many different communication buses. The device may map parser
 * instances to each bus that is used, and there may be a finite number of these available */
#define OBP_ERRNO_TOO_MANY_BUSES         10
/* The device was unable to allocate enough memory to complete the request. It may be possible for
 * the request to succeed if retried, or other parallel requests should be stopped */
#define OBP_ERRNO_OUT_OF_MEMORY          11
/* The message type is valid and recognized, but the requested information is not stored on the
 * device. For instance, this may occur if attempting to read the serial number from a device when
 * one has not yet been programmed */
#define OBP_ERRNO_VALUE_NOT_FOUND        12
/* The message type is valid, but the device was unable to complete the request due to some
 * internal problem */
#define OBP_ERRNO_DEVICE_FAULT           13
/* The previous message did not end with the expected footer block */
#define OBP_ERRNO_BAD_FOOTER             14
/* The previously requested data cannot be provided because the device was forced to abort the
 * request */
#define OBP_ERRNO_REQUEST_INTERRUPTED    15
/* Some sort of communication error occurred */
#define OBP_ERRNO_IO_ERROR               16
/* The encrypted payload in the previous message could not be decrypted. This may occur when
 * reprogramming the device using an encrypted firmware file */
#define OBP_ERRNO_BAD_CIPHER             100
/* The previously sent firmware message was not formatted correctly */
#define OBP_ERRNO_BAD_FIRMWARE           101
/* The size of a data packet within a message was incorrect. This only applies to blocks within a
 * firmware update message */
#define OBP_ERRNO_INCORRECT_PKT_LEN      102
/* The provided firmware file is not compatible with this revision of the hardware */
#define OBP_ERRNO_WRONG_HW_REVISION      103
/* The provided firmware file is not compatible with the nonvolatile memory map of the device */
#define OBP_ERRNO_WRONG_FW_REVISION      104
/* Used only inside a device. This indicates that the previous message was already replied to, so
 * no further ACK/NACK is required */
#define OBP_ERRNO_PROCEED                254
/* Used only inside a device. This indicates that the previous message will be processed
 * asynchronously, so the parser should not send an ACK/NACK at this time */
#define OBP_ERRNO_DEFERRED               255

/* Indicates the message is a response to a previous message  */
#define OBP_FLAG_RESPONSE            BIT(0)
/* Indicates the message is an acknowledgment of a previous message */
#define OBP_FLAG_ACK                 BIT(1)
/* Requests that an acknowledgment be sent after the message is processed */
#define OBP_FLAG_ACK_REQUESTED       BIT(2)
/* Indicates that the last message was not processed due to an error */
#define OBP_FLAG_NACK                BIT(3)
/* Indicates that a device error occurred during the last request */
#define OBP_FLAG_EXCEPTION           BIT(4)
/* Indicates that the protocol number used on the previous request is deprecated */
#define OBP_FLAG_PROTOCOL_DEPRECATED BIT(5)
/* Indicates that the message type used on the previous request is deprecated */
#define OBP_FLAG_MESSAGE_DEPRECATED  BIT(6)

/*
 * ============================================================================
 * OBP Message Types
 * ============================================================================
 */

/* --- Reset Messages --- */
#define OBP_MSG_RESET_DEVICE          0x00000000
#define OBP_MSG_RESET_DEVICE_DEFAULTS 0x00000001

/* --- Revision Information Messages --- */
#define OBP_MSG_GET_HW_REVISION      0x00000080
#define OBP_MSG_GET_FW_REVISION      0x00000090
#define OBP_MSG_GET_FPGA_FW_REVISION 0x00000091

/* --- Device Identification Messages --- */
#define OBP_MSG_GET_SERIAL_NUMBER         0x00000100
#define OBP_MSG_GET_SERIAL_NUMBER_MAX_LEN 0x00000101
#define OBP_MSG_SET_SERIAL_NUMBER         0x00000110
#define OBP_MSG_GET_DEVICE_ALIAS          0x00000200
#define OBP_MSG_GET_DEVICE_ALIAS_MAX_LEN  0x00000201
#define OBP_MSG_SET_DEVICE_ALIAS          0x00000210
#define OBP_MSG_GET_ORIGINAL_DEV_STRING   0x00000E11

/* --- User Storage Messages --- */
#define OBP_MSG_GET_NUM_USER_STRINGS    0x00000300
#define OBP_MSG_GET_USER_STRING_MAX_LEN 0x00000301
#define OBP_MSG_GET_USER_STRING         0x00000302
#define OBP_MSG_SET_USER_STRING         0x00000310

/* --- RS232 Configuration Messages --- */
#define OBP_MSG_GET_RS232_BAUD               0x00000800
#define OBP_MSG_GET_RS232_FLOW_CONTROL_MODE  0x00000804
#define OBP_MSG_SET_RS232_BAUD               0x00000810
#define OBP_MSG_SET_RS232_FLOW_CONTROL_MODE  0x00000814
#define OBP_MSG_SAVE_RS232_SETTING           0x000008F0

/* --- Status LED Message --- */
#define OBP_MSG_SET_USER_LED_PATTERN 0x00001010

/* --- Firmware Reprogramming Messages --- */
#define OBP_MSG_MCU_DFU_MODE_CMD  0x000FFF00
#define OBP_MSG_FPGA_DFU_MODE_CMD 0x000FFF0B

/* --- General Message --- */
#define OBP_MSG_ABORT_ACQUISITION 0x00100000

/* --- Buffering Messages --- */
#define OBP_MSG_GET_MAX_BUFFER_SIZE     0x00100820
#define OBP_MSG_GET_CURRENT_BUFFER_SIZE 0x00100822
#define OBP_MSG_CLEAR_BUFFERED_SPECTRA  0x00100830
#define OBP_MSG_REMOVE_OLDEST_SPECTRA   0x00100831
#define OBP_MSG_SET_CURRENT_BUFFER_SIZE 0x00100832

/* --- Spectral Acquisition Control Messages --- */
#define OBP_MSG_GET_BUFFERED_SPECTRA_COUNT 0x00100900
#define OBP_MSG_ACQUIRE_SPECTRA             0x00100902
#define OBP_MSG_GET_DEVICE_STATUS           0x00100908

/* --- Buffered Spectrum Retrieval Message --- */
#define OBP_MSG_GET_BUFFERED_SPECTRUM_WITH_META 0x00100928

/* --- Integration Time Messages --- */
#define OBP_MSG_GET_INTEGRATION_TIME      0x00110000
#define OBP_MSG_GET_MIN_INTEGRATION_TIME  0x00110001
#define OBP_MSG_GET_MAX_INTEGRATION_TIME  0x00110002
#define OBP_MSG_GET_INTEGRATION_TIME_STEP 0x00110003
#define OBP_MSG_SET_INTEGRATION_TIME      0x00110010

/* --- Triggering Messages --- */
#define OBP_MSG_GET_TRIGGER_MODE 0x00110100
#define OBP_MSG_SET_TRIGGER_MODE 0x00110110

/* --- Other Acquisition Parameter Messages --- */
#define OBP_MSG_GET_LAMP_ENABLE      0x00110400
#define OBP_MSG_SET_LAMP_ENABLE      0x00110410
#define OBP_MSG_GET_ACQ_DELAY        0x00110500
#define OBP_MSG_GET_MIN_ACQ_DELAY    0x00110501
#define OBP_MSG_GET_MAX_ACQ_DELAY    0x00110502
#define OBP_MSG_GET_ACQ_DELAY_STEP   0x00110503
#define OBP_MSG_SET_ACQ_DELAY        0x00110510
#define OBP_MSG_GET_NUMBER_OF_PIXELS 0x00110220

/* --- Wavelength Calibration Messages --- */
#define OBP_MSG_GET_WL_COEFF_COUNT 0x00180100
#define OBP_MSG_GET_WL_COEFF       0x00180101
#define OBP_MSG_SET_WL_COEFF       0x00180111

/* --- Nonlinearity Correction Calibration Messages --- */
#define OBP_MSG_GET_NL_COEFF_COUNT 0x00181100
#define OBP_MSG_GET_NL_COEFF       0x00181101
#define OBP_MSG_SET_NL_COEFF       0x00181111

/* --- Irradiance Calibration Messages --- */
#define OBP_MSG_GET_IRRADIANCE_FACTORS             0x00182001
#define OBP_MSG_GET_NUM_CALIB_FACTORS               0x00182002
#define OBP_MSG_GET_IRRADIANCE_COLLECTION_AREA      0x00182003
#define OBP_MSG_SET_IRRADIANCE_FACTORS_ALL_PIXELS   0x00182011
#define OBP_MSG_SET_IRRADIANCE_COLLECTION_AREA      0x00182013

/* --- Stray Light Coefficient Messages --- */
#define OBP_MSG_GET_SL_COEFF_COUNT 0x00183100
#define OBP_MSG_GET_SL_COEFF       0x00183101
#define OBP_MSG_SET_SL_COEFF       0x00183111

/* --- Optical Bench Description Messages --- */
#define OBP_MSG_GET_SLIT_WIDTH              0x001B0200
#define OBP_MSG_SET_SLIT_WIDTH              0x001B0210
#define OBP_MSG_GET_BENCH_GRATING_DESCRIP   0x001B0400
#define OBP_MSG_SET_BENCH_GRATING_DESCRIP   0x001B0410
#define OBP_MSG_GET_BENCH_FILTER_DESCRIP    0x001B0500
#define OBP_MSG_SET_BENCH_FILTER_DESCRIP    0x001B0510
#define OBP_MSG_GET_BENCH_COATING_DESC      0x001B0600
#define OBP_MSG_SET_BENCH_COATING_DESC      0x001B0610
#define OBP_MSG_GET_DETECTOR_SERIAL_NUM     0x001B0700
#define OBP_MSG_SET_DETECTOR_SERIAL_NUM     0x001B0710

/* --- General Purpose I/O (GPIO) Messages --- */
#define OBP_MSG_GET_GPIO_PIN_COUNT     0x00200000
#define OBP_MSG_GET_GPIO_OUTPUT_ENABLE 0x00200100
#define OBP_MSG_SET_GPIO_OUTPUT_ENABLE 0x00200110
#define OBP_MSG_GET_GPIO_VALUE         0x00200300
#define OBP_MSG_SET_GPIO_VALUE         0x00200310

/* --- Single Strobe Messages --- */
#define OBP_MSG_GET_SS_PULSE_DELAY      0x00300000
#define OBP_MSG_GET_SS_PULSE_WIDTH      0x00300001
#define OBP_MSG_GET_SS_ENABLE           0x00300002
#define OBP_MSG_GET_SS_MIN_PULSE_DELAY  0x00300003
#define OBP_MSG_GET_SS_MAX_PULSE_DELAY  0x00300004
#define OBP_MSG_GET_SS_PULSE_DELAY_STEP 0x00300005
#define OBP_MSG_SET_SS_PULSE_DELAY      0x00300010
#define OBP_MSG_SET_SS_PULSE_WIDTH      0x00300011
#define OBP_MSG_SET_SS_ENABLE           0x00300012

/* --- Continuous Strobe Messages --- */
#define OBP_MSG_GET_CS_PERIOD     0x00310000
#define OBP_MSG_GET_CS_ENABLE     0x00310001
#define OBP_MSG_GET_CS_MIN_PERIOD 0x00310002
#define OBP_MSG_GET_CS_MAX_PERIOD 0x00310003
#define OBP_MSG_GET_CS_STEP_SIZE  0x00310004
#define OBP_MSG_GET_CS_WIDTH      0x00310005
#define OBP_MSG_SET_CS_PERIOD     0x00310010
#define OBP_MSG_SET_CS_ENABLE     0x00310011
#define OBP_MSG_SET_CS_WIDTH      0x00310015

/* --- Temperature Sensor Messages --- */
#define OBP_MSG_GET_TEMP_SENSOR_COUNT 0x00400000
#define OBP_MSG_READ_TEMP_SENSOR      0x00400001
#define OBP_MSG_READ_ALL_TEMP_SENSORS 0x00400002

/* --- TEC Messages --- */
#define OBP_MSG_GET_TEC_EN       0x00420000
#define OBP_MSG_GET_TEC_SETPOINT 0x00420001
#define OBP_MSG_IS_TEC_STABLE    0x00420003
#define OBP_MSG_GET_TEC_TEMP     0x00420004
#define OBP_MSG_SET_TEC_EN       0x00420010
#define OBP_MSG_SET_TEC_SETPOINT 0x00420011

/* --- SPI External Peripheral Messages --- */
#define OBP_MSG_GET_NUM_SPI_BUSES           0x00500000
#define OBP_MSG_GET_NUM_SPI_CS_SELECTED_BUS 0x00500001
#define OBP_MSG_SPI_FULL_DUPLEX_TRANSFER    0x00500010
#define OBP_MSG_SET_SPI_CLOCK_LIMIT         0x00500090

/* --- I2C External Peripheral Messages --- */
#define OBP_MSG_GET_NUM_I2C_BUSES  0x00600000
#define OBP_MSG_I2C_BUS_READ       0x00600010
#define OBP_MSG_I2C_BUS_WRITE      0x00600020
#define OBP_MSG_SET_I2C_CLOCK_LIMIT 0x00600090

/* --- Offset Level (== OBP DAC offset) --- */
#define OBP_MSG_GET_DAC_OFFSET 0x001010C0
#define OBP_MSG_SET_DAC_OFFSET 0x001010D0

/* --- Saturation Level --- */
#define OBP_MSG_GET_SATURATION_LEVEL 0x001010A0
#define OBP_MSG_SET_SATURATION_LEVEL 0x001010B0

/* --- Misc / Debug --- */
#define OBP_MSG_GET_OTA_STATUS 0x00909090

enum trigger_mode {
	NORMAL_MODE,
	EX_HARDWARE_LEVEL_TRIGGER_MODE,
	EX_SYNC_TRIGGER_MODE,
	EX_EDGE_TRIGGER_MODE,
	ON_DEMAND_MODE,
	CUSTOM_MODE
}; /* Trigger mode definitions */

enum checksum_types {
	OBP_CHECKSUM_NONE,
	OBP_CHECKSUM_MD5
}; /* Checksum Type definitions */

typedef enum {
	RS232_INTERFACE,
	USB_INTERFACE,
	MAX_INTERFACE
} interface_t; /* Interface type definitions */

enum protocol_event {
	PROTOCOL_UART_EVENT,
	PROTOCOL_USB_EVENT,
};

IEVENT_DECLARE_BASE(PROTOCOL_BASE);

#pragma pack(1)
/*
@Brief: OBP message header (44 bytes) - field names/layout match obpprot.h's struct obp_header
*/
struct obp_header {
	u16 start_bytes;
	u16 protocol_version;
	u16 flags;
	u16 errno;
	u32 message_type;
	u32 regarding;
	u8 reserved[6];
	u8 checksum_type;
	u8 immediate_data_len;
	u8 immediate_data[16];
	u32 bytes_remaining;
};

/*
@Brief: OBP message footer (20 bytes) - matches obpprot.h's struct obp_footer
*/
struct obp_footer {
	u8 checksum[16];
	u32 footer;
};

/*
@Brief: Struct for meta data spectrum
*/
typedef struct {
	u32 spectrum_count;
	u32 tick_count_low;
	u32 tick_count_high;
	u32 integration_time;
	u16 reserved1;
	u8 triggermode;
	u8 reserved2[13];
} meta_data;

#pragma pack()

void protocol_event_handler(void *arg, const char *base, int id, uint32_t data);

#endif /* PROTOCOL_H_ */
