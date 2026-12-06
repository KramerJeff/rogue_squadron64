# Section 5 investigation: P6b (s5cuts, 2026-12-06)

## P6b: `cutsceneDispatchSlotsByFlag`, `src/cinematic_overlay/cutscene_player.c`

### Question

Each frame `cutsceneDispatchSlotsByFlag` rebuilds the cutscene scene tree. The reset loop clears the node of every
entry: for a 0x80 (hob) entry it clears `prev`/`next`/`parent` of `HOB_NODE(i)` (`unk050 + 0xC`), for any other
entry all four words of `ENTRY_NODE(i)` (`gCutsceneEntries[i].unk004..unk010`). The link loop then attaches each
entry whose parent field (`flags & 0x3F`) is not 0x3F with
`cutsceneNodeAddChild(<own node>, ENTRY_NODE(parent))`. If `parent` were a 0x80 entry, its `ENTRY_NODE` is never
cleared (the reset loop only touches `HOB_NODE` for it) and is not part of the tree, so its `child` pointer would
survive from frame to frame. Does any shipped cutscene do that?

### What the C reads

- Per entry, the byte at `cuts_13D8_type + 0x1F` (the low byte of the big-endian `flags` word): bit 7 = hob entry
  (loaded as a model by the loader at line ~994, which is also the only place `unk050` is set), bit 6 unrelated
  here, bits 0-5 = parent index, 0x3F = root (pushed onto the list head).
- The flag byte is never written at run time: `processCutsceneActions` only edits `unk0058[]`, and the logo
  `KOELSCH` cheat and the vehicle swap (lines ~400 and ~2924) only `memcpy` new names into `unk13D8[].unk00`.
  So the shipped file bytes are exactly what the link loop sees.
- Files: `load_cutscene` loads `cuts/id%d_%s` with `intro` / `extro` / `special`.

### What was checked

Extracted the ROM with `tools/audit/host/extract_rom_inputs.py` (into `~/rs64_work/s5cuts/rom`, outside the repo)
and parsed every cutscene file it lists: all 34 of them (`cuts/id0..id15_intro`, `cuts/id0..id15_extro`,
`cuts/id3_special`, `cuts/id19_special`; `cuts/cutsave` is 32 bytes and not a `cuts_file_constant`). Parser:
`~/rs64_work/s5cuts/parents.py`, output `~/rs64_work/s5cuts/parents.txt`. For each file it reads
`unk13D8_active_count` at 0x4A and the 0x4C-byte records at 0x13D8, and for each record with a parent checks the
parent's own bit 7.

### Evidence

- 495 entries in 34 files: 195 hob (0x80) entries, 300 others.
- 312 entries have a parent. **None of the 312 parents is a 0x80 entry**, and no parent index is out of range
  (`>= unk13D8_active_count`).
- Hob entries are always leaves: 193 hang under a non-hob "slave"/"translate_*" node (e.g. `id0_extro`:
  `xwing2_main` (root) -> `xwing2_slave` -> `pl_crafts/xwing_2` (0x81)), and 2 are roots
  (`id19_special` entry 36 `factor` 0xBF, `id5_intro` entry 0 `atpt_imp` 0xFF).
- So `par` passed to `cutsceneNodeAddChild` is always `ENTRY_NODE` of a non-hob entry, whose four words the reset
  loop clears every frame, and which is itself in the tree (pushed or attached). The child list is rebuilt from
  empty every frame. This also confirms the section 8 row "cutsceneNodeAddChild ... (was P6)": `par` is always
  `&gCutsceneEntries[k].unk004`, and in the shipped data `k` is never a hob entry.

### What would happen if a file did it (not reached)

Frame 1 starts from the loader's `rs_memset`, so it links correctly, but to a node outside the tree (the hob's tree
node is `HOB_NODE`, not `ENTRY_NODE`), so the child would not be drawn. On frame 2 the parent's `child` still points
at the first child, whose `next` the reset loop has just cleared: with one child, the append walks to that same
node and sets `n->next = n` (a self-loop, relinked the same way every frame, harmless since nothing walks it); with
two or more children, the first append makes that self-loop and the second spins forever in
`while (p->next != NULL)`, hanging the cutscene. No shipped cutscene has this shape.

### Verdict

**Not a problem.** In all 34 shipped cutscene files (495 records), no entry names a 0x80 (hob) entry as its parent,
and nothing changes the flag byte at run time, so `cutsceneNodeAddChild` is only ever called with a parent node the
reset loop has cleared that frame.
