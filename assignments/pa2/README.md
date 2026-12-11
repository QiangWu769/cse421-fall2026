# Project 2: User Programs

CSE 421/521 Operating Systems, Fall 2026. Implemented December 9, 2026.

| Deliverable | Deadline, America/New_York | Weight | Status |
|---|---|---|---|
| Design document PDF | November 23, 2026, 23:59 EST | 10% | Implementation PDF prepared December 10; wording revised December 11; UBLearns submission unconfirmed |
| Complete source tree | December 11, 2026, 23:59 EST | 90% | Implemented; 80/80, 6/6 and archive rebuild verified; submission unconfirmed |

The supplied assignment's explicit November 23 design deadline is retained.
Its description as three weeks before December 11 is inconsistent; no revised
date has been supplied.

## Complete source deliverable

Use [pa2.tar.gz](submissions/pa2.tar.gz) with its [SHA256SUMS](submissions/SHA256SUMS).
The archive contains the complete cleaned December 9 `src/` tree, including its
`src/threads/DESIGNDOC`. All 624 regular files matched the cleaned source at
packaging time. The current document received documentation-only clarifications
on December 10 and 11; kernel code and the verified archive are unchanged. The actual
archive was independently extracted, rebuilt and passed all 80 tests again. See
the [implementation report](reports/IMPLEMENTATION-REPORT.md) for the results.
GitHub storage and local tests do not constitute an Autolab submission.

## Implemented components

- Command parsing and `argv` construction within a checked 4 KiB user stack.
- Checked syscall words, strings and page-crossing buffers, including destination
  write permissions and arithmetic overflow checks.
- All 13 calls: `halt`, `exit`, `exec`, `wait`, `create`, `remove`, `open`,
  `filesize`, `read`, `write`, `seek`, `tell`, and `close`.
- Synchronous load reporting, one wait per direct child, parent/child status
  references, and cleanup for all exit orders and partial-load failures.
- Per-process descriptors with independent file offsets and no inheritance.
- Filesystem serialization, retained executable handles and write denial while
  an executable is running.
- Full program-name exit messages and shared cleanup for normal and abnormal exits.

The implementation changes nine C/header files under `threads/` and `userprog/`.
Official tests and the `filesys/` implementation are retained unchanged.

## Verification

The full `make check` suite contains **80 cases**. Its grading rubrics cover
**76 cases**: 28 functionality, 34 robustness, one no-VM (`multi-oom`), and 13
base-filesystem tests. Four additional boundary cases are part of the full suite
but do not contribute to that rubric. Six supplemental groups cover read-only
I/O targets, invalid spans, zero-byte NULL buffers, signed file limits, large
argument lists, and orphan/direct-child semantics.

All **80/80 full-suite cases** and **6/6 supplemental groups** passed locally on
December 9 using Bochs. `make grade` reported **100% of the local implementation
rubric**. This is not an Autolab grade or a confirmed overall project score.
The actual source archive was independently extracted and rebuilt using GCC
7.5.0 and Bochs 2.6.11. All **80/80 tests passed again**, and the local grading
rubric again reported **100%**. The archive contains 624 regular files and is
267,437 bytes; its exact SHA-256 is recorded in `submissions/SHA256SUMS`.

From the repository root:

```bash
./scripts/test-pa2.sh
./scripts/package-pa2.sh
```

The first script builds and runs the full suite using the course image. The
second cleans and packages the source; it does not upload it to Autolab. Verify
the extracted archive before submitting it.

## Design documentation

The [eight-page revised design PDF](design/PA2-DESIGNDOC-REVISED.pdf), prepared December 10
with wording revised December 11, is the final implementation design. It uses the original template and the
current editable [DESIGNDOC](pintos/src/threads/DESIGNDOC), with all 15 questions,
A1-A4 and B1-B11, answered for the completed code. The course assignment
specifies this source-tree location. The original
[userprog.tmpl](pintos/doc/userprog.tmpl) remains available for comparison.

The retained [eight-page proposal](design/PA2-DESIGNDOC.pdf) was prepared
November 13 and revised November 21. It is a separate historical version.
Original and revised PDF submissions remain unconfirmed; no separate revised
PDF deadline has been supplied. The [design review](reports/DESIGN-REVIEW.md)
reviews the proposal; the [implementation report](reports/IMPLEMENTATION-REPORT.md)
records implementation verification. The December 10 and 11 document clarifications
do not change the kernel code or the tested December 9 source archive.

## Source baseline and environment

This independent tree started from the exact course revision
`9f013d0930202eea99c21083b71098a0df64be0d`. At import time, all 778 upstream
files matched their Git blob IDs. That verification identifies the baseline;
the current fork includes the implementation changes listed above. See
[BASELINE.txt](BASELINE.txt). Project 1 source and archives are separate.
The original Pintos [LICENSE](pintos/LICENSE) and [AUTHORS](pintos/AUTHORS)
are preserved.

Reuse the course image from the [original Docker setup](../pa1/environment/).
Start Docker Desktop, then run:

```bash
./scripts/enter-pa2.sh
```

The helper selects `linux/amd64`, mounts this tree at `/home/pintos`, and starts
in `/home/pintos/src/userprog`. `PINTOS_IMAGE` can select an existing
course-compatible image. Compilation belongs in `src/userprog`; run `make check`
and `make grade` from its `build/` directory.

## Submission follow-up

- [x] Pass all 80 full-suite cases and all six supplemental groups; record local `make grade` at 100%.
- [x] Extract the actual archive, rebuild it, pass all 80 tests again, and record the checksum and results.
- [ ] Confirm the correct Project 2 Autolab group and submit the archive by December 11 at 23:59 EST.
- [ ] Retain the grading feedback, confirm the earlier design-PDF submission, and submit the revised PDF if required by the course.
