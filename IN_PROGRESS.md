# Functions in progress

Machine B (branch match-fanout) started a breadth pass on 2026-11-28 at about 5:00 AM EST: agents are working through every source file that still has INCLUDE_ASM functions, except the four files in the table below. Until this paragraph is removed, treat every other file as taken by Machine B.

Machine A is running the permuter on the four below, about 90 minutes each, from 2026-11-27 at about 6:39 PM EST until about 12:40 AM EST. Do not work on them or their files elsewhere.

Earlier: Machine A's overnight permuter run ended on 2026-11-27 at 5:44 PM EST.

Matched in that run: concatChildTransformAlongChain (src/main/79E80.c), rs_strncasecmp (src/main/08120.c), isPendingChildNpcActive (src/mission_overlay/0F09E0.c).

Still open, with permuter score: getDatItemByName 5, cueMenuScreenAudioB 10, npcRadarDishInit 20, deactivateEffectObject 445. Add a row here before you start so two machines don't work on the same file.

| Function | Source file | Machine | Started |
|---|---|---|---|
| getDatItemByName | src/main/47220.c | A | 2026-11-27 |
| cueMenuScreenAudioB | src/menu_overlay/11B970.c | A | 2026-11-27 |
| npcRadarDishInit | src/mission_overlay/0D8450.c | A | 2026-11-27 |
| deactivateEffectObject | src/main/4D900.c | A | 2026-11-27 |
