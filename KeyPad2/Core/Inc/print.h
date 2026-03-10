/*
 * print.h
 *
 *  Created on: Dec 18, 2024
 *      Author: pgaur
 */

#ifndef INC_PRINT_H_
#define INC_PRINT_H_

#define APP_DEBUG_ON // change to APP_DEBUG_ON to enable debugging

#include <stdarg.h>

#define MAX_PRINT_LENGTH 128

/**
 * Print debug info to computer.
 */
void DebugPrint(const char* message, ...);

/**
 * Print debug info to computer.
 * Inserts a new line after.
 */
void DebugPrintln(const char* message, ...);

#endif /* INC_PRINT_H_ */
