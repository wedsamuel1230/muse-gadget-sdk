# Project Brief

## Goal

Fork of `facebookincubator/muse-gadget-sdk` (`wedsamuel1230/muse-gadget-sdk`)
used to develop Muse Home Link device profiles and features, starting with an
ESP32-S3-DevKitC-1 + ST7789 2.0" board profile (fork issue #1) intended as an
upstream contribution.

## Constraints

- Platform: ESP-IDF **v6.0.3** for `esp32/`; Python 3 for host tests and
  `linux/`; Node for `web-flasher/`; Bun/uv only for tooling.
- No hardware attached to this machine: a board profile is proved by the host
  suite plus a clean firmware build, never by booting it.
- Upstream (`facebookincubator/muse-gadget-sdk`) reviews hardware additions
  through a proposal issue first; this fork's issue #1 is that proposal.
- Board naming, pin citation and overlay rules come from
  `esp32/devices/AGENTS.md`; nobody gets a second convention.

## Stakeholders

- Wed (`wedsamuel1230`): owner of the fork, decides scope and hardware.
- Upstream maintainers: reviewers of any PR sent from this fork.

## Definition of Done

- [ ] The covering checks pass after the last edit, with output recorded.
- [ ] `memory-bank/activeContext.md` names the next action.
- [ ] `memory-bank/SESSION.md` carries a `Verified:` line per session.
- [ ] Docs/overlay names match the code (board name, alias, Kconfig id).

---
## Lessons Learned

<!-- [P0][LESSON] ... -->

---
*Created: 2026-12-10 | Last Updated: 2026-12-10*
