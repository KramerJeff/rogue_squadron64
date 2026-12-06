# Section 5 investigation: P3b and P14 (s5nulls, 2026-12-06)

Read-only investigation of two "Possible" items from `docs/code_audit/ISSUES.md` section 5. Scratch scripts are in
`~/rs64_work/s5nulls/` (WSL): `hobflags.py` (meshdef1 flag survey of every HOB in the ROM), `hobcount.py` (HOB
manifest coverage), `luiscan.py` (scan of the remaining `asm/nonmatchings` for high flag words stored to offset 0xC).
The HOB inputs are the decompressed streams already extracted by `tools/audit/host/extract_rom_inputs.py` to
`~/rs64_audit/host/inputs/zz/`.

## P3b: `commitMeshDrawBatchRefs` (`src/main/display_list_builder.c`)

**Question.** `renderLitMeshFaceGroup` sets `flags |= 0x10` (when `flags & 8`) but never fills `col[]` (`c[]`) or `e`
(the refs list): all its `emitAllocatedDLCommand` calls pass 0, so `recordDeferredDrawRefVariant` records nothing,
and it never calls `reserveAndEmitDLEntry`. If such a mesh reaches `commitMeshDrawBatchRefs` with `0x20` or `0x40`
also set, the tail walks (`dlB->next`, `refs->next`) dereference NULL. Can that happen?

**What reaches `commitMeshDrawBatchRefs`.** Its only caller is `submitGfxFrame`, which walks
`D_main_bss_8010E090[0 .. D_main_bss_8010DFD4)`. The only writer of that list is `processSceneNode`
(`D_main_bss_8010E090[D_main_bss_8010DFD4++] = lod;`), and only on the `node->flags & 4` path, with
`lod = node->lod` (offset 0x08).

**Which nodes have flag 4, and what their `lod` is.** Every meshdef1 with bit 2 of `unk0C` set is an instance
copy built in `src/main/mesh_objects.c`: `m[idx].unk0C = 4` / `m->unk0C = four` with `m->unk08 = *offs`
(lines 425-467), the rebuild inline (`m->unk08 = *offs`, line 749) and line 1269-1270
(`unk08 = meshdef1_prelude_offsets[0]->meshdef1_offsets_mostly[0]`, `unk0C = 4`). In every case `lod` is a
meshdef1 from a HOB file's meshdef1 prelude. Every other literal store to a meshdef1 `unk0C`/`flags` in `src/`
lacks bit 2: `0x02970008` (sky clouds), `0x09000009` (bridge lights), `0x06C6000B` / `0x06D6000B` (menu),
`0x02560000` (HUD), `0x2770000` (radar), `0x49000000` (four sprite meshes, below).

**Can a HOB meshdef1 be drawn by `renderLitMeshFaceGroup`?** That needs `lod->flags & 0x40000000` (and not bit 31).
- Shipped data: `hobflags.py` walked all 149 non-empty HOB files in the ROM (the other 22 manifest entries, the
  `level/lv_*/opkg2_HOB` and `lv_j/opkg_HOB` files, are 8-byte stubs). It found 867 meshdef1 records (through
  both the meshdef1 preludes for all four lods and the meshdef0 tree). `unk0C` is **0 in all 867**.
- Load time: `meshdef1_offset_convert` ORs in `0x100008`; `load_hmt_and_hob`'s `matFlags` is 0 or `0x10000`
  at every caller (the one data-driven caller, `cutscene_player.c:1036`, passes `(flags & 0x20) != 0) << 16`).
- Later: every `applyFlagsToMeshTreeOrList` / `applyFlagsToMeshdef1List` / `walkListAndUpdateFlagsAt0xC` set
  mask is one of `0x09010000, 0x10000, 0x20000000, 0x10000000, 0x14800000, 0x40000, 0x60000, 0x470000, 0x9070000,
  0x70000, 0x460008, 0x200000, 0x20, 0x120, 0xA0`; the other ORs are `|= 8`, `|= 0x10000`
  (`npc_cues_emitters.c:1130`), `|= 0x1000000` (`menu_screens.c:2406`), `|= 0x20` (bridge lights). None contains
  bit 30 or bit 31.
- Remaining assembly: `luiscan.py` found no `lui` with bit 14 of the immediate set (bits 30/31 of the word) followed
  by a store to offset 0xC anywhere in `asm/nonmatchings` (546 files).

So `processSceneNode`'s `lod->flags & 0x40000000` test is never true in the shipped game, and no mesh in the commit
list is ever drawn by `renderLitMeshFaceGroup`.

**The meshes `renderLitMeshFaceGroup` does draw.** There are exactly four sprite meshes with bit 30, all stored as
the literal `0x49000000` with `unk08` (the lod pointer) set to 0: `D_cinematic_overlay_800B0A50`
(`cutscene_player.c:624`), `D_menu_overlay_800CFE90` (`menu_screens.c:6565`), the per-NPC `s->mesh` of the
particle handler at `explosion_effects.c:1095-1098`, and `cam->unkE8` in `mission_flow.c:411` (`unkF4` is its
`unk0C`). The two globals are rewritten to `0x49000000` every time they are set up; nothing else writes `unk0C` of
any of the four. They reach `renderLitMeshFaceGroup` through the non-lod path of `processSceneNode` and never enter
the commit list. They also never have bit 3 (`8`), so `renderLitMeshFaceGroup` never takes its
`node->flags & 8` branch for them and never sets `0x10`; `commitMeshDrawBatchRefs` would return at its first test even
if they were listed.

**On the 0x40 bit.** No setter of bit 6 on a meshdef1 `unk0C` exists in the C or in the remaining assembly (the
`| 0x40` hits in `src/` are the u16 `unk180.flags` of the player crafts and a grid cell flag). `0x20` is set only on
HOB meshes (the `0x120`/`0xA0` toggle in `mesh_objects.c` 854-903, the bridge and logo menus) and on the bridge
light mini-meshes, none of which is drawn by `renderLitMeshFaceGroup`.

**Verdict: Not a problem.** No mesh drawn by `renderLitMeshFaceGroup` can reach `commitMeshDrawBatchRefs`: the commit
list holds only HOB meshdef1s (lod targets of flag-4 instance nodes), and no HOB meshdef1 ever carries bit 30 (all
867 shipped records have `unk0C == 0`, and no runtime OR adds it). Independently, the only four bit-30 meshes never
get bit 3, so they never get `0x10`. The missing `col[]`/`e` lists are never walked. (The `0x10` branch inside
`renderLitMeshFaceGroup` is dead in the shipped game.)

## P14: `spawnChildNpcWithTransform` (`src/main/npc_slots.c`)

**Question.** `PARENT_MTX(par, idx)` sets `par = gNpcSlotList[idx].unk00 ? ->unk08 : NULL`. Message 1 types 0 and 2,
and message 3 types 0, 1 and 2, dereference `par` without a check. Can `par` be NULL?

**Callers.** `spawnChildNpcWithTransform` is reached only through the three spawn wrappers in the same file (no
other reference in `src/`, `asm/` or the symbol files), and each wrapper has callers only in C:

| Wrapper (type) | Caller | Parent slot | Parent's `unk08` set before the spawn |
|---|---|---|---|
| `spawnInheritedNpcVariantA` (2) | `npc_at_st.c:729` | `self->unk16` | `self->unk08 = ctx` at line 713 (known safe) |
| `spawnInheritedNpcVariantB` (0) | `textured_effect_npcs.c:710` `spawnNamedTexturedEmitterNpc` | `arg0->unk38->unk198` | see below |
| `spawnInheritedNpcVariantC` (1) | `npc_at_at.c:966`, `:968` | `self->unk16` | `self->unk08 = ctx` at line 948 |
| `spawnInheritedNpcVariantC` (1) | `explosion_effects.c:2375` (`func_main_80077AF0`) | `self->unk16` | `self->unk08 = ctx` at line 2362 |

**The `textured_effect_npcs.c:710` parent.** `spawnNamedTexturedEmitterNpc` calls VariantB only when
`D_main_bss_80130B39 == 0`; the cinematic caller (`cutscene_player.c:1091`) passes `arg0 = NULL` under that flag and
never reaches it. The other caller is the World Devastator handler's message 1 (`textured_effect_npcs.c:1729`).
There `arg0` is the WD's own ctx; `ctx->obj` was created at line 1727 by `createAndInitObject(..., self, ...)`,
which stores `obj->unk198 = npc->unk16` (`object_context_pool.c:247`), so the parent slot is the World Devastator
itself. `self->unk08 = ctx` is stored at line 1715, before both calls, and `ctx` is the non-NULL `rs_malloc`
result. The wrapper and line 702 also dereference `gNpcSlotList[parent].unk00` before the spawn, so the slot is
occupied.

**Message 1** (types 0 and 2) therefore always reads a non-NULL `par` (type 1 does not read `par` in message 1).

**Message 3.** `par` is read only after `pid == buf->parentSlot`, where `pid` is the `unk16` of the NPC linked after
`buf->linkSlot` (the link entry message 1 created with `popNpcSlotFromTail(slot, parent)`, which records it in the
parent's `unk1C`). `unk08` of an NPC is cleared only by `destroyNpcSlotByIndex` (`npc_slots.c:316`; no parent
handler writes its `unk08` again: `npc_at_at.c`, `npc_at_st.c`, `explosion_effects.c` and `textured_effect_npcs.c`
store it once, in message 1). `destroyNpcSlotByIndex` either defers (`unk1A != 0`: only flag 8 is set, `unk08` and
the links stay) or clears `unk08`, sends the parent message 2 and then unlinks every slot in the parent's `unk1C`,
the child's link entry included. The parents' message 2 handlers only destroy their own children and free assets;
none sends message 3. After the unlink `linkSlot`'s `next_idx` is 0xFFFF, `pid` becomes 0xFFFF, and the child
destroys itself instead of reading `par`. So whenever the link test passes, the parent is live and its `unk08` is
the ctx it stored in message 1.

**Verdict: Not a problem.** Every parent (AT-ST, AT-AT, the `func_main_80077AF0` NPC, World Devastator) stores a
non-NULL `unk08` before it spawns a child, never clears it, and the link-chain test in message 3 fails before
`unk08` is cleared by `destroyNpcSlotByIndex`. `PARENT_MTX`'s NULL result is never produced on a path that is used.

## Also found

Nothing new. One note for readers of `PARENT_MTX`: `destroyNpcSlotByIndex` does not clear
`gNpcSlotList[npc->unk16].unk00`, so the macro's `unk00 != NULL` test does not detect a dead parent; the real
liveness check is the link chain (`pid == buf->parentSlot`). The code relies on that and is correct for every
caller above.
