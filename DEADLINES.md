# Deadlines and Submission Checklists

Based on the supplied CSE 421/521 Fall 2026 Project 1 and Project 2 assignment and submission instructions. Last updated: **2026-12-11**.

**Time zone:** the Phase 1 Autolab screenshot confirms EDT (UTC-04:00). Remaining deadlines use Buffalo's **America/New_York** local time. Every deadline below is in 2026 at **23:59**. Official course announcements and platform instructions take precedence; update this file and [deadlines.json](deadlines.json) if the course publishes changes.

## Overview

| Deliverable | Deadline | Points | Format and platform | Status |
|---|---|---:|---|---|
| Phase 1: Alarm Clock | 2026-09-30 23:59 | 14 | Complete source tree in `.tar.gz`, Autolab | Submitted and graded: 100/100 |
| Formal Design Document | 2026-10-08 23:59 | 12 | PDF, UBLearns; retain `src/threads/DESIGNDOC` in the source tree | Eight-page template PDF selected as final; submission unconfirmed |
| Phase 2: Priority Scheduler | 2026-10-14 23:59 | 42 | Complete source tree in `.tar.gz`, Autolab | Submitted October 14, user confirmed; grade unconfirmed |
| Phase 3: MLFQ Scheduler | 2026-10-27 23:59 | 37 | Complete source tree in `.tar.gz`, Autolab | Implemented; 27/27 local tests passed; submission pending |

Implementation: 14 + 42 + 37 = **93 points**. Formal design document: **12 points**. Total: **105 points**.

The assignment also lists component totals of 18 points for Alarm Clock and 38 for Priority Scheduler. The phase totals differ because the **4-point `alarm-priority` test is submitted with Phase 2**.

Project 2 has a separate grading scale: **10% design document and 90% implementation**.

| Project 2 deliverable | Deadline in America/New_York | Weight within Project 2 | Format and platform | Status |
|---|---|---:|---|---|
| Design document | 2026-11-23 23:59 EST | 10% | PDF, UBLearns | Implementation PDF prepared December 10; wording revised December 11; submission unconfirmed |
| Complete source tree | 2026-12-11 23:59 EST | 90% | Complete source tree, course Autolab | Implemented December 9; 80/80, 6/6 and archive rebuild verified; submission unconfirmed |

## Phase 1: Alarm Clock

**Due September 30 at 23:59 | 14 points | Autolab**

**Status: Submitted and graded. Autolab 100/100; five tests passed; 14/14 rubric points.**

Track: [Milestone 1](https://github.com/QiangWu769/cse421-fall2026/milestone/1) | [Issue #1](https://github.com/QiangWu769/cse421-fall2026/issues/1).

Reimplement `timer_sleep()` in `devices/timer.c` so the caller blocks until at least the requested number of timer ticks has elapsed, then becomes ready. The argument is in ticks; the thread does not need to receive the CPU immediately at its deadline. Zero and negative delays return immediately.

Requirements:

- Do not busy-wait by polling the clock or repeatedly calling `thread_yield()`.
- Use appropriate synchronization primitives. Interrupt handlers cannot acquire locks that may block.
- Briefly disabling interrupts is permitted to protect data shared with an interrupt handler; it must not be the sole synchronization mechanism.
- Keep the default `TIMER_FREQ`. The millisecond, microsecond, and nanosecond sleep wrappers do not need to change.
- The assignment lists a **14-point deduction** for a busy-waiting alarm and a separate **14-point deduction** for using interrupt disabling as the sole synchronization mechanism. Passing timing tests alone does not establish compliance.

The following course tests passed locally on **2026-09-25**:

| Test | Points | Local result |
|---|---:|---|
| `alarm-single` | 4 | PASS |
| `alarm-multiple` | 4 | PASS |
| `alarm-simultaneous` | 4 | PASS |
| `alarm-zero` | 1 | PASS |
| `alarm-negative` | 1 | PASS |

`alarm-priority` is a Phase 2 requirement.

Implementation and verification record:

- [x] Implement the ordered sleep queue and semaphore-based blocking.
- [x] Pass the five Phase 1 course tests on 2026-09-25.
- [x] Verify actual `THREAD_BLOCKED` state, an `INT64_MAX` delay, and 800 short sleeps across eight threads.
- [x] Generate the complete source archive, extract the final archive, and compile it successfully.
- [x] Include Alarm Clock A1-A6 implementation notes with the Phase 1 source. These answers have now been reviewed for the formal design draft.

Submission follow-up:

- [x] Enter actual group names and email addresses.
- [ ] Review the design together before the PDF submission.
- [x] Complete the Phase 1 group submission.
- [x] Confirm grading from the user-provided screenshot: 100/100, five tests passed, 14/14 points. The screenshot does not show the exact submission time.

Archive: [pa1-phase1.tar.gz](assignments/pa1/submissions/phase1/pa1-phase1.tar.gz). Verification details: [PHASE1-REPORT.md](assignments/pa1/reports/PHASE1-REPORT.md). If files change, test again and produce an archive containing the latest version.

## Formal Design Document

**Due October 8 at 23:59 | 12 points | PDF submitted to UBLearns**

**Status: The eight-page template PDF prepared on October 27 is selected as the final submission version. The nine-page formatted alternate and earlier proposal are retained. UBLearns submission is unconfirmed.**

Track: [Milestone 2](https://github.com/QiangWu769/cse421-fall2026/milestone/2) | [Issue #2](https://github.com/QiangWu769/cse421-fall2026/issues/2).

Prepare the formal document using the course `threads.tmpl` template and retain [src/threads/DESIGNDOC](assignments/pa1/pintos/src/threads/DESIGNDOC) in the source tree. Cover the data structures, algorithms, synchronization, and design rationale for **all project components**, including completed and planned designs.

The October 8 deadline preceded the Phase 2 and Phase 3 implementation deadlines. The earlier proposal therefore described those components before their code was complete. The final revision below now describes the completed implementation.

Use the [eight-page template PDF](assignments/pa1/design/PA1-DESIGNDOC-TEMPLATE.pdf) as the final submission version. It contains all 19 required answers, the ASCII nested-donation diagram, and the C2 text table for the completed implementation. The instructor confirmed on [Piazza @135](https://piazza.com/class/mr5d91n9mi73f/post/135): "Use the same template with your updated implementation." The [nine-page formatted alternate](assignments/pa1/design/PA1-DESIGNDOC-FINAL.pdf) and [earlier eight-page proposal](assignments/pa1/design/PA1-DESIGNDOC.pdf) are retained separately. The [implementation notes](assignments/pa1/design/IMPLEMENTATION-PLAN.txt) record the final code and verification.

The supplied assignment gives October 8 as the design-PDF deadline. It does not give a separate deadline for this final revision; October 27 remains the Phase 3 source-code deadline.

- [x] Begin the formal draft and enter every group member's name and UB email address.
- [x] Review the Alarm Clock design against the completed implementation.
- [x] Complete Priority Scheduling questions B1-B7, including multiple and nested priority donation.
- [x] Complete Advanced Scheduler questions C1-C6, including the scheduling example table and fixed-point arithmetic design.
- [x] Check the technical content against the Pintos documentation.
- [x] Retain the earlier eight-page proposal and its completed page inspection.
- [x] Generate the template-format PDF from the completed implementation's `DESIGNDOC` and select it as the final submission version.
- [ ] Confirm group review of the document.
- [ ] Record UBLearns submission confirmation; actual submission status is currently unknown.

Saving source notes on GitHub or including `DESIGNDOC` in a source archive does not replace the separate PDF submission to UBLearns.

## Phase 2: Priority Scheduler

**Due October 14 at 23:59 | 42 points | Autolab**

**Status: Implemented and locally verified on October 9. The user confirmed Autolab submission on October 14; the grade is unconfirmed. All 13 Phase 2 tests, five Phase 1 regressions, and six supplemental edge cases passed locally.**

Track: [Milestone 3](https://github.com/QiangWu769/cse421-fall2026/milestone/3) | [Issue #3](https://github.com/QiangWu769/cse421-fall2026/issues/3).

Requirements:

- Select the highest-priority ready thread and promptly yield when a higher-priority thread becomes ready.
- Wake the highest-priority thread waiting on a lock, semaphore, or condition variable first.
- Handle equal-priority scheduling and the FIFO test requirements correctly.
- Implement priority donation for locks, including multiple and nested donations; revoke the relevant donations when a lock is released.
- Implement `thread_set_priority()` and `thread_get_priority()`, including effective priority and yielding after a priority decrease when required.
- Preserve Alarm Clock behavior and pass `alarm-priority`.

| Test | Points |
|---|---:|
| `alarm-priority` | 4 |
| `priority-change` | 3 |
| `priority-preempt` | 3 |
| `priority-fifo` | 3 |
| `priority-sema` | 3 |
| `priority-condvar` | 3 |
| `priority-donate-one` | 3 |
| `priority-donate-multiple` | 3 |
| `priority-donate-multiple2` | 3 |
| `priority-donate-nest` | 3 |
| `priority-donate-chain` | 5 |
| `priority-donate-sema` | 3 |
| `priority-donate-lower` | 3 |

- [x] Implement priority scheduling and priority-aware synchronization wait queues.
- [x] Implement multiple and nested lock donation and its removal.
- [x] Pass all 13 tests above and all five Phase 1 regression tests on real Bochs.
- [x] Pass six supplemental cases in a disposable source copy: early condition signal, runnable lock contender/retake, semaphore FIFO, condition waiter donation after enqueue, direct interrupt-queue wakeup, and priority-zero wakeup from idle.
- [x] Keep the source `DESIGNDOC` consistent with the final Phase 2 implementation.
- [x] Clean and archive the complete source tree, verify all 625 source files against the working tree, rebuild from the extracted archive, and pass all 18 course and regression tests again.
- [x] Submit to Autolab; user confirmed submission on October 14.
- [ ] Record the Phase 2 Autolab grading result.

See [PHASE2-REPORT.md](assignments/pa1/reports/PHASE2-REPORT.md) for the individual local results. Local success covers the 42-point Phase 2 rubric; it does not establish an Autolab grade. The verified [Phase 2 archive](assignments/pa1/submissions/phase2/pa1-phase2.tar.gz) has a separate [SHA256SUMS](assignments/pa1/submissions/phase2/SHA256SUMS). The original Phase 1 archive is retained unchanged.

## Phase 3: MLFQ Scheduler

**Due October 27 at 23:59 | 37 points | Autolab**

**Status: Implemented and verified on October 27. All nine MLFQS tests and 18 earlier-phase regressions passed, including an independent rebuild and full-suite rerun from the actual submission archive. Autolab submission is pending; no Phase 3 platform grade is claimed.**

Track: [Milestone 4](https://github.com/QiangWu769/cse421-fall2026/milestone/4) | [Issue #4](https://github.com/QiangWu769/cse421-fall2026/issues/4).

Implement the multilevel feedback queue scheduler specified by the Pintos 4.4BSD scheduler requirements. Use the priority scheduler by default and select the advanced scheduler with the `-mlfqs` kernel option.

Requirements:

- Implement `nice`, `recent_cpu`, `load_avg`, and their update rules for computed priorities.
- Follow Pintos Appendix B for formulas, update timing, and fixed-point rounding behavior.
- Do not perform priority donation in MLFQS mode.
- In MLFQS mode, ignore the priority argument to `thread_create()` and calls to `thread_set_priority()`; return the scheduler-computed priority from `thread_get_priority()`.
- Preserve the default scheduling mode and Alarm Clock behavior.

| Test | Points |
|---|---:|
| `mlfqs-load-1` | 5 |
| `mlfqs-load-60` | 5 |
| `mlfqs-load-avg` | 3 |
| `mlfqs-recent-1` | 5 |
| `mlfqs-fair-2` | 5 |
| `mlfqs-fair-20` | 3 |
| `mlfqs-nice-2` | 4 |
| `mlfqs-nice-10` | 2 |
| `mlfqs-block` | 5 |

- [x] Read Appendix B and design the fixed-point operations and scheduler state.
- [x] Implement MLFQS calculations, update timing, and selection through the kernel option.
- [x] Pass all nine tests above and all 18 earlier-phase regression tests on real Bochs.
- [x] Complete independent arithmetic validation: 31 targeted assertions, 53,930 helper comparisons against a rational oracle, and 70,050 scheduler-method comparisons.
- [x] Pass seven supplemental MLFQS groups in a disposable source copy, covering interfaces, inheritance, FIFO, disabled donation, global-tick updates, idle behavior, and second-boundary wakeups.
- [x] Keep the source `DESIGNDOC` consistent with all implemented components, including final timer-update order and integer arithmetic.
- [x] Clean and archive the complete source tree; verify all 626 regular files against the working source and record the checksum.
- [x] Rebuild from the actual extracted archive in an isolated course-image container and pass all 27 tests again with GCC 7.5.0 and Bochs 2.6.11.
- [ ] Confirm group membership for the corresponding Autolab phase, upload, and review grading feedback.

See [PHASE3-REPORT.md](assignments/pa1/reports/PHASE3-REPORT.md) for individual local results. The nine Phase 3 tests cover 37 rubric points locally, not an Autolab grade. Supplemental checks are not additional rubric tests. The [Phase 3 archive](assignments/pa1/submissions/phase3/pa1-phase3.tar.gz) and [SHA256SUMS](assignments/pa1/submissions/phase3/SHA256SUMS) are verified. Earlier phase archives are retained unchanged.

## Project 2: User Programs

**Design PDF due November 23 at 23:59 EST | 10% | UBLearns**

**Complete source due December 11 at 23:59 EST | 90% | Course Autolab**

Project 2 is independent of Project 1. Work is kept in the separate [PA2 directory](assignments/pa2/README.md). The [eight-page revised design PDF](assignments/pa2/design/PA2-DESIGNDOC-REVISED.pdf), prepared December 10 with wording revised December 11, is the final implementation design in the original template and covers all 15 questions. It follows the current source [DESIGNDOC](assignments/pa2/pintos/src/threads/DESIGNDOC). The eight-page [proposal PDF](assignments/pa2/design/PA2-DESIGNDOC.pdf), prepared November 13 and revised November 21, is retained separately. Documentation-only clarifications made December 10 and 11 do not change the kernel code or verified December 9 source archive. Compilation and most implementation work belong in `userprog/`.

The assignment's explicit design deadline is November 23; its less specific "three weeks before" wording does not match the December 11 source deadline. No replacement date has been supplied. Both deadlines use EST (UTC-05:00): November 24 at 04:59 UTC for the PDF and December 12 at 04:59 UTC for source.

Required implementation:

- Parse command-line arguments and construct a checked, single-page user stack.
- Validate user addresses and safely copy strings, syscall arguments, and buffers across page boundaries.
- Implement `halt`, `exit`, `exec`, `wait`, `create`, `remove`, `open`, `filesize`, `read`, `write`, `seek`, `tell`, and `close`.
- Synchronize executable loading and process waiting; support direct-child checks, one wait per child, and cleanup when either parent or child exits first.
- Give each process independent file descriptors, synchronize every file-system access, and deny writes to an executable while its process runs.
- Run all 80 `make check` cases. The grading rubrics include 76: 28 syscall-functionality, 34 syscall-robustness, one no-VM, and 13 base-file-system tests. Run `make grade` from `userprog/build` to inspect the local rubric result.

Preparation and submission checklist:

- [x] Prepare and review the 15-answer design proposal in the original template format.
- [x] Prepare the implementation design PDF in the same template on December 10 and revise its wording December 11.
- [ ] Confirm the original design PDF submission through UBLearns and any required revised-PDF submission. No separate revision deadline has been supplied.
- [x] Implement all 13 system calls, argument passing, memory checks, process lifecycle, and file protection.
- [x] Pass all 80 full-suite cases and all six supplemental groups; local `make grade` reports 100%.
- [x] Clean and package the complete source tree; independently extract, rebuild and pass all 80 tests again.
- [ ] Submit through the course's Project 2 Autolab assessment and retain the grading result before December 11 at 23:59 EST.

Implementation was completed December 9. All 80 full-suite cases and six supplemental groups passed locally; `make grade` reported 100% of the implementation rubric. This is not an Autolab grade or an overall project score. The actual source archive was independently extracted, rebuilt and passed all 80 tests again with local `make grade` at 100%. The [complete source archive](assignments/pa2/submissions/pa2.tar.gz), [checksum](assignments/pa2/submissions/SHA256SUMS), and [implementation report](assignments/pa2/reports/IMPLEMENTATION-REPORT.md) record the verified deliverable and results. Actual design/source submissions and platform grades remain unconfirmed.

## Check every source submission

1. Submit the complete `src/` tree, not only changed files. It must compile with `make` after cleaning.
2. Confirm that every member has accepted the group invitation for the relevant phase. One member's submission applies to the whole group.
3. Upload early to [Autolab](https://autolab.cse.buffalo.edu/) and inspect the result. The course instructions state that **the latest submission determines the score**; check the feedback after each resubmission.
4. Record platform confirmation in the relevant issue. Keep local verification, GitHub storage, and confirmed course-platform submission as separate facts.

Tracking: [milestones](https://github.com/QiangWu769/cse421-fall2026/milestones) | [issues](https://github.com/QiangWu769/cse421-fall2026/issues).

## Dates not yet provided

Dates beyond Project 2 and for quizzes, midterms, and final exams have not been supplied. Add them only after the official course schedule is available.
