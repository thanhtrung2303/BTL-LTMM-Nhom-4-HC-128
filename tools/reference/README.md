# HC-128 independent oracle

## Purpose

hc128_oracle.c is a small, byte-oriented C implementation used as an
independent test oracle for TV09 differential testing. It has its own context,
key expansion, warm-up, state update, and byte extraction code. It does not
include or call any implementation file from src/ and does not use the
production hc128_ctx type.

The implementation was written independently from the published HC-128
specification. It is intentionally straightforward rather than optimized. The
byte interface emits the least-significant byte of each 32-bit keystream word
first, matching the HC-128 byte-stream convention used by the published
Appendix A vectors.

## Authoritative algorithm references

1. Hongjun Wu, The Stream Cipher HC-128, New Stream Cipher Designs — The
   eSTREAM Finalists, LNCS 4986, pp. 39–47, Springer-Verlag, 2008.
   Official author-hosted PDF:
   https://www3.ntu.edu.sg/home/wuhj/research/hc/hc128.pdf
2. Hongjun Wu's HC-128/HC-256 research page:
   https://www3.ntu.edu.sg/home/wuhj/research/hc/index.html
3. The author's C reference implementation is linked from that page:
   https://www3.ntu.edu.sg/home/wuhj/research/hc/hc128_ref.h
4. The author's keystream-generation example:
   https://www3.ntu.edu.sg/home/wuhj/research/hc/hc128_TestKeystream.c

The author's page states that HC-128 is not covered by a patent and is freely
available. However, the linked C source does not state an explicit source-code
license in its header. To avoid assuming that algorithm availability grants
permission to redistribute the author's source code, this repository does not
vendor or copy that file. The oracle in this directory is a separate
implementation based on the published specification; the links above are
retained for attribution and review.

## Reproducible local KAT check

From the repository root, run:

    mkdir -p build
    gcc -std=c11 -Wall -Wextra -Wpedantic -Werror -O2 \
        -Itools/reference \
        tools/reference/hc128_oracle.c \
        tools/reference/test_oracle_kat.c \
        -o build/test_oracle_kat
    ./build/test_oracle_kat

Run the same check with AddressSanitizer and UndefinedBehaviorSanitizer on a
supported Linux compiler:

    gcc -std=c11 -Wall -Wextra -Wpedantic -Werror -O1 -g \
        -fsanitize=address,undefined -fno-omit-frame-pointer \
        -Itools/reference \
        tools/reference/hc128_oracle.c \
        tools/reference/test_oracle_kat.c \
        -o build/test_oracle_kat_sanitize
    ASAN_OPTIONS=detect_leaks=1 ./build/test_oracle_kat_sanitize

The KAT test uses the three 64-byte Appendix A fixtures already recorded in
tests/vectors/. The fixture manifest currently marks their transcription as
SOURCE_TRANSCRIBED and the reviewer field as NOT_REVIEWED. Therefore, this
check establishes that the independent oracle agrees with the repository's
three recorded Appendix A values; it does not replace an independent review of
the fixture transcription.

## Scope and limitations

- This is test-only code; do not link it into the application.
- It is not optimized and is not intended for production cryptographic use.
- Its API is deliberately separate from the production API.
- Differential tests should compare output bytes from this oracle against the
  production implementation for identical key/IV inputs and lengths.
- The KAT check validates the oracle against the repository fixtures. A second
  independent review of the source PDF transcription is still desirable.

## TV09 differential test

The deterministic differential test compares the production API in `src/`
against the independent oracle above. It uses the frozen TV09 parameters:

- `CASE_COUNT = 100`
- `MAX_LEN = 16384` bytes
- PRNG seed `0x1282026u`

The first cases deliberately cover stream lengths around byte/word and table
boundaries (including 0, 1--5, 31--33, 63--65, 511--513, 1023--1025, and
4095--4097 bytes); the remaining cases use deterministic pseudo-random
lengths. Each case uses a deterministic pseudo-random 128-bit key and IV.

For every case, the test compares one-shot output from production and oracle.
It then reinitializes both contexts and repeats the same stream through
varying request chunk sizes, checking that chunked output equals the one-shot
output and that both implementations remain byte-for-byte identical. This
exercises state continuity across public API calls as well as the core stream.

Run from the repository root:

    make test

The aggregate target runs the existing test runner, TV09 API argument tests,
the three oracle KAT fixtures, and all 100 differential cases. The
differential executable is built with strict warning flags and writes its log
to `results/tv09_differential_log.txt`.

Run the TV09 suite with AddressSanitizer and UndefinedBehaviorSanitizer on
Linux:

    make test-tv09-sanitize

This builds separate sanitizer binaries for the API tests, oracle KAT, and
differential suite. The default sanitizer flags use `-O1 -g
-fsanitize=address,undefined -fno-omit-frame-pointer`; logs are written under
`results/`. They can be overridden with `TV09_SANITIZER_CFLAGS` if the local
GCC environment requires different options.

A GitHub Actions workflow runs both `make test` and
`make test-tv09-sanitize` on pushes to the TV09 branch and pull requests
targeting `main`.

This differential test is a regression check, not a formal proof of
cryptographic correctness. The oracle's KAT fixture provenance and review
status described above still apply.
