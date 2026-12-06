#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/types.h>
#include <unistd.h>

#define SEPARATORS_IOCTL 0
#define BASE_TEXT "Hello world!\n"
#define BASE_LENGTH (sizeof(BASE_TEXT) - 1)

static int test_failed;
static int tests_run;
static int tests_failed;

static void print_escaped(const void *data, size_t count) {
  const unsigned char *bytes = (const unsigned char *)data;
  size_t i;

  putchar('"');
  for (i = 0; i < count; i++) {
    switch (bytes[i]) {
      case '\n':
        printf("\\n");
        break;
      case '\r':
        printf("\\r");
        break;
      case '\t':
        printf("\\t");
        break;
      case '\\':
        printf("\\\\");
        break;
      case '"':
        printf("\\\"");
        break;
      default:
        if (bytes[i] >= 0x20 && bytes[i] <= 0x7e)
          putchar(bytes[i]);
        else
          printf("\\x%02x", bytes[i]);
    }
  }
  putchar('"');
}

static void check(int condition, const char *message) {
  if (!condition) {
    printf("\n  FAIL: %s\n", message);
    test_failed = 1;
  }
}

static void run_test(const char *name, void (*test)(void)) {
  test_failed = 0;
  printf("\n%s\n", name);
  test();
  printf("  result: %s\n", test_failed ? "FAIL" : "PASS");
  tests_run++;
  if (test_failed)
    tests_failed++;
}

static int configure_scanner(const char *separators, size_t count) {
  int fd = open("/dev/Hello", O_RDWR);
  int result;
  int saved_errno;

  if (fd < 0)
    return -1;

  printf("  input: ");
  print_escaped(BASE_TEXT, BASE_LENGTH);
  printf("\n  separators: ");
  print_escaped(separators, count);
  putchar('\n');

  result = ioctl(fd, SEPARATORS_IOCTL, count);
  saved_errno = errno;
  printf("  ioctl(request=0, count=%lu) => %d",
      (unsigned long)count, result);
  if (result < 0)
    printf(" (errno=%d)", saved_errno);
  putchar('\n');
  if (result < 0) {
    close(fd);
    return -1;
  }

  result = (int)write(fd, separators, count);
  saved_errno = errno;
  printf("  write(separators) => %d", result);
  if (result < 0)
    printf(" (errno=%d)", saved_errno);
  putchar('\n');
  if (result != (int)count) {
    close(fd);
    return -1;
  }
  return fd;
}

static int append_input(int fd,
    const char *separator,
    const void *input,
    size_t input_len) {
  ssize_t written;

  printf("  appended input: ");
  print_escaped(separator, 1);
  printf(" + ");
  print_escaped(input, input_len);
  putchar('\n');

  written = write(fd, separator, 1);
  printf("  write(boundary) => %ld\n", (long)written);
  if (written != 1)
    return -1;
  written = write(fd, input, input_len);
  printf("  write(data) => %ld\n", (long)written);
  if (written != (ssize_t)input_len)
    return -1;
  return 0;
}

static ssize_t check_read(int fd,
    void *buf,
    size_t count,
    ssize_t expected,
    const void *expected_data,
    const char *label) {
  ssize_t actual = read(fd, buf, count);

  printf("  read (%s) => %ld", label, (long)actual);
  if (actual > 0) {
    printf(" bytes ");
    print_escaped(buf, (size_t)actual);
  }
  putchar('\n');

  if (actual != expected) {
    char message[128];
    snprintf(message, sizeof(message), "%s: expected read %ld, got %ld",
        label, (long)expected, (long)actual);
    check(0, message);
  } else if (actual > 0 && expected_data &&
      memcmp(buf, expected_data, (size_t)actual) != 0) {
    char message[128];
    snprintf(message, sizeof(message), "%s: token contents differ", label);
    check(0, message);
  }
  return actual;
}

static void check_baseline(int fd, char *buf, size_t count) {
  check_read(fd, buf, count, (ssize_t)BASE_LENGTH, BASE_TEXT, "initial data");
}

static void test_basic_tokenization(void) {
  char buf[32];
  int fd = configure_scanner(":", 1);

  if (fd < 0) {
    check(0, "could not configure /dev/Hello");
    return;
  }
  check(append_input(fd, ":", "abc:def", 7) == 0, "could not write test input");
  check_baseline(fd, buf, sizeof(buf));
  check_read(fd, buf, sizeof(buf), 0, NULL, "separator before input");
  check_read(fd, buf, sizeof(buf), 3, "abc", "first token");
  check_read(fd, buf, sizeof(buf), 0, NULL, "token separator");
  check_read(fd, buf, sizeof(buf), 3, "def", "second token");
  check_read(fd, buf, sizeof(buf), 0, NULL, "EOF signal");
  check_read(fd, buf, sizeof(buf), -1, NULL, "completed EOF");
  close(fd);
}

static void test_double_separators(void) {
  char buf[32];
  int fd = configure_scanner(":", 1);

  if (fd < 0) {
    check(0, "could not configure /dev/Hello");
    return;
  }
  check(append_input(fd, ":", "a::b", 4) == 0, "could not write test input");
  check_baseline(fd, buf, sizeof(buf));
  check_read(fd, buf, sizeof(buf), 0, NULL, "separator before input");
  check_read(fd, buf, sizeof(buf), 1, "a", "first token");
  check_read(fd, buf, sizeof(buf), 0, NULL, "first separator");
  check_read(fd, buf, sizeof(buf), 0, NULL, "second separator");
  check_read(fd, buf, sizeof(buf), 1, "b", "second token");
  check_read(fd, buf, sizeof(buf), 0, NULL, "EOF signal");
  check_read(fd, buf, sizeof(buf), -1, NULL, "completed EOF");
  close(fd);
}

static void test_multiple_separator_chars(void) {
  char buf[32];
  int fd = configure_scanner(":,", 2);

  if (fd < 0) {
    check(0, "could not configure /dev/Hello");
    return;
  }
  check(append_input(fd, ":", "a:b,c", 5) == 0, "could not write test input");
  check_baseline(fd, buf, sizeof(buf));
  check_read(fd, buf, sizeof(buf), 0, NULL, "separator before input");
  check_read(fd, buf, sizeof(buf), 1, "a", "first token");
  check_read(fd, buf, sizeof(buf), 0, NULL, "colon separator");
  check_read(fd, buf, sizeof(buf), 1, "b", "second token");
  check_read(fd, buf, sizeof(buf), 0, NULL, "comma separator");
  check_read(fd, buf, sizeof(buf), 1, "c", "third token");
  check_read(fd, buf, sizeof(buf), 0, NULL, "EOF signal");
  check_read(fd, buf, sizeof(buf), -1, NULL, "completed EOF");
  close(fd);
}

static void test_leading_and_trailing_separators(void) {
  char buf[32];
  int fd = configure_scanner(":", 1);

  if (fd < 0) {
    check(0, "could not configure /dev/Hello");
    return;
  }
  check(append_input(fd, ":", ":abc:", 5) == 0, "could not write test input");
  check_baseline(fd, buf, sizeof(buf));
  check_read(fd, buf, sizeof(buf), 0, NULL, "separator before input");
  check_read(fd, buf, sizeof(buf), 0, NULL, "leading separator");
  check_read(fd, buf, sizeof(buf), 3, "abc", "token");
  check_read(fd, buf, sizeof(buf), 0, NULL, "trailing separator");
  check_read(fd, buf, sizeof(buf), 0, NULL, "EOF signal");
  check_read(fd, buf, sizeof(buf), -1, NULL, "completed EOF");
  close(fd);
}

static void test_non_null_terminated_input(void) {
  const char input[] = {'h', 'i', ':', 'x', 'y'};
  char buf[32];
  int fd = configure_scanner(":", 1);

  if (fd < 0) {
    check(0, "could not configure /dev/Hello");
    return;
  }
  check(append_input(fd, ":", input, sizeof(input)) == 0,
      "could not write test input");
  check_baseline(fd, buf, sizeof(buf));
  check_read(fd, buf, sizeof(buf), 0, NULL, "separator before input");
  check_read(fd, buf, sizeof(buf), 2, "hi", "first token");
  check_read(fd, buf, sizeof(buf), 0, NULL, "token separator");
  check_read(fd, buf, sizeof(buf), 2, "xy", "second token");
  check_read(fd, buf, sizeof(buf), 0, NULL, "EOF signal");
  check_read(fd, buf, sizeof(buf), -1, NULL, "completed EOF");
  close(fd);
}

static void test_empty_input(void) {
  char buf[32];
  int fd = configure_scanner(":", 1);

  if (fd < 0) {
    check(0, "could not configure /dev/Hello");
    return;
  }
  printf("  appended input: (none)\n");
  check_baseline(fd, buf, sizeof(buf));
  check_read(fd, buf, sizeof(buf), 0, NULL, "EOF signal");
  check_read(fd, buf, sizeof(buf), -1, NULL, "completed EOF");
  close(fd);
}

static void test_buffer_smaller_than_token(void) {
  char buf[32];
  char small_buf[3];
  int fd = configure_scanner(":", 1);

  if (fd < 0) {
    check(0, "could not configure /dev/Hello");
    return;
  }
  check(append_input(fd, ":", "abcdef:g", 8) == 0,
      "could not write test input");
  check_baseline(fd, buf, sizeof(buf));
  check_read(fd, buf, sizeof(buf), 0, NULL, "separator before input");
  check_read(fd, small_buf, sizeof(small_buf), 3, "abc", "first chunk");
  check_read(fd, small_buf, sizeof(small_buf), 3, "def", "second chunk");
  check_read(fd, small_buf, sizeof(small_buf), 0, NULL, "token separator");
  check_read(fd, small_buf, sizeof(small_buf), 1, "g", "next token");
  check_read(fd, small_buf, sizeof(small_buf), 0, NULL, "EOF signal");
  check_read(fd, small_buf, sizeof(small_buf), -1, NULL, "completed EOF");
  close(fd);
}

static void test_no_buffer_overflow(void) {
  char buf[32];
  char guarded[9];
  char zero_guard = 0x55;
  int fd = configure_scanner(":", 1);
  size_t i;
  ssize_t actual;

  if (fd < 0) {
    check(0, "could not configure /dev/Hello");
    return;
  }
  for (i = 0; i < sizeof(guarded); i++)
    guarded[i] = (char)0xAA;
  check(append_input(fd, ":", "abcdefgh", 8) == 0,
      "could not write test input");
  check_baseline(fd, buf, sizeof(buf));
  check_read(fd, buf, sizeof(buf), 0, NULL, "separator before input");

  actual = read(fd, &zero_guard, 0);
  printf("  read (zero length) => %ld\n", (long)actual);
  check(actual == 0, "zero-length read should return zero");
  check((unsigned char)zero_guard == 0x55,
      "zero-length read changed the guard byte");
  check_read(fd, guarded + 2, 3, 3, "abc", "first guarded chunk");
  check(guarded[0] == (char)0xAA && guarded[1] == (char)0xAA &&
      guarded[5] == (char)0xAA && guarded[6] == (char)0xAA &&
      guarded[7] == (char)0xAA && guarded[8] == (char)0xAA,
      "read changed a guard byte");
  check_read(fd, guarded + 2, 3, 3, "def", "second chunk");
  check_read(fd, guarded + 2, 3, 2, "gh", "final chunk");
  check_read(fd, buf, sizeof(buf), 0, NULL, "EOF signal");
  check_read(fd, buf, sizeof(buf), -1, NULL, "completed EOF");
  close(fd);
}

static void test_error_handling(void) {
  char buf[32];
  int fd = open("/dev/Hello", O_RDWR);
  int result;
  int saved_errno;
  ssize_t read_result;
  ssize_t write_result;

  if (fd < 0) {
    check(0, "could not open /dev/Hello");
    return;
  }

  printf("  input: ");
  print_escaped(BASE_TEXT, BASE_LENGTH);
  printf("\n");

  errno = 0;
  result = ioctl(fd, SEPARATORS_IOCTL, 0);
  saved_errno = errno;
  printf("  ioctl(request=0, count=0) => %d (errno=%d)\n",
      result, saved_errno);
  check(result == -1 && saved_errno == EINVAL,
      "zero separator count should fail with EINVAL");
  errno = 0;
  result = ioctl(fd, 1, 1);
  saved_errno = errno;
  printf("  ioctl(request=1) => %d (errno=%d)\n", result, saved_errno);
  check(result == -1 && saved_errno == ENOTTY,
      "unknown ioctl should fail with ENOTTY");

  result = ioctl(fd, SEPARATORS_IOCTL, 1);
  printf("  ioctl(request=0, count=1) => %d\n", result);
  check(result == 0,
      "could not allocate the separator table");
  errno = 0;
  read_result = read(fd, buf, sizeof(buf));
  saved_errno = errno;
  printf("  read before separator write => %ld (errno=%d)\n",
      (long)read_result, saved_errno);
  check(read_result == -1 && saved_errno == EINVAL,
      "read before separator write should fail with EINVAL");
  errno = 0;
  write_result = write(fd, ":,", 2);
  saved_errno = errno;
  printf("  write(\":,\") => %ld (errno=%d)\n",
      (long)write_result, saved_errno);
  check(write_result == -1 && saved_errno == EINVAL,
      "separator write with the wrong length should fail with EINVAL");
  write_result = write(fd, ":", 1);
  printf("  write(\":\") => %ld\n", (long)write_result);
  check(write_result == 1, "could not write the expected separator");

  check_read(fd, buf, sizeof(buf), (ssize_t)BASE_LENGTH, BASE_TEXT,
      "initial data");
  close(fd);
}

int main(void) {
  run_test("basic tokenization", test_basic_tokenization);
  run_test("double separators", test_double_separators);
  run_test("multiple separator characters", test_multiple_separator_chars);
  run_test("leading and trailing separators", test_leading_and_trailing_separators);
  run_test("non-null-terminated input", test_non_null_terminated_input);
  run_test("empty input", test_empty_input);
  run_test("small read buffer", test_buffer_smaller_than_token);
  run_test("buffer overflow guards", test_no_buffer_overflow);
  run_test("error handling", test_error_handling);

  printf("\n%d tests, %d failed\n", tests_run, tests_failed);
  return tests_failed ? 1 : 0;
}
