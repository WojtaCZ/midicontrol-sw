---
title: All open work for every MIDICONTROL repo lives in midicontrol-sw/ONSITE-TODO.md; repo TODO.md files are only pointers (owner 2026-12-06)
author: Dev
date: 2026-12-06
branch: main
cost: { minutes: 12, tokens: 120921 }
id: l-9fcff669
scope: repo
status: active
src: agent
touches:
  - ONSITE-TODO.md
  - TODO.md
  - docker/entrypoint.sh
  - docs/bench-acceptance-docker.md
  - src/recording.cpp
  - tests/test_recording.cpp
---

## Decided
Owner 2026-12-06: the TODOs in all repos must hold only work known to need the church (real organ, indicator, range walk, church PC), merged into ONE list. It lives in midicontrol-sw/ONSITE-TODO.md because the top-level MIDICONTROL folder is not a git repo. midicontrol-fw, midicontroller-fw, midicontrol-sw and midicontrol-protocol TODO.md only point to it.

## Watch out
New on-site items go into ONSITE-TODO.md, not back into a repo TODO.md. Non-site open items were removed on purpose (listed to the owner in chat, still in git history before commit 9ee7153 / fw 486b168 / remote 83aa58b); do not re-add them unless the owner asks. BENCH-CHECKLIST.md (top level, untracked) keeps the result lines; ONSITE-TODO items cite its numbers.
