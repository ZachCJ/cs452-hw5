#ifndef SCANNER_H
#define SCANNER_H

/* Inclusions */
#include <stddef.h>
#include <stdio.h>
#include <sys/types.h>

/**
 * @file scanner.h
 * @author Zach Johnston
 * @date Thursday December 3, 2026
 * @brief An algorithmic form of a Scanner intended to be ported to a driver
 * @details
 */

typedef struct {
  const char *s;
  size_t len;
  size_t pos;
  int eof_signaled;
} File;

/* Opens a file for the scanner */
int scan_open(File *file, const char *input, size_t len);
/* Releases a file from a Scanner */
int scan_release(File *file);
/* Reads from a file the scanner has */
ssize_t scan_read(File *file, char *buf, size_t count);

/* Initializes a Scanner with separator characters */
int scan_init(const char *seps, size_t seps_len);
/* Exits and cleans up a Scanner */
int scan_exit(void);

#endif /* SCANNER_H */
