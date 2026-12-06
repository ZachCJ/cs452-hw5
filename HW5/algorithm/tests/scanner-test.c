#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include "harness/unity.h"
#include "../src/scanner.h"

void setUp(void) {
  scan_init(":", 1);
}

void tearDown(void) {
  scan_exit();
}

static void test_basic_tokenization(void) {
  File f;
  char buf[32];
  ssize_t n;

  TEST_ASSERT_EQUAL_INT(0, scan_open(&f, "abc:def", 7));

  n = scan_read(&f, buf, sizeof(buf));
  TEST_ASSERT_EQUAL_INT(3, (int)n);
  TEST_ASSERT_EQUAL_MEMORY("abc", buf, 3);

  n = scan_read(&f, buf, sizeof(buf));
  TEST_ASSERT_EQUAL_INT(0, (int)n);

  n = scan_read(&f, buf, sizeof(buf));
  TEST_ASSERT_EQUAL_INT(3, (int)n);
  TEST_ASSERT_EQUAL_MEMORY("def", buf, 3);

  n = scan_read(&f, buf, sizeof(buf));
  TEST_ASSERT_EQUAL_INT(0, (int)n);

  n = scan_read(&f, buf, sizeof(buf));
  TEST_ASSERT_EQUAL_INT(-1, (int)n);

  TEST_ASSERT_EQUAL_INT(0, scan_release(&f));
}

static void test_double_separators(void) {
  File f;
  char buf[32];

  TEST_ASSERT_EQUAL_INT(0, scan_open(&f, "a::b", 4));

  TEST_ASSERT_EQUAL_INT(1, (int)scan_read(&f, buf, sizeof(buf)));
  TEST_ASSERT_EQUAL_MEMORY("a", buf, 1);

  TEST_ASSERT_EQUAL_INT(0, (int)scan_read(&f, buf, sizeof(buf)));
  TEST_ASSERT_EQUAL_INT(0, (int)scan_read(&f, buf, sizeof(buf)));

  TEST_ASSERT_EQUAL_INT(1, (int)scan_read(&f, buf, sizeof(buf)));
  TEST_ASSERT_EQUAL_MEMORY("b", buf, 1);

  TEST_ASSERT_EQUAL_INT(0, (int)scan_read(&f, buf, sizeof(buf)));
  TEST_ASSERT_EQUAL_INT(-1, (int)scan_read(&f, buf, sizeof(buf)));

  TEST_ASSERT_EQUAL_INT(0, scan_release(&f));
}

static void test_multiple_separator_chars(void) {
  File f;
  char buf[32];

  TEST_ASSERT_EQUAL_INT(0, scan_init(":,", 2));
  TEST_ASSERT_EQUAL_INT(0, scan_open(&f, "a:b,c", 5));

  TEST_ASSERT_EQUAL_INT(1, (int)scan_read(&f, buf, sizeof(buf)));
  TEST_ASSERT_EQUAL_MEMORY("a", buf, 1);
  TEST_ASSERT_EQUAL_INT(0, (int)scan_read(&f, buf, sizeof(buf)));

  TEST_ASSERT_EQUAL_INT(1, (int)scan_read(&f, buf, sizeof(buf)));
  TEST_ASSERT_EQUAL_MEMORY("b", buf, 1);
  TEST_ASSERT_EQUAL_INT(0, (int)scan_read(&f, buf, sizeof(buf)));

  TEST_ASSERT_EQUAL_INT(1, (int)scan_read(&f, buf, sizeof(buf)));
  TEST_ASSERT_EQUAL_MEMORY("c", buf, 1);

  TEST_ASSERT_EQUAL_INT(0, (int)scan_read(&f, buf, sizeof(buf)));
  TEST_ASSERT_EQUAL_INT(-1, (int)scan_read(&f, buf, sizeof(buf)));

  TEST_ASSERT_EQUAL_INT(0, scan_release(&f));
}

static void test_leading_and_trailing_separators(void) {
  File f;
  char buf[32];

  TEST_ASSERT_EQUAL_INT(0, scan_open(&f, ":abc:", 5));

  TEST_ASSERT_EQUAL_INT(0, (int)scan_read(&f, buf, sizeof(buf)));

  TEST_ASSERT_EQUAL_INT(3, (int)scan_read(&f, buf, sizeof(buf)));
  TEST_ASSERT_EQUAL_MEMORY("abc", buf, 3);

  TEST_ASSERT_EQUAL_INT(0, (int)scan_read(&f, buf, sizeof(buf)));
  TEST_ASSERT_EQUAL_INT(0, (int)scan_read(&f, buf, sizeof(buf)));
  TEST_ASSERT_EQUAL_INT(-1, (int)scan_read(&f, buf, sizeof(buf)));

  TEST_ASSERT_EQUAL_INT(0, scan_release(&f));
}

static void test_non_null_terminated_input(void) {
  File f;
  char input[5];
  char buf[32];

  input[0] = 'h';
  input[1] = 'i';
  input[2] = ':';
  input[3] = 'x';
  input[4] = 'y';

  TEST_ASSERT_EQUAL_INT(0, scan_open(&f, input, 5));

  TEST_ASSERT_EQUAL_INT(2, (int)scan_read(&f, buf, sizeof(buf)));
  TEST_ASSERT_EQUAL_MEMORY("hi", buf, 2);

  TEST_ASSERT_EQUAL_INT(0, (int)scan_read(&f, buf, sizeof(buf)));

  TEST_ASSERT_EQUAL_INT(2, (int)scan_read(&f, buf, sizeof(buf)));
  TEST_ASSERT_EQUAL_MEMORY("xy", buf, 2);

  TEST_ASSERT_EQUAL_INT(0, (int)scan_read(&f, buf, sizeof(buf)));
  TEST_ASSERT_EQUAL_INT(-1, (int)scan_read(&f, buf, sizeof(buf)));

  TEST_ASSERT_EQUAL_INT(0, scan_release(&f));
}

static void test_empty_input(void) {
  File f;
  char buf[32];

  TEST_ASSERT_EQUAL_INT(0, scan_open(&f, "", 0));
  TEST_ASSERT_EQUAL_INT(0, (int)scan_read(&f, buf, sizeof(buf)));
  TEST_ASSERT_EQUAL_INT(-1, (int)scan_read(&f, buf, sizeof(buf)));
  TEST_ASSERT_EQUAL_INT(0, scan_release(&f));
}

static void test_buffer_smaller_than_token(void) {
  File f;
  char buf[3];

  TEST_ASSERT_EQUAL_INT(0, scan_open(&f, "abcdef:g", 8));

  TEST_ASSERT_EQUAL_INT(3, (int)scan_read(&f, buf, sizeof(buf)));
  TEST_ASSERT_EQUAL_MEMORY("abc", buf, 3);

  TEST_ASSERT_EQUAL_INT(3, (int)scan_read(&f, buf, sizeof(buf)));
  TEST_ASSERT_EQUAL_MEMORY("def", buf, 3);

  TEST_ASSERT_EQUAL_INT(0, (int)scan_read(&f, buf, sizeof(buf)));

  TEST_ASSERT_EQUAL_INT(1, (int)scan_read(&f, buf, sizeof(buf)));
  TEST_ASSERT_EQUAL_MEMORY("g", buf, 1);

  TEST_ASSERT_EQUAL_INT(0, (int)scan_read(&f, buf, sizeof(buf)));
  TEST_ASSERT_EQUAL_INT(-1, (int)scan_read(&f, buf, sizeof(buf)));

  TEST_ASSERT_EQUAL_INT(0, scan_release(&f));
}

static void test_no_buffer_overflow(void) {
  File f;
  char guarded[9];
  char zero_guard;
  size_t i;

  for (i = 0; i < sizeof(guarded); i++) {
    guarded[i] = (char)0xAA;
  }
  zero_guard = (char)0x55;

  TEST_ASSERT_EQUAL_INT(0, scan_open(&f, "abcdefgh", 8));

  /* Zero-length read must not write to buffer or consume input */
  TEST_ASSERT_EQUAL_INT(0, (int)scan_read(&f, &zero_guard, 0));
  TEST_ASSERT_EQUAL_HEX8(0x55, (unsigned char)zero_guard);

  /* Read into middle slice (guarded + 2, count = 3); guard bytes stay 0xAA */
  TEST_ASSERT_EQUAL_INT(3, (int)scan_read(&f, guarded + 2, 3));
  TEST_ASSERT_EQUAL_MEMORY("abc", guarded + 2, 3);
  TEST_ASSERT_EQUAL_HEX8(0xAA, (unsigned char)guarded[0]);
  TEST_ASSERT_EQUAL_HEX8(0xAA, (unsigned char)guarded[1]);
  TEST_ASSERT_EQUAL_HEX8(0xAA, (unsigned char)guarded[5]);
  TEST_ASSERT_EQUAL_HEX8(0xAA, (unsigned char)guarded[6]);
  TEST_ASSERT_EQUAL_HEX8(0xAA, (unsigned char)guarded[7]);
  TEST_ASSERT_EQUAL_HEX8(0xAA, (unsigned char)guarded[8]);

  TEST_ASSERT_EQUAL_INT(3, (int)scan_read(&f, guarded + 2, 3));
  TEST_ASSERT_EQUAL_MEMORY("def", guarded + 2, 3);
  TEST_ASSERT_EQUAL_HEX8(0xAA, (unsigned char)guarded[1]);
  TEST_ASSERT_EQUAL_HEX8(0xAA, (unsigned char)guarded[5]);

  TEST_ASSERT_EQUAL_INT(2, (int)scan_read(&f, guarded + 2, 3));
  TEST_ASSERT_EQUAL_MEMORY("gh", guarded + 2, 2);
  TEST_ASSERT_EQUAL_HEX8(0xAA, (unsigned char)guarded[5]);

  TEST_ASSERT_EQUAL_INT(0, (int)scan_read(&f, guarded + 2, 3));
  TEST_ASSERT_EQUAL_INT(-1, (int)scan_read(&f, guarded + 2, 3));

  TEST_ASSERT_EQUAL_INT(0, scan_release(&f));
}

static void test_error_handling(void) {
  File f;
  char buf[8];

  TEST_ASSERT_EQUAL_INT(-1, scan_init(NULL, 1));
  TEST_ASSERT_EQUAL_INT(-1, scan_open(NULL, "abc", 3));
  TEST_ASSERT_EQUAL_INT(-1, scan_open(&f, NULL, 3));
  TEST_ASSERT_EQUAL_INT(-1, scan_release(NULL));

  TEST_ASSERT_EQUAL_INT(0, scan_open(&f, "abc", 3));
  TEST_ASSERT_EQUAL_INT(-1, (int)scan_read(NULL, buf, sizeof(buf)));
  TEST_ASSERT_EQUAL_INT(-1, (int)scan_read(&f, NULL, sizeof(buf)));

  TEST_ASSERT_EQUAL_INT(0, scan_exit());
  TEST_ASSERT_EQUAL_INT(-1, (int)scan_read(&f, buf, sizeof(buf)));
}

int main(void) {
  UNITY_BEGIN();
  RUN_TEST(test_basic_tokenization);
  RUN_TEST(test_double_separators);
  RUN_TEST(test_multiple_separator_chars);
  RUN_TEST(test_leading_and_trailing_separators);
  RUN_TEST(test_non_null_terminated_input);
  RUN_TEST(test_empty_input);
  RUN_TEST(test_buffer_smaller_than_token);
  RUN_TEST(test_no_buffer_overflow);
  RUN_TEST(test_error_handling);
  return UNITY_END();
}
