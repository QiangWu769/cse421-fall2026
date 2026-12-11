# Project 2 implementation and verification

December 9, 2026. Implementation, local testing, and source-archive verification
are complete. No Autolab submission or platform grade is recorded.

## Implemented behavior

- Bounded command parsing and a checked 4 KiB argument stack, including repeated
  spaces, `argv` order, alignment, and the null sentinel.
- All 13 required system calls. Arguments and user buffers are checked across
  page boundaries; kernel addresses, wrapped spans, unmapped pages, and writes
  into read-only mappings terminate only the offending process.
- Synchronous executable-load reporting, one wait per direct child, independent
  parent/child lifetimes, and reference-counted completion records.
- Per-process file descriptors with independent offsets and no inheritance.
  File operations and executable loading share one filesystem lock.
- Executable write denial through process exit, complete normal/failure cleanup,
  and exactly one full-name termination message for a user process.

The December 9 implementation changes nine existing C/header files and the
source `DESIGNDOC`. The official tests and filesystem implementation are
unchanged. The [eight-page revised design PDF](../design/PA2-DESIGNDOC-REVISED.pdf), prepared
December 10 with wording revised December 11, uses the original template,
describes the final implementation, and includes the December 10 and 11
documentation-only clarifications in the current source
`DESIGNDOC`. Kernel code and the tested source archive are unchanged. The
[earlier eight-page PDF](../design/PA2-DESIGNDOC.pdf) remains the proposal
prepared before coding. PDF submissions are unconfirmed.

## Course tests

The course-image build passed **80/80 tests** on Bochs 2.6.11. The grading rubrics
cover **76** of those tests: 28 functionality, 34 robustness, one no-VM, and
13 base-filesystem cases. Four additional boundary cases are run by `make check`.

Local `make grade` reports **100.0% for the implementation test rubric**. This is
not an Autolab result or a combined design-document/project grade.

- [All 80 test results](verification/course-tests.txt)
- [Local grading output](verification/local-grade.txt)

The `multi-oom` test passed its repeated resource-exhaustion runs, covering both
normal and abnormal process cleanup. Read-only executable and concurrent file
access tests also passed. No grading scripts or test expectations were changed.

## Supplemental checks

Six supplemental groups passed in a disposable copy of the built source:

1. Reading a file into read-only program text terminates the child with `-1`.
2. Oversized and kernel-crossing I/O spans are rejected without a kernel panic.
3. Valid zero-byte file, keyboard, and console operations accept a null buffer.
4. Large unsigned creation sizes and seek positions cannot trigger signed overflow.
5. A fitting 500-argument command works; a 900-argument stack overflow is rejected.
6. An orphan continues after its parent exits, and a grandparent cannot wait on it.

See the [log](verification/supplemental-tests.log), [test source](verification/pa2-extra.c),
and [runner](verification/run-extra.sh). These are supplemental checks, not
additional grading tests, and they are excluded from the source archive.

## Submission package

The [complete source archive](../submissions/pa2.tar.gz) contains the cleaned
December 9 `src/` tree and its implementation `src/threads/DESIGNDOC`. The
current source document received documentation-only clarifications December 10 and 11;
the verified archive is retained unchanged.

- Regular files: **624**.
- Size: **267,437 bytes**.
- SHA-256: `daa24aa50973b9a9b2d30ebe11e23c329b25a5fb7148bbabb079c9fca9a940e3`.
- [Checksum file](../submissions/SHA256SUMS).

Every archived file was compared byte-for-byte with the cleaned production
source at packaging time on December 9. The actual archive was then extracted
into an isolated container,
rebuilt with GCC 7.5.0, and passed all **80 tests again** on Bochs 2.6.11.
The extracted build also returned 100.0% in the local implementation rubric.
See the [archive test results](verification/archive-tests.txt),
[archive grading output](verification/archive-grade.txt), and
[compiler identity](verification/compiler.txt).

Reproduce development verification with:

```bash
PINTOS_IMAGE=pintos_image ./scripts/test-pa2.sh
PINTOS_IMAGE=pintos_image ./scripts/package-pa2.sh
```

The source deadline remains December 11, 2026 at 23:59 America/New_York.
Upload the source archive to the course's Project 2 Autolab assessment and
retain its grading result. GitHub storage and local testing do not submit it.
