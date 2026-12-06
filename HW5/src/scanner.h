#ifndef SCANNER_H
#define SCANNER_H

// Inclusions 

#include <stdio.h>

/**
 * @file scanner.h
 * @author Zach Johnston
 * @date Thursday December 3, 2026
 * @brief An algorithmic form of a Scanner intended to be ported to a driver
 * @details 
 */

typedef struct {
  char *s;
} File;	

// Opens a file for the scanner
static int scan_open(File *file);
// Releases a file from a Scanner
static int scan_release(File *file);
// Reads from a file the scanner has
static ssize_t scan_read(File *file);

//Initializes a Scanner
static int scan_init(void);
//Exits and cleans up a Scanner
static int scan_exit(void);

#endif // SCANNER_H