# Worker brief: matching decompilation of Star Wars: Rogue Squadron (N64, USA 1.0)

You are one of several workers in a breadth pass over the whole game (see `docs/breadth_pass/HANDOFF.md` for the
overall state; you do not need to read it). Each worker owns one or a few C source files; your message names yours.
Your job: turn as many `INCLUDE_ASM(...)` functions as possible in YOUR file(s) into C that compiles to
byte-identical machine code. Nobody else will touch your files while you work, and you must not touch anyone else's.

## Environment
- Repo: `C:\Users\jeffk\projects\rogue_squadron64` (Windows). Read and edit files with the normal file tools.
- All build tools live in WSL. From the Bash tool run them exactly like this (the `< /dev/null` and
  `MSYS_NO_PATHCONV=1` matter; Windows itself has no python):
  `MSYS_NO_PATHCONV=1 wsl -d Ubuntu-24.04 bash -c "cd /mnt/c/Users/jeffk/projects/rogue_squadron64 && python3 tools/check_func.py src/main/XXXXX.c" < /dev/null`
  A command line containing `$variables` or shell loops loses them inside `bash -c "..."`; keep commands literal.
- Three tools (all take the C file path first):
  - `python3 tools/match_queue.py <file.c>`: the functions still in assembly in that file, smallest first, with
    instruction counts and `float` / `jump table` notes.
  - `python3 tools/m2c_func.py <file.c> <func>`: m2c first-draft C for one function, using your file's own types as
    context. A starting point only; it is rarely matching as-is.
  - `python3 tools/check_func.py <file.c> [func ...]`: compiles the file in a private temp dir (under a second) with
    the compiler and flags the Makefile uses for it, and compares every function against a reference object from the
    known-matching build. Prints a status per function (`MATCH`, `asm` = still INCLUDE_ASM, `DIFF score=N`), a
    side-by-side target|yours diff for each function you name, any `PROBLEM:` lines (section sizes, .rodata/.data
    contents, symbol placement), and finally `OBJECT MATCH` or `OBJECT DIFFERS`. `-d` diffs every mismatching
    function. Overrides for experiments: `--cc 272|281`, `--opt O2|O3`, `--cflags=-ffast-math`;
    `<func> --try-compilers` scores one function across the compiler/flag matrix.
- The target assembly of each function is `asm/nonmatchings/<segment>/<file>/<func>.s` (the INCLUDE_ASM line gives
  the folder). Headers are under `include/`. `docs/` has notes on file formats and game systems. Callers of your
  function that are already in C (grep `src/`) are the best evidence for argument and return types.

## Method
1. Run `match_queue.py` on your file. Work smallest-first.
2. For each function: read its `.s`, get the m2c draft, replace that function's `INCLUDE_ASM(...)` line in place
   with your C (keep the order of functions in the file unchanged), run `check_func.py <file> <func>`, and iterate
   on the diff until it says MATCH.
3. Priority: every function up to 200 instructions first, then 201 to 400. Only when all of those are matched or
   drafted, try 401 to 600. Skip anything over 600.
4. Give each function a fair effort (roughly a dozen meaningfully different attempts). If it still does not match,
   restore its `INCLUDE_ASM` line and leave your best draft directly beneath it, like this:
   ```c
   INCLUDE_ASM("asm/nonmatchings/main/XXXXX", someFunction);

   #if 0
   // NON_MATCHING: score N - <one line on what differs, e.g. "regalloc: a1/a3 swapped in the loop">
   void someFunction(void) {
       ...
   }
   #endif
   ```
   Exactly this shape (INCLUDE_ASM line, blank line, `#if 0`, one `// NON_MATCHING:` comment line, the function,
   `#endif`, no nested `#if` inside). A permuter pass picks these drafts up later, so a functionally correct
   near-miss is valuable. A draft must compile when enabled. Do not leave drafts with a score above about 300
   unless the function is otherwise complete and correct.
   If an `#if 0 // NON_MATCHING` draft is already in the file from an earlier pass, it has been through hand work
   and two permuter runs; skip it unless you see the answer quickly.
5. If a decompiled function's constants, strings or jump table now come from the compiler, delete the corresponding
   `INCLUDE_RODATA(...)` line(s) so the data is not emitted twice; `check_func.py` reports `.rodata` problems if the
   layout is off. If a string or constant is ALSO referenced by a function that is still in assembly, the asm
   refers to it by symbol name, so keep the `INCLUDE_RODATA` line and use `extern` in your C (for a float:
   `extern f32 D_main_800XXXXX;`), or leave that function as a draft and say why.
6. Compiler. The default is SN gcc 2.8.1 at -O2; some files are pinned in the Makefile to gcc 2.7.2 and/or -O3 or
   -ffast-math, and `check_func.py` follows the Makefile automatically. If your file has NO function in C yet
   (your message says "compiler unknown"), first run `--try-compilers` on a small function or two. If the file only
   matches with different flags than `check_func.py` uses by default, do all your work with those override flags
   on every `check_func.py` call, end with `OBJECT MATCH` under the override, and say so in your final message: the
   orchestrator will add the Makefile pin. One file uses one compiler setting for all of its functions.

## Hard rules
- Edit ONLY your assigned `.c` file(s). Do not edit any header, the Makefile, the yaml, linker scripts, symbol
  files, tools, or any other source file: other workers are editing other files right now. If you need a new
  struct, extern or prototype, declare it locally near the top of your `.c` file. If an existing shared header
  declaration is wrong for your function, work around it locally (a cast, a local extern in a block, or
  `#define name name_hdr` around the `#include`) and note it in your report file.
- `include/common.h` only gives you `INCLUDE_ASM`; add `#include "PR/ultratypes.h"` (and other headers) yourself if
  the file has no types yet.
- Do not rename functions or global symbols.
- Never run `make`, `splat`, or any git command that changes the tree (no checkout, stash, restore, reset, commit,
  add). Never write into `build/`.
- Leave `fake_func_*` INCLUDE_ASM lines alone; they are padding, not functions.
- Do not break what already matches: each of your files must end in a state where `check_func.py <file>` prints
  `OBJECT MATCH`. Re-run it after every change you intend to keep, and before you finish.
- Do not spawn sub-agents. No brute-force scripts that hammer the compiler in a loop, and no permuter: a dozen
  other workers share this machine.
- Do not claim a match that `check_func.py` did not print.
- Helper scripts and scratch files: never put them in the repo. Use your session's scratchpad directory, in a
  sub-folder named after your first file (for example `...\scratchpad\work\94A80\`); if you have no scratchpad, use
  `~/rs64_work/94A80/` inside WSL. Workers sharing one folder have overwritten each other's `try.sh` before, so
  never run a script you did not write yourself in this session.

## Matching hints for these compilers (SN-patched GCC 2.7.2 / 2.8.1, -G0 -mips3)
General:
- Register allocation follows declaration order, first-use order of locals and the exact expression shape. Try
  reordering declarations, introducing or removing temporaries, reusing one variable for two values (or splitting
  one into two), and changing `for` / `while` / `do-while` and `if` nesting to mirror the target's branch layout.
- Types matter: `u8`/`s8`/`u16`/`s16` pick `lbu`/`lb`/`lhu`/`lh` and the `andi` / `sll;sra` extensions; signed vs
  unsigned comparisons pick `slt` vs `sltu`; struct field access vs pointer arithmetic changes addressing.
- Look at how already-matched functions in the same file (and in neighbouring files of the same segment) express
  the same idioms, and reuse their struct types and inline helpers before inventing new ones.

Tricks that produced matches earlier in this project:
- Index-first pointer arithmetic: `(i + (s32 *)base)[N]` gives `addu (idx, base)` where `base->arr[i]` gives
  `(base, idx)`.
- Small helpers were often `inline` in the original. A hoisted `addiu aN,sp,M` at the start of a block, or the
  same instruction sequence appearing in several functions, usually means an inlined function with a local struct.
  Mark the helper non-static `inline` (gcc still emits the out-of-line copy and inlines it into later callers), or
  `static inline` if no out-of-line copy exists. Whether the inline is called with a literal or with a variable
  changes the code inside it (a constant argument stays addressed off the inline's frame pointer register).
- Macro-style `do { ... } while (0);` around a short statement group (list insert, a pair of stores, a run of
  calls) changes scheduling and has been the missing piece several times.
- Storing a comparison first, `r = a == b; if (r) {...}`, or reusing an existing local for it, can flip a register
  pair. Going through a `void *` temporary for one call result can do the same.
- Duplicate return blocks being merged: use a `ret` variable for the outer returns and keep a direct `return 1` in
  the inner path. `goto` to a shared error label when the target has its error blocks after the main path. An
  early `return X` after an `if` sometimes gives the target layout where `if/else` does not.
- Stores into a stack array or struct: write them in the target's store order.
- SN gcc folds constant float expressions, so an unfolded `mul.s` in the target means the operands were variables.
  Float literals are emitted to .rodata in instruction order, so the literal order in rodata tells you the
  evaluation order.
- Big-endian byte pairs: `(u16)((p[0] << 8) | p[1])`. Ceiling division: `(a + (d - 1)) / d`.
- A `u8` local assigned once gets an in-place `andi 0xFF`; reusing one `u8` variable for several reads makes it a
  longer-lived pseudo and changes registers.
- `x + (y != 0)` gets folded into a branch; putting the comparison in its own statement keeps the `sltu`.
- A C `switch` emits its jump table into this file's `.rodata`. If `check_func.py` then reports a rodata problem
  because the original table lives in a different segment's rodata, leave the function as a draft and note it.
- Relocations are compared by symbol name. When the asm reaches the fields of one global table through separate
  symbols (D_xxx_80130000, ..04, ..08), declare one extern per symbol (with a small "view" struct of the right
  stride if it is indexed) instead of one struct array.
- A hoisted float constant that the target loads from an existing rodata symbol matched when declared
  `extern const f32 D_...;`.
- Rodata bookkeeping. Every file now owns its rodata. A function still in assembly carries its own strings, floats
  and jump table inside its `.s` file, so when you turn it into C the compiler must emit the same bytes at the same
  place: write real literals (`"fonts/%s"`, `0.5f`) and a real `switch`, not `extern` references to `D_...`
  rodata symbols (in gcc 2.8.1 files an `extern` float load also uses a different register than a literal).
  If `check_func.py` then reports `PROBLEM: .rodata: size ...`:
  - too big: a literal is emitted twice. Delete the `INCLUDE_RODATA(...)` line (or the `__asm__` `.word` block
    marked TODO) for the symbol your C now emits, and replace any `extern` use of it with the literal.
  - too small by 4-12 bytes at the end of the file: the target has garbage words in the alignment padding after
    the last literal (look at the end of the function's `.s`, after `enddlabel`). Emit them at the very end of the
    file: `__asm__(".section .rodata\n" ".word 0x2E020010\n" ".section .text\n");`
  - a symbol used by another function that is still assembly must keep its `INCLUDE_RODATA` line and symbol name;
    then use `extern` in your C, or leave your function as a draft and say why.
  Exception: `src/main/controller_si_polling.c` and `src/main/effect_objects.c` still have part of their rodata in separate assembly
  segments; there, identical instructions with only literal relocations differing means stop and leave a draft
  marked `rodata-blocked`.
- `sqrtf` only becomes `sqrt.s` without a NaN check in files built with `-ffast-math`. In other files a bare
  `sqrt.s` in the target has matched with what was probably an inline-asm sqrt in the original headers:
  `static inline f32 sqrtfAsm(f32 x) { f32 r; __asm__ volatile("sqrt.s %0,%1" : "=f"(r) : "f"(x)); return r; }`
  Use exactly this name and form. When the target schedules other instructions across the `sqrt.s` (a volatile
  asm is a barrier), use the non-volatile form, approved by the owner on 2026-12-04, under exactly this name:
  `static inline f32 sqrtfAsmMovable(f32 x) { f32 r; __asm__("sqrt.s %0,%1" : "=f"(r) : "f"(x)); return r; }`
  It matched `normalize_vector`, `quatFromAxisAngleSafe`, `convertMat3x4ToQuat` (main/math_vec_trig) and
  `buildOrientedFaceGeometry` (main/display_list_builder). Statement order can change once the barrier is gone: `normalize_vector`
  needed its divides back in v[0], v[1], v[2] order.
- `fabsf` the same way: when the target's `abs.s` stays where the source puts it (not moved into a branch delay
  slot, no other instruction such as a loop's `i++` scheduled across it), the original was probably an inline-asm
  abs. Use exactly
  `static inline f32 fabsfAsm(f32 x) { f32 r; __asm__ volatile("abs.s %0,%1" : "=f"(r) : "f"(x)); return r; }`
  It matched `computeCraftSelectTurnFromInput` in mission_overlay/player_craft_physics. `sqrtfAsm`, `sqrtfAsmMovable` and `fabsfAsm` are the
  only inline assembly allowed for code: never write other instructions in `__asm__` to force a match.
- gcc 2.7.2 files: whether a global is reloaded after a store depends on its MEM_IN_STRUCT flag. If the target
  reloads where yours does not (or the reverse), access the same symbol through a struct view cast at the use
  (`((struct { u8 v; } *)&D_x)->v`) or through a plain scalar pointer. `__asm__("D_x")` alias declarations are
  not allowed (removed tree-wide in the 2026-12-06 audit); more replacements are in the depth brief, "Replacing
  matching tricks".

## What to hand back
1. Write detailed notes to a report file in the repo (this is the one file besides your `.c` that you may write):
   `docs/breadth_pass/reports/<your first file's base name>.md`
   If a report from an earlier worker is already there, read it first (it lists what was tried and what is
   blocked) and append a new section under a `## Second pass` heading instead of overwriting it.
   Put there: per-function notes on near-misses, local structs/externs/prototypes you added, header declarations
   that are wrong, yaml/Makefile changes that would unblock more functions, and reusable tricks.
2. Your final message is all the orchestrator sees. Keep it under 30 lines, exact, in this form (one block per file):
   ```
   FILE: src/...
   MATCHED n: name (insns), name (insns), ...
   DRAFTS n: name score N, ...
   NOT ATTEMPTED n: name (insns), ... - reason
   COMPILER: default as built | needs override: <exact check_func flags>
   NEEDS ORCHESTRATOR: none | <Makefile pin, yaml change or tool bug, one line each>
   FINAL CHECK: <the last two lines of check_func.py output for the whole file>
   ```
