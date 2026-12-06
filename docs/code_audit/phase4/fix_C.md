# Worker C: src/main/display_list_builder.c (gcc 2.7.2 -O3)

Line numbers are from before any edit.

| file:line | function | what it was | outcome | what was tried / how |
|---|---|---|---|---|
| display_list_builder.c:18 | recordDeferredDrawRefC/D | `extern u8 D_main_bss_801163BC_s __asm__` scalar view of the `u8[]` count | **replaced** | One declaration `extern u8 D_main_bss_801163BC;`. C/D use it directly (lui/%lo per access, as the alias did). A/B, which want the address in a register for load+store, use a local `u8 *count = &D_main_bss_801163BC; D_..B8[(*count)++]`. `(*(u8 *)&x)++` is folded back to `x` (score 8); `(*(u8 *)arr)++` and `arr[0]` give the register form, so the array declaration could not serve C/D. |
| :98 | heapWalker | `struct { u8 v; }` alias of 8011A899 | **replaced** | Cast at the use `((struct { u8 v; } *)&D_main_bss_8011A899)->v` for the five reads after the list stores (in-struct, reloaded after each store). A local `u8 *frame` pointer is folded to the symbol by CSE (score 14/55). |
| :99 | heapWalker | second `struct { u8 w; }` alias (separate SYMBOL_REF) | **replaced** | The six frame-list pointer assignments became `static inline void selectFrameDLLists(void)` (in-struct cast read of the index inside); the inlined body gives the symbol an address of its own. The same helper now also replaces the identical six lines at the end of three emitters (old :2340, :2464, :3130); all still match. A plain read in the helper fails (sched1 hoists it above the stores, score 55). A struct-typed declaration of 8011A899 for every use breaks submitGfxFrame's `^= 1` (score 5), which needs the plain scalar form. |
| :917 | timeSnapshotFiller | `u32 osClockRateWords[2] __asm__("osClockRate")` | **replaced** | Real `u64 osClockRate` (PR/os_system.h), low word `((u32 *)&osClockRate)[1]` as `OS_CLOCK_RATE_LO`. `(u32)osClockRate` loads both words (score 33). |
| :921 | timeSnapshotFiller | second osClockRate alias (separate SYMBOL_REF) | **replaced** | `static inline f32 cyclesToSec(u32 c)` used for the three tick-to-seconds conversions (the first one too). The swapA/swapB divisions stay as expressions: through the helper they lose the shared address register (score 19). |
| :923 (and cat. 4 :923) | timeSnapshotFiller | `extern volatile f32 D_main_bss_8011A8F4_v __asm__` | **replaced** | Not needed: plain reads of `D_main_bss_8011A8F4` match. |
| :3204 | processSceneNode | `struct { s32 v; }` alias of 8011A894 | **replaced** | Cast at the use, the same form the frame-counter update already uses (:3843). |
| :2270 | submitSceneNodeRender (inventory says closeFaceColLoad) | empty `do { } while (0);` barrier | **kept with comment** (`// Matching trick, no legitimate form found yet: ...`) | Without it: score 2 (sched2 puts the 256.0f load in the reload's latency slot). Tried: j line inside the clamp's do/while (7), same with `256.0f * z` (7), z load inside too (40), z loaded before `if (arg4)` (14), clamp as static inline on `world[3][2]` (102, two shapes) or on `j` (60). Earlier session (report) also tried a dead float clamp (2), an int dead test (2), `do { z = ...; } while (0)` (34). Permuter: `permute_func.py` refuses (no asm/nonmatchings .s for a matched function); an older run in ~/permuter_runs had base scores ~52000, so it is not usable on this giant anyway. |
| :2275 | submitSceneNodeRender | do/while(0) around the j clamp | justified (comment already present) | no change |
| :2950 | renderLitMeshFaceGroup | do/while(0) around the LUT word | justified (comment already present) | no change |
| :608 | setActiveRenderListPtr | "Matching trick" comment on the written-out gDPFillRectangle | justified (comment already present) | no change |
| :950 | timeSnapshotFiller | in-struct cast store to 8011A8F4 | **justified**, comment rewritten | Still needed (score 22 as a plain store). See proposal 1 for a struct that removes it. |
| :960 / cat. 4 :962 | timeSnapshotFiller | volatile cast read of FbArbiter.minRetraces | **justified**, comment rewritten | Comment now says the VI retrace thread really updates it and that the cast is local (FbArbiter is not volatile). |
| cat. 4 :1075, :1076 | submitGfxFrame | `volatile u8 *flag, *flagE` locals | **justified**, comment extended | Says the scheduler flags are really shared with the interrupt side (SpSchedFlags is volatile). |
| :1124 | submitGfxFrame | `(*(u32 *)&D_main_bss_8011A890)++` non-struct access | **justified**, comment rewritten | Cast at the use of the one-field-struct declaration. |
| :2665 | renderUnlitMeshFaces | sqrtfAsmMovable | approved, untouched | |
| :985, :4110, :1279, :1797, :2007 | | legitimate rows | untouched | |

Replaced: 7 aliases (6 inventory alias rows + the category-4 duplicate of the volatile alias). Kept with comment: 1
(the empty do/while). Justified: 8 rows (4 already commented, 4 comments added or rewritten).

## Proposed edits for other files

None required: all changes are in `src/main/display_list_builder.c`, no header, symbol or reloc change.

Optional follow-up (orchestrator, needs a full build + hash + re-snapshot because only relocation names change):

1. Replace in `src/main/display_list_builder.c` the two declarations
   `extern f32 D_main_bss_8011A8F4;` and `extern struct FrameTimeAccum D_main_bss_8011A8F8;` by one
   `extern struct FrameTimeAccum D_main_bss_8011A8F4;` with `struct FrameTimeAccum { f32 count; f32 a; f32 b; };`
   (frame count + two sums; averages are sum / count), and write `D_main_bss_8011A8F4.count = n;` in place of the
   cast store. Tested: timeSnapshotFiller instructions identical, check_func score 2 from relocation names only
   (`D_main_bss_8011A8F4+0x4` where the ref has `D_main_bss_8011A8F8`). No asm file references 8011A8F8 that I
   know of, so no reloc_addrs.txt line should be needed; `symbol_files` would keep 8011A8F8 harmlessly.

## Final check

`python3 tools/check_func.py src/main/display_list_builder.c`:
`src/main/display_list_builder.c: 77 matched in C, 1 still asm, 0 not matching` / `OBJECT MATCH`
(the 1 asm is `fake_func_800186D8`, alignment padding).

## Reusable lessons (for the depth brief)

- gcc 2.7.2 address forms: a plain scalar global's MEM uses its DECL_RTL symbol directly (`lui`/`%lo` at every
  access). Array elements, struct fields and pointer dereferences go through `memory_address`, which puts the
  constant address in a pseudo that CSE shares (`lui; addiu r; lbu 0(r); sb 0(r)`). For the register form of one
  scalar read-modify-write, `T *p = &g; (*p)++;` gives it with no pun. A local pointer does not give MEM_IN_STRUCT
  though: CSE folds it back to the symbol, so for in-struct ordering keep the struct-view cast.
- An `__asm__` alias used only to get a "separate SYMBOL_REF" for one late read can usually become a
  `static inline` helper around that read and the statements after it: in an inlined body the symbol address is not
  CSE'd with the caller's. Look for the same statement block elsewhere in the file; here the helper fitted four
  functions.
- `(u32)u64global` loads both words in gcc 2.7.2; `((u32 *)&g)[1]` loads only the low word, the same rtx as a
  `u32[2]` alias.
- Before replacing a volatile alias, test the plain declaration: here it was not needed at all.
