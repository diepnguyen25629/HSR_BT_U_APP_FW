#include "flash_db/flashdb.h"
#include "fal/fal.h"
#include "flash_app.h"
#include "flash_db/fdb_low_lvl.h"
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

#define ARRAY_SIZE(array) (sizeof(array) / sizeof((array)[0]))

static struct fdb_kvdb s_kvdb;
static bool s_kvdb_ready;

static uint8_t ota_val;

#define DEF_SERIAL_NUMBER "hsr_bt_u"

static float wavelength_coeff1 = 20.1;
static float wavelength_coeff2 = 21.1;
static float wavelength_coeff3 = 22.1;
static float wavelength_coeff4 = 23.1;

static float nonlinear_coeff1 = 24.1;
static float nonlinear_coeff2 = 25.1;
static float nonlinear_coeff3 = 26.1;
static float nonlinear_coeff4 = 27.1;
static float nonlinear_coeff5 = 28.1;
static float nonlinear_coeff6 = 29.1;
static float nonlinear_coeff7 = 30.1;
static float nonlinear_coeff8 = 31.1;

static float straylight_coeff1 = 32.1;
static float straylight_coeff2 = 33.1;

#define USER_STRING_SLOT1 "user_slot1_descriptors"
#define USER_STRING_SLOT2 "user_slot2_descriptors"
#define USER_STRING_SLOT3 "user_slot3_descriptors"
#define USER_STRING_SLOT4 "user_slot4_descriptors"

#define DEVICE_ALIAS "alias_dev_descriptors"
static int slit_width = 0x100;
#define BENCH_GRATING_DESC     "grating_descriptors"
#define BENCH_FILTER_DESC      "filter_descriptors"
#define BENCH_COATING_DESC     "coating_descriptors"
#define DETECTOR_SERIAL_NUMBER "detector_descriptors"

static uint32_t rs232_baudrate = 115200;

static struct fdb_default_kv_node default_kv_table[] = {
	/* Serial number */
	{ID_SERIAL_NUMBER, DEF_SERIAL_NUMBER, strlen(DEF_SERIAL_NUMBER)},

	/* Wavelength coefficients */
	{ID_WAVELENGTH_COEFF1, &wavelength_coeff1, sizeof(float)},
	{ID_WAVELENGTH_COEFF2, &wavelength_coeff2, sizeof(float)},
	{ID_WAVELENGTH_COEFF3, &wavelength_coeff3, sizeof(float)},
	{ID_WAVELENGTH_COEFF4, &wavelength_coeff4, sizeof(float)},

	/* Nonlinear coefficients */
	{ID_NONLINEAR_COEFF1, &nonlinear_coeff1, sizeof(float)},
	{ID_NONLINEAR_COEFF2, &nonlinear_coeff2, sizeof(float)},
	{ID_NONLINEAR_COEFF3, &nonlinear_coeff3, sizeof(float)},
	{ID_NONLINEAR_COEFF4, &nonlinear_coeff4, sizeof(float)},
	{ID_NONLINEAR_COEFF5, &nonlinear_coeff5, sizeof(float)},
	{ID_NONLINEAR_COEFF6, &nonlinear_coeff6, sizeof(float)},
	{ID_NONLINEAR_COEFF7, &nonlinear_coeff7, sizeof(float)},
	{ID_NONLINEAR_COEFF8, &nonlinear_coeff8, sizeof(float)},

	/* Straylight coefficients */
	{ID_STRAYLIGHT_COEFF1, &straylight_coeff1, sizeof(float)},
	{ID_STRAYLIGHT_COEFF2, &straylight_coeff2, sizeof(float)},

	/* User string slots */
	{ID_USER_STRING_SLOT1, USER_STRING_SLOT1, strlen(USER_STRING_SLOT1)},
	{ID_USER_STRING_SLOT2, USER_STRING_SLOT2, strlen(USER_STRING_SLOT2)},
	{ID_USER_STRING_SLOT3, USER_STRING_SLOT3, strlen(USER_STRING_SLOT3)},
	{ID_USER_STRING_SLOT4, USER_STRING_SLOT4, strlen(USER_STRING_SLOT4)},

	/* Device info */
	{ID_DEVICE_ALIAS, DEVICE_ALIAS, strlen(DEVICE_ALIAS)},
	{ID_SLIT_WIDTH, &slit_width, sizeof(int)},

	/* Bench descriptors */
	{ID_BENCH_GRATING_DESC, BENCH_GRATING_DESC, strlen(BENCH_GRATING_DESC)},
	{ID_BENCH_FILTER_DESC, BENCH_FILTER_DESC, strlen(BENCH_FILTER_DESC)},
	{ID_BENCH_COATING_DESC, BENCH_COATING_DESC, strlen(BENCH_COATING_DESC)},

	/* Detector */
	{ID_DETECTOR_SERIAL_NUMBER, DETECTOR_SERIAL_NUMBER, strlen(DETECTOR_SERIAL_NUMBER)},

	{ID_OTA_VALUE, &ota_val, sizeof(uint8_t)},

	{ID_RS232_BAUDRATE, &rs232_baudrate, sizeof(uint32_t)},
};

int flash_init(void)
{
	size_t i;
	fdb_err_t err;
	const struct fdb_default_kv_node *node;

	int ret = fal_init();
	if (ret <= 0) {
		FDB_PRINT("[FAL] Init failed: %d\n", ret);
		return -1;
	}

	err = fdb_kvdb_init(&s_kvdb, "hsr_bt_u", "ota_value", NULL, NULL);
	if (err != FDB_NO_ERR) {
		FDB_PRINT("[KVDB] Init failed: %d\n", err);
		return -1;
	}

	s_kvdb_ready = true;
	for (i = 0; i < ARRAY_SIZE(default_kv_table); i++) {
		node = &default_kv_table[i];
		if (flash_get_len(node->key) <= 0) {
			flash_set(node->key, node->value, node->value_len);
		}
	}
	FDB_PRINT("[KVDB] Init OK\n");
	return 0;
}

int flash_set(const char *key, const void *data, size_t len)
{
	struct fdb_blob blob;

	if (!s_kvdb_ready) {
		return -1;
	}
	fdb_blob_make(&blob, (void *)data, len);
	return (fdb_kv_set_blob(&s_kvdb, key, &blob) == FDB_NO_ERR) ? 0 : -1;
}

size_t flash_get(const char *key, void *out_buf, size_t buf_size)
{
	struct fdb_blob blob;

	if (!s_kvdb_ready) {
		return 0;
	}

	fdb_blob_make(&blob, out_buf, buf_size);
	fdb_kv_get_blob(&s_kvdb, key, &blob);
	return blob.saved.len;
}

int flash_delete(const char *key)
{
	if (!s_kvdb_ready) {
		return -1;
	}
	return (fdb_kv_del(&s_kvdb, key) == FDB_NO_ERR) ? 0 : -1;
}

int flash_get_len(const char *key)
{
	struct fdb_blob blob;

	if (!s_kvdb_ready) {
		return -1;
	}

	fdb_blob_make(&blob, NULL, 0);
	fdb_kv_get_blob(&s_kvdb, key, &blob);

	if (blob.saved.addr == FDB_DATA_UNUSED) {
		return -1;
	}
	return (int)blob.saved.len;
}
