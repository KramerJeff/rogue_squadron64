# Worker brief: naming and documenting a subsystem

For the naming waves of [the roadmap](../ROADMAP.md#naming-and-documentation-plan), finished 2026-12-13; kept for any
later naming work. The code already matches; the
goal is code a person can read. Names never change code, so every file must still give `OBJECT MATCH` when you are
done. Read the roadmap's "Conventions" before you start; they are the rules for every name.

Environment, as in `CLAUDE.md`: read and edit files with the normal file tools on Windows; run Python only in WSL:

```
MSYS_NO_PATHCONV=1 wsl -d Ubuntu-24.04 bash -c "cd /mnt/c/Users/jeffk/projects/rogue_squadron64 && <command>" < /dev/null
```

Never run `make`, `splat`, `check_func.py --snapshot` or git. Other workers are editing other files at the same time.

## Phase 1: propose global names (read-only)

Your assignment lists your files and the `D_*` globals and `func_*` functions they own (the owner is the file that
defines a function, else the file that uses a global most; `python3 tools/naming_progress.py --files <your files>`
prints the list with the other files that use each name). For each one, read every use, in every file, and decide
what it is from who writes it, who reads it, its type and its units.

- Globals `gCamelCase`, functions `lowerCamelCase` starting with a verb. Tables may drop the `g` when the existing
  names already do. Name what the code shows; when only part is known, name that part
  (`sceneViewSlots`, not `cameraManager`). When nothing is known, leave it: a wrong name costs more than none.
- A name must be unused: grep it as a whole word in `src/`, `include/` and `symbol_files/`. It must not be a C
  keyword, a libc name, or the stem of a header file in `include/`.
- libultra, zlib and MusyX symbols take their SDK names (the MusyX names are in `docs/HISTORY.md`, "MusyX wave").
- Existing named neighbours are the best evidence of style: `gGameSettings`, `playerCraftHobObjectNames`.
- **Wrong names.** An existing function or global name in your files that the code contradicts (wave 1 found a
  function named as a heap dequeue that emitted a textured face, and font code named `*PlayerAnim*`) goes in the same table,
  `oldName = newName | evidence`. Only for a clear contradiction, not for taste.

Do not edit anything in phase 1. Write your table to the file your assignment names, one line per name:

```
D_main_bss_80XXXXXX = gLevelTerrain    | filled from the level HMP in terrain_grid_raster.c, read by every terrain sampler
func_main_80XXXXXX = updateSkyLayers  | called once per frame from the scene renderer; walks the sky layer list
```

`old = new | evidence`, nothing else on the line, and no line for a name you leave. Below the table, under a
`## Fields` heading, you may list field names for structs declared in shared headers (`include/*.h`) as
`StructTag.unkXX = newName | evidence`, only where the meaning is clear. Then stop and hand back a short summary.
The orchestrator reviews the tables and applies every global rename at once (symbol files, every source file,
re-split, build, hash).

## Phase 2: local names and documentation (your files only)

You will be resumed once the globals are applied; your files then already use the new global names. Now, in your own
files only:

1. **Static functions and statics** named `func_*` / `D_*` that the tools did not cover (they are not in the map):
   rename them in your file.
2. **Struct fields** of structs defined in your `.c` file, or in your file's own header
   `include/<segment>/<file>.h` when no other `.c` file uses that struct (grep the tag). Shared headers
   (`include/*.h`, other files' headers) are not yours: list those field names in your hand-back instead.
3. **Parameters** (`argN`) and **locals** (`var_s0`, `temp_v0`, `sp20`...) of the functions in your files. Name
   what the code shows; keep a generic name (`i`, `ptr`, `value`) when that is all that is known.
4. **`#if 0` drafts** get the same names as the code they draft.
5. **Top-of-file comment**: two to six lines before the first `#include`, saying what the file does, its main
   structs and its entry points (the functions other files call). Plain `//` lines.
6. **Docs**: where your names make a note in `docs/` clearer (`npc_stuff`, `hud_stuff`, `menus`, `hmp_files`...),
   correct it. Never edit `docs/HISTORY.md`.

Rules for phase 2:

- Change names and comments only. Never change a type, an expression, the order of declarations, a cast or a
  `register` keyword. Never add or remove a variable.
- A new local or parameter name must not shadow a global or a macro the function uses, and must not be a type
  name. A field name must be unique in its struct.
- Matching comments that explain a trick (`// TODO(revisit)`, `// original game bug, kept to match`) stay.
- After each file: `python3 tools/check_func.py <file>` must end in `OBJECT MATCH` (grep for `^OBJECT`; a file
  that fails to compile prints no `OBJECT` line). Fix or revert anything that does not.

Hand back: per file, `OBJECT MATCH` as printed, how many names you changed, and the `## Fields` list of shared
header field names you propose (`StructTag.unkXX = newName | evidence`, with the header path).

## Lessons from waves 1-8

- **Evidence that worked.** Who writes and who reads; the SDK layout when the code is MusyX, zlib, IJG or libultra
  (match the struct field for field); a neighbouring struct with the same layout (`CameraSetup`, `SceneLight`);
  for level scripts, the subtitle of each voice id (`voiceIdtoTextIdMap` in `speech_playback.c`, then
  `docs/text_files/unmasked_text.txt`). Name a file's top comment for what the code does even when the file name says
  otherwise (`tow_cable.c` is the tow cable); never rename the file.
- **Fields in a shared header.** Many structs reuse the same `unkXX`; confirm the variable's type before calling a use
  a use of your field. A field read at an offset other than its comment's is worth a note, not a silent rename.
- **What to leave.** Rodata constants still pulled in with `INCLUDE_RODATA`, padding words, globals that are only ever written, and fields whose real fix is a type change (list those).
- **Shell.** Write doc text with the file tools: backticks inside `bash -c "..."` run as commands.
- **Wave 9.** A data table whose words decode as MIPS instructions (`0x27BD....`, `0x03E00008`) is padding split as
  data: leave it. Name an empty stub only if something other than its callers shows its purpose. File-local layouts
  are best named from a struct elsewhere with the same offsets (`NpcCtxInit` for particle emitter templates,
  `CameraSetup` for view setups, `CraftShadow` for shadow params, `GuidedSetMsg` / `CueSetMsg` for message 0xA),
  and from the parameter names of the function a template's fields are passed to (`initActorAsType1`).
