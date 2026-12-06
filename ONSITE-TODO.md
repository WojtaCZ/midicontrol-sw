# On-site TODO (church, Opus 910 organ)

The only open work across all MIDICONTROL repos (midicontrol-fw, midicontroller-fw, midicontrol-sw,
midicontrol-protocol, midicontrol-bootloader, both hw repos). Merged 2026-12-06 from every repo's TODO.md and
from the top-level BENCH-CHECKLIST.md; everything else is done or dropped (git history has the old lists).
Write each result here and in the matching BENCH-CHECKLIST.md item.

Bring: base + remote (charged battery), USB MIDI monitor, laptop with the PC BLE adapter, the church PC.

## 1. Church PC and deployment
- [ ] Install from scratch with `install.sh --tag edge` on the church PC (BENCH 10.2 was done on the dev PC only).
- [ ] Reboot the church PC without logging in: both containers (player and updater) start, status page reachable (BENCH 9.4).
- [ ] Web in the real Docker deployment: the church PC's hostname is accepted (B7, `[WEB] AllowedHosts`).

## 2. MIDI to and from the organ
- [ ] DIN notes in both directions with the organ: base -> organ while a song plays, organ -> base for recording (BENCH 3.4, SYS-REC-02).
- [ ] DIN OUT running status: listen for missing or hanging notes. Fallback: base build with `-DMIDI_RUNNING_STATUS=OFF`.
- [ ] Stuck notes: kill/reset during a song (PC player, and a base watchdog/fault reset); the notes really stop on the organ (BENCH 4.1).
- [ ] Record a song from the organ console and play it back (BENCH 4.5, manual flow m06).
- [ ] Audibility of the manual flows m02 (play from the remote) and m03 (play from the base) on the real organ.

## 3. Organ stops
- [ ] Program numbers: press ST01 and ST60 with the MIDI monitor on the organ OUT; set `ProgramOffset` (-1?) or `ProgramN` (BENCH 4.2).
- [ ] The all-off SysEx works, 100 ms after it is enough, and the stops arrive before the first note (BENCH 4.3).
- [ ] Does power-cycling the organ reset the stops? (BENCH 4.4, open owner question)
- [ ] Manual flow m04: per-song stops heard at the organ.

## 4. Indicator display (light board)
- [ ] Short song codes are right-aligned on the real indicator (BENCH 9.3, C11).
- [ ] Bus sharing with the manual controller: the base's own echo is not taken as foreign, a frame from another sender is mirrored,
      the base never starts a frame while another sender is talking, and on stop the base clears only its own number (A3).

## 5. Bluetooth range
- [ ] Walk the church with the remote, compare the Bluetooth page (signal, link losses, last reconnect) with Coded S8, +15 dBm (BENCH 9.1).
      If S8 is a problem, try S2 (`CSPHY,<h>,04,04,01`). Phones cannot see the remote (legacy advertising off).
