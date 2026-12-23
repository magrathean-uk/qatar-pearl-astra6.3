# Bend relief: a queued car crawls out of an opposing driver's turn

Owner files: `src/BendRelief.inl`, `tests/BendReliefTest.cpp`, `tests/check-bendrelief.sh`.
Integration (job `hook.patch`, four lines in `src/Motion.cpp`): `#include "BendRelief.inl"` after `PartnerGap.inl`;
`float creepLeft = 0;` in `Car` after `backLeft`; `bendReliefPlan(int(i));` right after `easeBack(int(i));` in the
traffic step; `if (bendReliefStep(int(i), dt, B, grid)) continue;` right before the `backLeft` reverse block.

## The measured jam
Mac native, key V, seed 3201, density 1, 3ac1426: the Cruiser stands at -2028.70,438.53 from 898.8 s to 1520 s.
1162 on 5032 s 21.4 waits for its turn to 13516; the Cruiser stands behind it (5032 s 14.3). On the opposite lane 5031,
1173 (s 18.7, already in the bend) queues 2.16 m behind 1161 (s 26.3), which queues 2.02 m behind 1168 (s 33.4).
The wait cycle has 8 members (1162, 1173, 1161, 1168, 1149, 1163, 1129, Cruiser). easeBack backs 1173 alone 11 m
(t953..965), 1162 switches its wait to 1161, nothing else changes, 1173 rolls forward again and by t975 the queue
has reformed; the cycle repeats every 28 s (motion-arm V-3201.log, ringStudio36).

## Physical cause (replay, real map)
1162's real swept body (no margin, 0.125 m samples) passes 1161 at 0.262 m, 2.25 m into its travel; the 0.35/0.4 m
sweep margins block it. Backing 1161 makes it worse (0.206 m at 2 m back; 1162's sweep never clears 1161 anywhere
from 1 to 14 m back), so adding 1161 to 1173's withdrawal cannot work (tried, measured, dropped). Forward it clears:
0.407 m at +0.5 m, 0.622 m at +1.0 m, 0.851 m at +1.5 m, and 1161 has 2.02 m to 1168.

## Rule
`bendReliefPlan` gives a standing car a crawl forward along its own lane, the smallest 0.25 m multiple up to 1.5 m
whose end pose clears the waiting driver's sweep with the 0.4 m withdrawal margin. Only when the car stands 4 s, is
on a lane (not a connector), not backing, crawling, passing or giving way; a standing driver (idle >= 1 s, not on
this lane or entering/leaving it) waits on it inside a standing wait cycle and its sweep is blocked by the car now
(the 0.35 m test easeBack uses to pick a partner); every planned pose keeps the full 0.3 m cushion from every other
car and the Cruiser (reverseClear with no exemptions), stays at the car's height and keeps the nose short of the
give-way line (`reliefLimit`; the lane's end when no turn is chosen), so a crawl never enters a junction without the
yield check. On a link shorter than a car the nose is past the line already; there the crawl may use the whole link, as `check-bridgewait` needs.
`bendReliefStep` moves it at 1 m/s like a withdrawal with the same per-step 0.1 m box and sweptBlocker; any refusal
ends the crawl where it stands. No ids, lanes, places, seeds, timeouts or player special cases.

## Evidence (Linux hostman pearl-bendrelief, `bash tests/check-bendrelief.sh`)
Replay of the recorded 953.025 s snapshot (10 cars placed within 0.000 m of the log, Cruiser at its logged pose),
120 Hz, 60 s, physical gaps asserted every substep:
- Ablation (`-DPEARL_BENDRELIEF_ABLATE`, stock): 1173 backs 11.00 m, queue reforms, 1162 never leaves 5032,
  Cruiser moves 0.0 m, 0 hits, minimum car gap 0.889 m, Cruiser gap 0.661 m.
- Remedy: 1173 backs 11.00 m, 1161 crawls 0.75 m (from 3.49 s), 1162 leaves 5032 at 13.10 s, queue does not
  reform, Cruiser moves 12.0 m, 0 hits, minimum car gap 0.398 m, Cruiser gap 0.661 m.
- Unit cases on the post-withdrawal arrangement: plan 0.75 m; refused when the leader ahead is inside the cushion,
  the car stands at its give-way line, rolls, has stood under 4 s or backs, the partner rolls, there is no wait cycle, nobody waits on the car,
  or the Cruiser stands in the cushion ahead.

## Not covered
Mac native rerun of key V seed 3201 with the hook (lead's gate). The Cruiser's next 48 s after 12 m in the replay
were not analysed.
