#pragma once

/*
 * All functions return int: 0 on success, negative value on error.
 * Follows Linux errno convention.
 */

#define IERR_OK		 0
#define IERR_NOMEM	(-1)	/* out of memory / pool full */
#define IERR_INVAL	(-2)	/* invalid argument */
#define IERR_NOENT	(-3)	/* not found */
#define IERR_BUSY	(-4)	/* queue full / resource busy */
#define IERR_TIMEDOUT	(-5)	/* operation timed out */
#define IERR_NOTSUP	(-6)	/* not supported */
#define IERR_IO		(-7)	/* I/O / checksum error */
