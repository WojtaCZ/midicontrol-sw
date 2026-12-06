---
title: comm warm-up wait must service RemoteResync itself (v3 SIGNAL_STARTING)
author: Dev
date: 2026-12-06
branch: main
cost: { minutes: 40, tokens: 343554 }
id: l-9a054a1a
scope: repo
status: active
src: agent
touches:
  - TODO.md
  - docs/SYSTEM.md
  - include/midicontrol/comm.hpp
  - include/midicontrol/protocol/constants.hpp
  - include/midicontrol/protocol/types.hpp
  - src/comm.cpp
  - src/protocol/names.cpp
  - tests/test_comm_organ.cpp
---

## Decided
Comm::waitInterruptible (src/comm.cpp) runs a RemoteResync queued during the organ warm-up immediately (doRemoteResync, then keeps waiting until the deadline) instead of ignoring it until the warm-up ends. A remote reconnecting mid-warm-up must get SIGNAL_STARTING right away (test comm_v3_warmup_sends_starting_then_playing).
## Watch out
Finished/StartupReset/IdleOff/RemoteResync are the "ignorable" kinds that must not abort the wait; any other queued command still interrupts it. The comm ctest takes ~6 min (real sleeps); it is not hung.
