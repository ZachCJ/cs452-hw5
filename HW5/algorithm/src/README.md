# HW5 src

Author: Zach Johnston

Date: Saturday December 5th, 2026

## Information

This section of my submission contains my algorithmic code of the scanner before I ported it to a driver. This will also be tested using Unity.

## Design

First off why the two structure approach. As you suggested I thought it would be a good idea to develop the algorithms in more development friendly space first where I can catch segmentation faults and other issues easily.
Two it's genuinely easier to write code outside of a driver so most of the bugs I will enevitably have were ironed out before attempting the driver to svae time.
This also means that when I write the driver most the issues I will encounter will either be driver related or from me not translating the code properly.

## Makefile Usage

Run `make` commands from the `HW5/algorithm` directory (supports both Windows and Linux/POSIX):

- `make test` — Build the Unity unit test binary (`build/tests/myapp_t` or `build\tests\myapp_t.exe` on Windows).
- `make check` — Run the compiled Unity test suite.
- `make debug-test` — Build the unit tests with debug symbols and AddressSanitizer (`-fsanitize=address`).
- `make leak-test` — Run the `debug-test` binary with leak detection enabled (`ASAN_OPTIONS=detect_leaks=1`).
- `make all` — Build all applicable targets (`test` and `debug-test`, plus `debug` and `release` if `src/main.c` exists).
- `make clean` — Remove the `build` directory and `submission-report.md`.
- `make print` — Print the current build configuration and source/target variables.
- `make help` — Show the full list of available Makefile targets.

## Attribution

I used some code from a template to help the development of the algorithmic side of the homework. Here's the template:

**[Makefile Project Starter](https://github.com/shanep/makefile-project-starter)**

I also used Unity Test in the making of the test suite for the algorithmic scanner.

**[Unity Test](https://github.com/ThrowTheSwitch/Unity)**
