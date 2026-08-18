
#ifndef MD5_H
#define MD5_H

/*************************** Include Definitions ***********************************/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

/*************************** Define Definitions ***********************************/

/* left rotate function definition */
#define LEFTROTATE(x, c) (((x) << (c)) | ((x) >> (32 - (c))))

/*************************** Typedef Definitions ***********************************/

/*************************** Variable Definitions ***********************************/

/*************************** Function Definitions ***********************************/

void calculate_md5(const uint8_t *initial_msg, size_t initial_len, uint8_t *digest);

#endif
