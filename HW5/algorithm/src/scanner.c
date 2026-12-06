/* Inclusions */
#include "scanner.h"
#include <string.h>

/**
 * @file scanner.c
 * @author Zach Johnston
 * @date Thursday December 3, 2026
 * @brief An algorithmic form of a Scanner intended to be ported to a driver
 * @note Details are in the header file scanner.h.
 */

static unsigned char sep_table[256];
static int scanner_initialized = 0; // Not needed in driver as it is always initialized.

int scan_init(const char *seps, size_t seps_len) {
  size_t i;

  if (seps == NULL && seps_len > 0) {
    return -1;
  }

  memset(sep_table, 0, sizeof(sep_table));
  for (i = 0; i < seps_len; i++) {
    sep_table[(unsigned char)seps[i]] = 1;
  }

  scanner_initialized = 1;
  return 0;
}

int scan_exit(void) {
  memset(sep_table, 0, sizeof(sep_table));
  scanner_initialized = 0;
  return 0;
}

int scan_open(File *file, const char *input, size_t len) {
  if (file == NULL) {
    return -1;
  }
  if (input == NULL && len > 0) {
    return -1;
  }

  file->s = input;
  file->len = len;
  file->pos = 0;
  file->eof_signaled = 0;
  return 0;
}

int scan_release(File *file) {
  if (file == NULL) {
    return -1;
  }

  file->s = NULL;
  file->len = 0;
  file->pos = 0;
  file->eof_signaled = 0;
  return 0;
}

ssize_t scan_read(File *file, char *buf, size_t count) {
  size_t read_len;
  unsigned char ch;

  if (!scanner_initialized || file == NULL) {
    return -1;
  }
  if (buf == NULL && count > 0) {
    return -1;
  }
  if (file->s == NULL && file->len > 0) {
    return -1;
  }

  if (file->pos >= file->len) {
    if (!file->eof_signaled) {
      file->eof_signaled = 1;
      return 0;
    }
    return -1;
  }

  ch = (unsigned char)file->s[file->pos];
  if (sep_table[ch]) {
    file->pos++;
    return 0;
  }

  read_len = 0;
  while (file->pos < file->len && read_len < count) {
    ch = (unsigned char)file->s[file->pos];
    if (sep_table[ch]) {
      break;
    }
    buf[read_len] = (char)ch;
    read_len++;
    file->pos++;
  }

  return (ssize_t)read_len;
}
