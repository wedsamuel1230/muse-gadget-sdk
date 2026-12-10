# Pipeline

```text
recover -> discover -> define -> plan -> build -> verify -> learn
```

One stage, one owner, one gate. A stage writes artifacts into the repository so
a fresh session resumes without replaying the chat. This file is the
repository's copy of the pipeline; `AGENTS.md` says what the code is.

## Choosing a session shape

- **Single session** when the work touches one subsystem, at most a handful of
  files, and one check proves it (a board profile, a bug fix, a doc change).
- **Multi-session** when a stage needs more than one context: several vertical
  slices, a hardware bring-up needing tests, or work split across `esp32/`,
  `linux/` and `protocols/`. Then Plan publishes tickets and Build takes one
  ticket per fresh context.

Start at the earliest stage whose artifact or gate is missing.

## Stages

| # | Stage | Artifact | Gate |
|---|---|---|---|
| 0 | Recover | `memory-bank/activeContext.md` | `projectbrief.md`, `activeContext.md`, `SESSION.md`, `master-plan.md` read |
| 1 | Discover | `memory-bank/plans/<date>-<feature>/discovery.md`, `research/` | Frontier empty; every research question answered, parked with an owner, or `[INFERENCE]`-marked |
| 2 | Define | `.../spec.md` | Seams named; ambiguity resolved; requirements testable |
| 3 | Plan | `.../tickets.md` | Every ticket has acceptance criteria and blocking edges; Wed approves the graph |
| 4 | Build | Code, commits, `.../verification.md` rows filled as they pass | Frontier empty; the covering checks pass |
| 5 | Verify | `.../verification.md`, findings | Every requirement row has a command and recorded output; findings fixed |
| 6 | Learn | `memory-bank/SESSION.md`, `memory-bank/logs/YYYY-MM-DD.md`, `activeContext.md` | `Verified` names commands and results |

## Stage detail

### 0 Recover

Read in canonical order. Resume from `activeContext.md`; do not re-read the
whole repository. If `SESSION.md` exceeds 20 date entries, archive the oldest
and keep the latest 10.

### 1 Discover

Facts are the agent's job, decisions are Wed's. Ask only questions whose
answers change the code, in one round. Research primary sources (vendor
schematic, vendor firmware, ESP-IDF headers, this repository's existing
boards) and cite them. Record alternatives and the decision in `discovery.md`.

### 2 Define

Synthesize issue + research; do not interview again. Name the seam that proves
the change: for a board profile that is `tools/muse/board.sh build <alias>`
plus the host tests, and for logic a host test in `esp32/tests/`.

### 3 Plan

Cut vertical slices that each end in an observable check. A slice must fit one
context and touch one layer. Order by blocking edges; publish blockers first.

### 4 Build

Work the frontier: any ticket whose blockers are done. Keep each session's
work behind its own check. Run no check while edits are still coming; run the
covering check after the last edit. Firmware builds are slow: run one board
build at the end, not per file.

### 5 Verify

Two axes:

- **Standards** — the diff against the directory's `AGENTS.md` conventions:
  naming, license headers, pin citations, no dead code, no second convention.
- **Spec** — every row of `verification.md` names a command and its result.

The repository checks:

| Scope | Command |
|---|---|
| ESP32 host suite | `cd esp32 && python3 -m unittest discover -s tests -p 'test_*.py'` |
| One board | `cd esp32 && tools/muse/board.sh build <alias>` |
| Simulator | `cmake -S esp32/simulator -B build/simulator -G Ninja -DCMAKE_BUILD_TYPE=Debug && cmake --build build/simulator && ctest --test-dir build/simulator --output-on-failure` |
| Web flasher | `node --test web-flasher/tests/*.test.mjs` |
| Linux SDK | `cd linux && python -m pytest -q` |

Fix findings before claiming done. Never delete or narrow a check to make it
pass; record a skipped check as skipped, with why.

### 6 Learn

Update `activeContext.md` with the next action; append or update today's
`SESSION.md` entry (objective, actions, `Verified` with command + result,
decisions, lessons, status); write `logs/YYYY-MM-DD.md` when detail matters.
Distil at most three lessons; revise `projectbrief.md` only for durable facts.

## Context hygiene

- Stages 1-3 stay in one unbroken context until tickets exist.
- Build: one ticket per fresh context. Stop when the covering check is green.
- Pre-compaction: write `activeContext.md` first, always.

## Concurrency

- `SESSION.md` is append-only, in date order.
- `activeContext.md` has one writer; re-read before writing.
- Commit before a different agent takes the bank over.

## Artifact map

| Artifact | Path |
|---|---|
| Discovery | `memory-bank/plans/<date>-<feature>/discovery.md` |
| Research note | `memory-bank/plans/<date>-<feature>/research/<topic>.md` |
| Spec | `memory-bank/plans/<date>-<feature>/spec.md` |
| Tickets | `memory-bank/plans/<date>-<feature>/tickets.md` |
| Verification | `memory-bank/plans/<date>-<feature>/verification.md` |
| Session | `memory-bank/SESSION.md` |
| Daily log | `memory-bank/logs/YYYY-MM-DD.md` |

## Anti-patterns

- Discover skipped: the spec invents requirements.
- Uncited pins or part numbers: a board profile that boots to a black screen.
- Plan skipped: Build repeats work and loses blocking edges.
- Verification without a command and its output: the claim is decoration.
- Learn skipped: the next session replays the chat.
