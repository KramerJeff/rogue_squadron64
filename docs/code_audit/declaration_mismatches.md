# Declaration mismatches

Generated list for section 6 of [`ISSUES.md`](ISSUES.md), from commit `1666558`. It is the raw output of a name-by-name
comparison of the preprocessed sources with Clang 18, **not reviewed by hand**. Regenerating or fixing code makes it stale.

How to read it: `ret decl X def Y` means a declaration says it returns `X` and the definition returns `Y`;
`p0` is the first parameter; `count` shows both parameter lists. `s32`/`u32` also stand for `long`. Paths are relative to
`src/` unless they start with `include/`. "still asm" means there is no C definition, so two declarations disagree and
the assembly decides which is right.

- The high class covers only differences that include a change of return or value class, or of parameter count.
- The low class covers pointer types, pointer against 32-bit integer, signedness, narrow widths and `()` lists. It was
  recorded only for symbols touched by the tier A port, so older code has more low-class mismatches than shown.
- Globals are likewise listed only where the port touched one of the declarations, with up to three sites per type.

## High class (113 symbols)

| Symbol | Definition (or first declaration) | Differing declarations: difference |
|---|---|---|
| `addNpcToVisibilityBucket` | main/56F50.c:767 | main/700B0.c:182, main/700B0.c:371, main/7CEA0.c:1217, mission_overlay/0ADF80.c:30, mission_overlay/0B4EC0.c:163, mission_overlay/0BAFF0.c:104, mission_overlay/0BC930.c:99, mission_overlay/0BD840.c:103, mission_overlay/0CFB20.c:860, mission_overlay/0E9640.c:250: ret decl void def s32<br>mission_overlay/0E4C70.c:15: ret decl u8 def s32 |
| `allocateAndInitCraftNpcContext` | main/6C310.c:312 | mission_overlay/0B4EC0.c:160, mission_overlay/0BAFF0.c:100, mission_overlay/0BC930.c:96, mission_overlay/0BD840.c:100, mission_overlay/0CAE70.c:281, mission_overlay/0D8450.c:542: p2 decl s32 def u16 |
| `allocateCraftAnimationStateForSlot` | mission_overlay/100A00.c:91 | mission_overlay/0B4EC0.c:159, mission_overlay/0BAFF0.c:99, mission_overlay/0BC930.c:95, mission_overlay/0BD840.c:99: p1 decl s32 def u8 |
| `applyDatObjectiveTriggerEffect` | main/65540.c:291 | mission_overlay/0AB2D0.c:26: p1 decl s32 def u8 |
| `assignNpcTargetAndPosition` | main/40F10.c:530 | mission_overlay/0D8450.c:358: p0 decl s32 def u16 |
| `broadcastSceneEventWithPayload` | mission_overlay/0C0390.c:288 | mission_overlay/0FAE50.c:902: p1 decl f32 def s32 |
| `buildRandomCameraFacingOrientation` | main/738F0.c:796 | mission_overlay/0CAE70.c:318: p5 decl s32 def u8 |
| `buildRotationMatrixSlot2` | main/1D000.c:283 | mission_overlay/0D8450.c:450: ret decl s32 def void |
| `byteAnimatedDebrisNpcHandler` | main/4A300.c:1001 | main/5D220.c:804, main/738F0.c:859: p1 decl u16 def s32 |
| `checkAndReturnByteFlagAsU8` | main/56F50.c:1271 | main/7B470.c:167: ret decl s32 def u8 |
| `checkComplexObjectives` | mission_overlay/0C7EB0.c:132 | mission_overlay/0FAE50.c:274: count decl ['f32'] def [] |
| `checkObjectiveHandles` | mission_overlay/0F3E90.c:2186 | mission_overlay/0FAE50.c:275: ret decl void def s32 |
| `clearPendingAndDestroyChildNpc` | mission_overlay/0ECD10.c:128 | mission_overlay/0CAE70.c:287, mission_overlay/0D6BE0.c:266, mission_overlay/0D8450.c:545, mission_overlay/0E9640.c:239: ret decl void def s32 |
| `computeActorAnchorDeltaAfterLOS` | mission_overlay/0F09E0.c:139 | main/7CEA0.c:383, mission_overlay/0CC9A0.c:256, mission_overlay/0CFB20.c:246, mission_overlay/0D6BE0.c:90, mission_overlay/0DDED0.c:304, mission_overlay/0E0790.c:512, mission_overlay/0E5080.c:286, mission_overlay/0E7DD0.c:35, mission_overlay/0EA6E0.c:137: ret decl u8 def s32 |
| `computeTurnVectorTowardTarget` | mission_overlay/0F09E0.c:1012 | mission_overlay/0CFB20.c:662: count decl ['f32 *', 'AtStMtx *', 'AtStVec3 *'] def ['f32 (*)[3]', 'f32 *', 'Struct3f *', 'f32 *'] |
| `copyRandomPipeDelimitedField` | mission_overlay/0F09E0.c:1483 | mission_overlay/0EDA10.c:60: ret decl void def s32 |
| `createAndInitObject` | mission_overlay/0ECD10.c:86 | main/7CEA0.c:1563, main/7CEA0.c:1964, mission_overlay/0CAE70.c:279, mission_overlay/0D6BE0.c:261, mission_overlay/0D8450.c:537, mission_overlay/0E9640.c:227: ret decl void def s32 |
| `createHudSpritePair` | menu_overlay/1197D0.c:847 | menu_overlay/11B970.c:2724: p6 decl s32 def u8 |
| `cutsceneActorNpcHandler` | main/42AF0.c:854 | mission_overlay/0FAE50.c:125: ret decl void def s32; count decl [] def ['void **', 'u16', 'void *'] |
| `dispatchCueByCategory` | main/5D220.c:562 | main/5FA70.c:123: ret decl s32 def u16<br>mission_overlay/0B64C0.c:36, mission_overlay/0CFB20.c:665: ret decl void def u16<br>mission_overlay/0F09E0.c:1408: p4 decl u8 def s32 |
| `dispatchDatSubtypeByRandomIndex` | main/700B0.c:524 | mission_overlay/0CAE70.c:283, mission_overlay/0E4C70.c:10: ret decl void def s32 |
| `dispatchEffectObjectBehavior` | main/4D900.c:770 | mission_overlay/0AEFF0.c:1044: p1 decl u16 def s32 |
| `dispatchSlotAction5IfActive` | mission_overlay/0F0980.c:21 | mission_overlay/0D6BE0.c:296, mission_overlay/0D8450.c:566, mission_overlay/0E9640.c:258, mission_overlay/0EDA10.c:65: ret decl void def s32 |
| `distanceAndDopplerNpcHelper` | main/738F0.c:49 (still asm) | mission_overlay/0CAE70.c:300, mission_overlay/0D8450.c:1194: ret decl void def u16 |
| `enqueueMeshForDeferredRelease` | main/08510.c:272 | include/main/08510.h:62, menu_overlay/intro_crawl_handling.c:371: ret decl void def s32 |
| `evaluateTargetTrackingVisibility` | mission_overlay/0F09E0.c:177 | mission_overlay/0D6BE0.c:272: ret decl u8 def s32<br>mission_overlay/0E0790.c:391: p1 decl s32 def f32; p2 decl s32 def f32 |
| `factor5RemoveListNode` | main/98960.c:386 | mission_overlay/0CAE70.c:284, mission_overlay/0D6BE0.c:107, mission_overlay/0D8450.c:543, mission_overlay/0DDED0.c:310, mission_overlay/0E0790.c:518, mission_overlay/0E9640.c:235: ret decl void def s32 |
| `factor5SortedTableInsertVoiceRecord` | main/84830.c:684 | main/97D20.c:107: ret decl void def s32 |
| `factor5SortedTableRemoveVoiceRecord` | main/84830.c:724 | main/97D20.c:126: ret decl void def s32 |
| `findActiveNpcInSlotChain` | main/3F160.c:561 | mission_overlay/0CAE70.c:292: ret decl s32 def u16 |
| `findCharEntryAltValueByKey` | main/61FC0.c:1083 | menu_overlay/115E00.c:1106: p1 decl s32 def u8 |
| `findMatchingTextureRecursive` | main/1EE30.c:868 | include/main/1EE30.h:56: ret decl void def u16 |
| `findNameTreeEntryIndexByName` | main/56F50.c:1480 | main/700B0.c:453: ret decl s32 def u8 |
| `func_mission_overlay_800AA6D0` | mission_overlay/0AB2D0.c:29 | mission_overlay/0CAE70.c:289, mission_overlay/0D6BE0.c:268, mission_overlay/0D8450.c:548, mission_overlay/0E9640.c:241: ret decl void def s32 |
| `func_mission_overlay_800EFD6C` | mission_overlay/0EDD50.c:1427 | main/5D220.c:555, mission_overlay/0D6BE0.c:290, mission_overlay/0D8450.c:1200: count decl ['s32'] def [] |
| `func_mission_overlay_800EFDE0` | main/7CEA0.c:1566 (still asm) | mission_overlay/0D6BE0.c:270: ret decl u8 def void |
| `generatePerpEmitDirectionWithJitter` | mission_overlay/0F09E0.c:1348 | mission_overlay/0C89C0.c:55, mission_overlay/0CAE70.c:80, mission_overlay/0CFB20.c:89: p2 decl s32 def u8 |
| `getObjectNpcTypeId` | mission_overlay/0F09E0.c:1152 | main/7CEA0.c:314, mission_overlay/0C89C0.c:59, mission_overlay/0CC9A0.c:168, mission_overlay/0E0790.c:132, mission_overlay/0EA6E0.c:95: ret decl s16 def u16 |
| `getPlayerField2` | main/6C310.c:658 | mission_overlay/0D8450.c:561: ret decl s32 def u16 |
| `initActorAsType1WithAnchor` | mission_overlay/0F3E90.c:1810 | mission_overlay/0C84A0.c:106: ret decl u8 def s32 |
| `initActorRenderDescriptorIfUninit` | mission_overlay/0F09E0.c:820 | mission_overlay/0CAE70.c:285, mission_overlay/0D6BE0.c:265, mission_overlay/0D8450.c:544, mission_overlay/0E9640.c:238: ret decl void def s32; p1 decl s32 def u8; p3 decl s32 def u8 |
| `initNpcContextFromTransform` | main/40F10.c:428 | cinematic_overlay/1381D0.c:1803: count decl ['CutsceneBurstTemplate *', 'void *', 's32'] def ['NpcCtxInit *', 'u8 *']<br>main/700B0.c:85: count decl ['UnkBurstVariantTemplate *', 'void *', 's32'] def ['NpcCtxInit *', 'u8 *']<br>mission_overlay/0D8450.c:356: count decl ['WbCtx *', 'void *', 's32'] def ['NpcCtxInit *', 'u8 *']<br>mission_overlay/0E0790.c:1141: count decl ['WalkerBurstTemplate *', 'AttachActor *', 's32'] def ['NpcCtxInit *', 'u8 *'] |
| `initPlayerSlotAnimationChannelFull` | main/61FC0.c:637 | menu_overlay/115E00.c:227: p3 decl s16 def u16; p4 decl s16 def u16; p5 decl s16 def s8 |
| `isAnimInstanceActive` | main/61FC0.c:1015 | menu_overlay/115E00.c:80: ret decl u8 def s32 |
| `isAudioVoiceActive` | main/98960.c:245 | mission_overlay/0D8450.c:452: ret decl u8 def u16 |
| `isHudSecondaryWeaponActive` | mission_overlay/0FCA20.c:338 | mission_overlay/0C4DB0.c:732: ret decl u8 def s32 |
| `isPendingChildNpcActive` | mission_overlay/0F09E0.c:24 | main/7CEA0.c:382, mission_overlay/0CC9A0.c:255, mission_overlay/0CFB20.c:245, mission_overlay/0D6BE0.c:89, mission_overlay/0DDED0.c:236, mission_overlay/0E0790.c:387, mission_overlay/0E5080.c:234, mission_overlay/0E7DD0.c:34, mission_overlay/0EA6E0.c:136: ret decl u8 def s32 |
| `isPointInsideTriggerVolume` | mission_overlay/0F09E0.c:1055 | mission_overlay/0EDA10.c:63: ret decl u8 def s32 |
| `isSongHandleActive` | main/94F50.c:774 | mission_overlay/0EDD50.c:1068, mission_overlay/0EDD50.c:110, mission_overlay/0EDD50.c:635: ret decl u8 def s32 |
| `isSongHandleFree` | main/94F50.c:1184 | mission_overlay/0EDD50.c:1069: ret decl u8 def s32 |
| `isStructUninitialized` | main/61FC0.c:1067 | menu_overlay/115E00.c:78: ret decl u8 def s32 |
| `isTerrainCellBlockedAtWorldXz` | main/68990.c:28 | main/5D220.c:318, main/738F0.c:673, main/7CEA0.c:961, mission_overlay/0AEFF0.c:369, mission_overlay/0CAE70.c:159, mission_overlay/0CC9A0.c:666, mission_overlay/0D8450.c:1036: count decl ['f32', 'f32', 'void *'] def ['f32', 'f32']<br>main/700B0.c:185: count decl ['f32', 'f32', 's32'] def ['f32', 'f32'] |
| `loadDatFile` | main/42AF0.c:1123 (still asm) | include/main/47220.h:8: ret decl dat_file_header * def void<br>menu_overlay/115E00.c:219, menu_overlay/intro_crawl_handling.c:70: ret decl void * def void |
| `loadLevelAssets` | main/42AF0.c:1141 | cinematic_overlay/1381D0.c:221: p0 decl u16 def s32 |
| `load_hmt_and_hob` | main/56F50.c:110 | cinematic_overlay/1381D0.c:227, cinematic_overlay/1381D0.c:2756, main/5D220.c:687, menu_overlay/115E00.c:222, menu_overlay/11B970.c:77, mission_overlay/0FAE50.c:808: p2 decl u32 def u16<br>main/700B0.c:842, main/738F0.c:80: p2 decl s32 def u16 |
| `lookupHmtTextureByName` | main/56F50.c:925 | main/7CEA0.c:65, mission_overlay/0B64C0.c:32, mission_overlay/0B81D0.c:36, mission_overlay/0BAFF0.c:31, mission_overlay/0BD840.c:203, mission_overlay/0C89C0.c:54, mission_overlay/0CC9A0.c:15, mission_overlay/0CFB20.c:86, mission_overlay/0D38A0.c:45, mission_overlay/0D6BE0.c:36, mission_overlay/0D8450.c:101, mission_overlay/0DDED0.c:70, mission_overlay/0E0790.c:124, mission_overlay/0E5080.c:76, mission_overlay/0EA6E0.c:96: ret decl void def s32 |
| `mallocVoiceLineStruct` | menu_overlay/132FA0.c:72 | menu_overlay/110410.c:49, menu_overlay/115E00.c:102: p2 decl s32 def u8 |
| `musyxNoteEventLockedDispatch` | main/84830.c:1683 | main/98960.c:679: p0 decl u16 def s16 |
| `parseLoadedSndSection` | main/66FB0.c:292 | mission_overlay/0EDD50.c:764: p0 decl s16 def u16 |
| `parseSndFiles` | main/97D20.c:152 | main/66FB0.c:137, mission_overlay/0EDD50.c:1007: ret decl void def s32 |
| `play3DSoundEventVariant` | main/98960.c:332 | cinematic_overlay/1381D0.c:1292, main/7CEA0.c:1930: p6 decl s32 def u16; p7 decl s32 def u16; p8 decl s32 def u8; p9 decl s32 def u8<br>menu_overlay/intro_crawl_handling.c:132, mission_overlay/0CAE70.c:282, mission_overlay/0CC9A0.c:273, mission_overlay/0CFB20.c:263, mission_overlay/0D6BE0.c:106, mission_overlay/0D8450.c:1185, mission_overlay/0DDED0.c:309, mission_overlay/0E0790.c:517, mission_overlay/0E9640.c:230: ret decl void def s32; p6 decl s32 def u16; p7 decl s32 def u16; p8 decl s32 def u8; p9 decl s32 def u8 |
| `playSongById` | main/97D20.c:291 | menu_overlay/115E00.c:215, menu_overlay/intro_crawl_handling.c:131, mission_overlay/0EDD50.c:117: p0 decl s32 def u16; p1 decl s32 def u16 |
| `playSongByIdLockCtl` | main/97D20.c:251 | main/94F50.c:1041: p4 decl s32 def u8 |
| `playSpeechClip` | main/67690.c:278 | mission_overlay/0AEFF0.c:1244, mission_overlay/0AEFF0.c:133, mission_overlay/0AEFF0.c:713, mission_overlay/0C84A0.c:209, mission_overlay/0D8450.c:174, mission_overlay/0E4C70.c:20: p1 decl s32 def u8; p3 decl s32 def u16 |
| `processMeshdef1ForLod` | main/08510.c:1881 | main/56F50.c:102, main/56F50.c:1603: ret decl void def s32 |
| `projectModelBoundsToScreen` | main/66660.c:19 | menu_overlay/110410.c:134: ret decl u8 def s32; count decl ['void *', 'void *', 'void *', 'void *', 's32', 's32'] def ['BoundsView *', 'void *', 'f32 *', 'f32 *', 'u8'] |
| `queueAudioVoiceCmd` | main/94F50.c:983 | menu_overlay/115E00.c:1186, menu_overlay/115E00.c:473: p0 decl s32 def u8; p1 decl s32 def u16; p3 decl s32 def u8 |
| `rand` | main/04030.c:18 | cinematic_overlay/1381D0.c:1808, main/79E80.c:313, main/79E80.c:362, mission_overlay/0D6BE0.c:273, mission_overlay/0D8450.c:175, mission_overlay/0F09E0.c:1117, mission_overlay/0F09E0.c:1454, mission_overlay/0F09E0.c:237: ret decl s16 def u16<br>main/544B0.c:192, main/61290.c:70, mission_overlay/0CAE70.c:6, mission_overlay/0D5AD0.c:7, mission_overlay/0E9640.c:37: ret decl s32 def u16 |
| `readFirstNameTreeEntry` | main/56F50.c:1522 | main/7CEA0.c:537: ret decl u8 def s32 |
| `readFirstNameTreeEntryFromNode` | main/56F50.c:1541 | main/7CEA0.c:538: ret decl u8 def s32 |
| `refreshAllSceneNodeInverseTransforms` | main/4D900.c:932 | mission_overlay/0FAE50.c:286: count decl ['f32'] def [] |
| `register3DAudioListenerNode` | main/98960.c:510 | menu_overlay/intro_crawl_handling.c:133: ret decl void def s32; p9 decl s32 def u8 |
| `reset_model_animations` | mission_overlay/0F3E90.c:2161 | mission_overlay/0FAE50.c:100: ret decl void def s32 |
| `resolvePlayerAnimChannelKeyValue` | main/61FC0.c:879 | include/main/61FC0.h:13: ret decl u16 def s16 |
| `returnOne_80023334` | main/1EE30.c:1019 | main/48A50.c:9: count decl ['u16', 'void *'] def [] |
| `returnOne_8002335C` | main/1EE30.c:1027 | main/48A50.c:10: count decl ['u16', 'void *'] def [] |
| `returnZero_800F3258` | mission_overlay/0F09E0.c:1492 | mission_overlay/0F3E90.c:113: ret decl u8 def s32; count decl ['UnkScriptOwner *', 's32'] def [] |
| `rs_memset` | main/08120.c:200 | menu_overlay/jfif_handling.c:6, mission_overlay/0D8450.c:7: p1 decl s32 def u8 |
| `safeLookup3DSoundEntry` | main/84830.c:1893 | mission_overlay/0D8450.c:1197: ret decl void def s32 |
| `selectGridCellTileVariant` | main/463D0.c:100 | main/42AF0.c:295: count decl ['GridMesh *', 'GridFace *', 's32', 's32'] def ['SelCell *'] |
| `setActiveRenderListPtr` | main/08510.c:468 | main/4D900.c:114, mission_overlay/0FAE50.c:288: ret decl void def s32 |
| `setFrameLevelStateBytes` | main/08510.c:2153 | main/42AF0.c:1125, mission_overlay/0FAE50.c:289: ret decl void def s32; p0 decl u8 def s32; p1 decl u8 def s32; p2 decl u8 def s32<br>main/6E500.c:58, menu_overlay/11B970.c:2361: ret decl void def s32 |
| `setMusyX3DProperties` | main/98960.c:475 | menu_overlay/intro_crawl_handling.c:238: p5 decl s32 def u8 |
| `setNpcHealth` | mission_overlay/0F09E0.c:899 | main/738F0.c:1606, mission_overlay/0CAE70.c:7, mission_overlay/0D38A0.c:43, mission_overlay/0D5AD0.c:66, mission_overlay/0D6BE0.c:14, mission_overlay/0DCF00.c:35, mission_overlay/0E7DD0.c:40, mission_overlay/0E9640.c:501: ret decl void def s32 |
| `setPoolEntryPhase` | main/55250.c:144 | mission_overlay/0E0790.c:395: p1 decl s32 def f32 |
| `setRenderStateFlagByteOne` | main/08510.c:2162 | main/4D900.c:115: ret decl void def s32<br>mission_overlay/0FAE50.c:290: ret decl void def s32; p0 decl u8 def s32 |
| `setRenderStateFlagByteThree` | main/08510.c:2176 | main/4D900.c:117, menu_overlay/11B970.c:2359: ret decl void def s32 |
| `setRenderStateFlagByteTwo` | main/08510.c:2169 | main/4D900.c:116, menu_overlay/11B970.c:2360: ret decl void def s32 |
| `slotDispatcherIter` | main/3F160.c:138 | mission_overlay/0CAE70.c:315: ret decl void def s32<br>mission_overlay/0D6BE0.c:43: ret decl void def s32; p0 decl s32 def u16 |
| `spawnDatStructureNpcByType` | main/65540.c:134 | mission_overlay/0EDA10.c:64: ret decl void def u16 |
| `spawnDestructionDebris` | main/700B0.c:89 | mission_overlay/0D38A0.c:214: ret decl void def u16 |
| `spawnDestructionEffectBurst` | main/738F0.c:201 | mission_overlay/0CAE70.c:321, mission_overlay/0D38A0.c:210, mission_overlay/0D6BE0.c:277: ret decl void def u16<br>mission_overlay/0CC9A0.c:532, mission_overlay/0CFB20.c:438: ret decl void def u16; p1 decl s32 def u16 |
| `spawnDirectionalDebrisBurst` | main/738F0.c:302 | mission_overlay/0CAE70.c:322, mission_overlay/0D38A0.c:215: ret decl void def u16 |
| `spawnEffectNpcWithRampedScale` | main/738F0.c:1424 | mission_overlay/0AEFF0.c:597: p1 decl u16 def s16<br>mission_overlay/0CC9A0.c:528: ret decl void def u16; p1 decl s32 def s16 |
| `spawnMinimalRandomNpc` | main/61290.c:301 | main/738F0.c:676: p1 decl f32 def s32 |
| `spawnNpcAnchoredEffectSlot` | mission_overlay/0F3E90.c:2091 | mission_overlay/0CAE70.c:157, mission_overlay/0D8450.c:1034: ret decl u8 def s32 |
| `spawnRandomBurstNpcVariantWrapper` | main/40F10.c:486 | mission_overlay/0D8450.c:357: ret decl s32 def u16 |
| `spawnRandomParticleWithParent` | main/738F0.c:1365 | mission_overlay/0AEFF0.c:1120: p1 decl u16 def s16 |
| `spawnStubMarkerNpc` | main/6C310.c:587 | main/738F0.c:678: ret decl void def u16; p2 decl f32 def s32; p3 decl f32 def s32; p4 decl s32 def s16 |
| `spawnWaterSprayNpc` | main/738F0.c:1455 | main/7CEA0.c:1931: ret decl u16 def s32 |
| `stageSoundCueRequestByIdAndParam` | mission_overlay/0EDD50.c:1373 | mission_overlay/0FAE50.c:556: count decl ['s32', 's32', 's32', 's32'] def ['s32', 's32'] |
| `startPlayerSlotAnimationChannel` | main/61FC0.c:603 | menu_overlay/110410.c:821, menu_overlay/115E00.c:82: ret decl void def u8 |
| `startPlayerSlotAnimationChannelExt` | main/61FC0.c:581 | menu_overlay/110410.c:810: p0 decl s32 def u16; p2 decl s32 def u16; p3 decl s32 def u16; p4 decl s32 def s16; p5 decl s32 def s16 |
| `stopVoiceByHandle` | main/9BB60.c:195 | main/67690.c:123: ret decl void def s32 |
| `tickHudInstanceTargetingAndSpawns` | mission_overlay/0B4EC0.c:64 (still asm) | mission_overlay/0BAFF0.c:59: p4 decl s32 def u8 |
| `tickMultiPartVoiceLine` | menu_overlay/132FA0.c:26 | menu_overlay/110410.c:195, menu_overlay/115E00.c:1173: ret decl u8 def s32 |
| `triggerCueWithSlotEffect` | mission_overlay/0F09E0.c:1410 | main/7CEA0.c:68, mission_overlay/0CC9A0.c:169, mission_overlay/0CFB20.c:91, mission_overlay/0D6BE0.c:39, mission_overlay/0DDED0.c:73, mission_overlay/0E0790.c:128, mission_overlay/0E5080.c:79: p4 decl s32 def u8<br>mission_overlay/0C89C0.c:57, mission_overlay/0D8450.c:1080: ret decl s32 def u16; p4 decl s32 def u8<br>mission_overlay/0CAE70.c:82, mission_overlay/0E7DD0.c:39: ret decl void def u16; p4 decl s32 def u8 |
| `triggerObjectDestructionEffects` | main/738F0.c:700 | main/700B0.c:186: ret decl void def s32; count decl ['void *', 'void *', 'u16', 's32'] def ['f32 *', 'f32 *', 'u16'] |
| `unlinkMusyXListNode` | main/98960.c:555 | main/66FB0.c:275: ret decl void def s32 |
| `updateActive3DAudioSource` | main/98960.c:220 | menu_overlay/intro_crawl_handling.c:239, mission_overlay/0E9640.c:249: ret decl void def s32 |
| `validateActorTargetLOS` | mission_overlay/0F09E0.c:103 | main/7CEA0.c:1567, mission_overlay/0CAE70.c:291, mission_overlay/0D6BE0.c:271, mission_overlay/0D8450.c:1078, mission_overlay/0D8450.c:494, mission_overlay/0DDED0.c:240, mission_overlay/0E5080.c:238: ret decl u8 def s32 |
| `vec3NormalizeInto` | main/1D000.c:316 | main/7CEA0.c:389, mission_overlay/0CAE70.c:152, mission_overlay/0CC9A0.c:262, mission_overlay/0CFB20.c:251, mission_overlay/0DDED0.c:306, mission_overlay/0E0790.c:514, mission_overlay/0E5080.c:289: ret decl void def f32 |
| `walkDatTreeAndCollectSubtypes` | main/700B0.c:1224 | mission_overlay/0CAE70.c:286, mission_overlay/0E4C70.c:12: count decl ['void *', 'void *'] def ['DatNode *'] |

## Low class (159 symbols)

| Symbol | Definition (or first declaration) | Differing declarations: difference |
|---|---|---|
| `accumulateVectorInObjectFrame` | mission_overlay/0C70B0.c:113 | mission_overlay/0B64C0.c:33: p2<br>mission_overlay/0B81D0.c:37: p0; p1; p2 |
| `acquireNpcTargetsInAimCone` | mission_overlay/0F09E0.c:504 | main/5FA70.c:122: p0 |
| `addNpcToVisibilityBucket` | main/56F50.c:767 | mission_overlay/0ADF80.c:30, mission_overlay/0B4EC0.c:163, mission_overlay/0BC930.c:99, mission_overlay/0BD840.c:103, mission_overlay/0D6BE0.c:287, mission_overlay/0D8450.c:554, mission_overlay/0E4C70.c:15, mission_overlay/0E9640.c:250: p0 decl s32 def UnkRenderCtx *; p1; p2<br>mission_overlay/0BAFF0.c:104: p0 decl s32 def UnkRenderCtx *; p1 decl s32 def D_main_bss_801394E8_type *; p2 |
| `addVec3At0x24` | main/1D000.c:175 | main/5AD20.c:166, main/79E80.c:35, main/7CEA0.c:1584, mission_overlay/0D6BE0.c:258, mission_overlay/0D8450.c:536, mission_overlay/0E9640.c:225: p0 |
| `advanceNpcOnCurvedPath` | main/6C310.c:356 | mission_overlay/0B4EC0.c:164, mission_overlay/0BAFF0.c:105, mission_overlay/0BC930.c:100, mission_overlay/0BD840.c:104, mission_overlay/0CAE70.c:309, mission_overlay/0E9640.c:251: p0 decl s32 def CraftNode **; p1 decl s32 def void *; p2; p3<br>mission_overlay/0D8450.c:555: p0 decl s32 def CraftNode **; p1 decl s32 def void *; p2; p3 decl s32 def CraftNpcCtx * |
| `allocateAndInitCraftNpcContext` | main/6C310.c:312 | mission_overlay/0B4EC0.c:160, mission_overlay/0BAFF0.c:100, mission_overlay/0BC930.c:96, mission_overlay/0BD840.c:100, mission_overlay/0CAE70.c:281, mission_overlay/0E9640.c:234: ret<br>mission_overlay/0D8450.c:542: ret decl s32 def CraftNpcCtx * |
| `allocateCraftAnimationStateForSlot` | mission_overlay/100A00.c:91 | mission_overlay/0B4EC0.c:159, mission_overlay/0BAFF0.c:99, mission_overlay/0BC930.c:95, mission_overlay/0BD840.c:99: p0; p2 |
| `applyDatObjectiveTriggerEffect` | main/65540.c:291 | mission_overlay/0AB2D0.c:26: p0 |
| `applyFlagsToMeshTreeOrList` | main/56F50.c:1385 | main/5AD20.c:160: p0; p1 decl s32 def meshdef1 *; p2; p3<br>menu_overlay/11B970.c:79, mission_overlay/0ADF80.c:154: p0; p1 |
| `assignNpcTargetAndPosition` | main/40F10.c:530 | mission_overlay/0D8450.c:358: p2 |
| `attached3DSoundEmitterNpcHandler` | mission_overlay/0C00A0.c:54 | mission_overlay/0B4EC0.c:166, mission_overlay/0BAFF0.c:107, mission_overlay/0BC930.c:102, mission_overlay/0BD840.c:106: unprototyped |
| `attachedMeshOverlayNpcHandler` | main/544B0.c:109 | mission_overlay/0B4EC0.c:167, mission_overlay/0BAFF0.c:108, mission_overlay/0BC930.c:103, mission_overlay/0BD840.c:107: unprototyped |
| `buildGridCellLabel` | main/463D0.c:139 | main/4A300.c:36: ret; p0 |
| `buildRandomCameraFacingOrientation` | main/738F0.c:796 | mission_overlay/0CAE70.c:318: p0 decl s32 def f32 *; p1 |
| `buildRotationMatrixSlot0` | main/1D000.c:223 | mission_overlay/0D6BE0.c:96: p0 |
| `buildRotationMatrixSlot1` | main/1D000.c:253 | mission_overlay/0D6BE0.c:97: p0 |
| `buildRotationMatrixSlot2` | main/1D000.c:283 | mission_overlay/0D8450.c:450: p0 decl s32 def f32 (*)[3] |
| `checkAndReturnByteFlagAsU8` | main/56F50.c:1271 | main/7B470.c:167: p1 decl void * def s32 |
| `cinematicSplineWalkerNpcHandler` | main/5AD20.c:190 | main/42AF0.c:841: p0; p2 |
| `clearModelAnimChannelEntry` | main/832A0.c:332 | mission_overlay/0EA6E0.c:260: p0 |
| `clearPendingAndDestroyChildNpc` | mission_overlay/0ECD10.c:128 | main/7CEA0.c:1565, mission_overlay/0CAE70.c:287, mission_overlay/0D6BE0.c:266, mission_overlay/0D8450.c:545, mission_overlay/0E9640.c:239: p0 |
| `clearPendingChildNpc` | mission_overlay/0F09E0.c:1169 | mission_overlay/0D6BE0.c:294: p0 decl s32 def UnkPendingChildOwner *<br>mission_overlay/0E9640.c:256: p0 |
| `clearVec4QuadStruct` | main/1D000.c:170 | main/7CEA0.c:1583, mission_overlay/0D6BE0.c:283: p0 |
| `composeQuatToMat3x4` | main/1D000.c:572 | main/7CEA0.c:1586, mission_overlay/0D6BE0.c:285: p0; p1 |
| `composeRandomRotationMatrix` | main/700B0.c:937 | mission_overlay/0CAE70.c:294, mission_overlay/0D6BE0.c:274, mission_overlay/0D8450.c:1188, mission_overlay/0E9640.c:42: p0; p1 |
| `computeActorAnchorDeltaAfterLOS` | mission_overlay/0F09E0.c:139 | mission_overlay/0D6BE0.c:90, mission_overlay/0E7DD0.c:35: p0 decl s32 def UnkLosActor *<br>mission_overlay/0EA6E0.c:137: p0 |
| `computeNamedAttachPointTransform` | main/56F50.c:986 | main/3F160.c:9: p0; p1 decl s32 def u8 *; p4; p5 decl s32 def f32 (*)[3] |
| `craftMountedAnimationNpcHandler` | mission_overlay/0ED2F0.c:72 | main/65540.c:23: unprototyped |
| `createAndInitObject` | mission_overlay/0ECD10.c:86 | main/7CEA0.c:1563, main/7CEA0.c:1964: p0; p2; p3; p4<br>mission_overlay/0CAE70.c:279, mission_overlay/0D6BE0.c:261, mission_overlay/0D8450.c:537, mission_overlay/0E9640.c:227: p0; p2; p3; p4 decl s32 def UnkObjectSpawnData * |
| `datItemActorNpcHandler` | mission_overlay/0EDA10.c:67 | main/65540.c:24: unprototyped |
| `destroyObjectOwnedNpcSlot` | mission_overlay/0ECD10.c:141 | main/7CEA0.c:1569, mission_overlay/0E9640.c:248: p0<br>mission_overlay/0CAE70.c:303, mission_overlay/0D6BE0.c:282, mission_overlay/0D8450.c:553: p0 decl s32 def UnkOwnedNpcObject * |
| `dispatchCueByCategory` | main/5D220.c:562 | main/5FA70.c:123: p2 decl TrailCue * def s32; p3<br>mission_overlay/0B64C0.c:36: p2 decl f32 * def s32; p3<br>mission_overlay/0B81D0.c:38, mission_overlay/0BAFF0.c:32, mission_overlay/0BD840.c:204: p2 decl void * def s32; p3 |
| `dispatchDatSubtypeByRandomIndex` | main/700B0.c:524 | mission_overlay/0CAE70.c:283, mission_overlay/0E4C70.c:10: p0; p1 |
| `dispatchEffectByActorType` | mission_overlay/0F3E90.c:1955 | mission_overlay/0D6BE0.c:269, mission_overlay/0D8450.c:549: p0 decl s32 def UnkType1Actor *<br>mission_overlay/0E9640.c:242: p0 |
| `dispatchEffectObjectBehavior` | main/4D900.c:770 | mission_overlay/0AEFF0.c:1044: p2 decl f32 * def s32 |
| `dispatchHudInstanceWeaponEffect` | mission_overlay/0B4EC0.c:65 (still asm) | mission_overlay/0BAFF0.c:60: p3 decl s32 def void * |
| `dispatchSlotAction5IfActive` | mission_overlay/0F0980.c:21 | main/7CEA0.c:1579, mission_overlay/0D6BE0.c:296, mission_overlay/0D8450.c:566, mission_overlay/0E9640.c:258: p0 decl void * def s32; p1<br>mission_overlay/0EDA10.c:65: p0 decl D_80130BB8_type * def s32; p1 |
| `distanceAndDopplerNpcHelper` | main/738F0.c:49 (still asm) | mission_overlay/0CAE70.c:300, mission_overlay/0D8450.c:1194: p0 |
| `enqueueFormatMessage` | menu_overlay/1197D0.c:653 | menu_overlay/11B970.c:663: p0 decl s32 def some_texture_context *; p1 |
| `enqueueMeshTypeForCleanup` | main/56F50.c:1564 | mission_overlay/0B4EC0.c:162, mission_overlay/0BC930.c:98, mission_overlay/0BD840.c:102: p0<br>mission_overlay/0BAFF0.c:103: p0 decl s32 def UnkCleanupMesh * |
| `evaluateTargetTrackingVisibility` | mission_overlay/0F09E0.c:177 | mission_overlay/0D6BE0.c:272: p0 decl s32 def UnkLosActor * |
| `extractOrthonormalFrameFromStruct` | main/5A750.c:38 | main/5AD20.c:162, main/7CEA0.c:1581: p0; p1 |
| `extrapolateNpcPositionForCurrentMode` | main/738F0.c:1158 | main/7CEA0.c:1573, mission_overlay/0CAE70.c:317, mission_overlay/0D6BE0.c:288, mission_overlay/0D8450.c:560, mission_overlay/0E4C70.c:18, mission_overlay/0E9640.c:252: p0 |
| `factor5RemoveListNode` | main/98960.c:386 | mission_overlay/0CAE70.c:284, mission_overlay/0D6BE0.c:107, mission_overlay/0D8450.c:543, mission_overlay/0E9640.c:235: p0 |
| `fillTextureDescriptorNoCopy` | main/1EE30.c:953 | main/55250.c:34: p1 |
| `findActiveNpcInSlotChain` | main/3F160.c:561 | mission_overlay/0CAE70.c:292: p1 decl s32 def findActiveNpcInSlotChain_arg1 * |
| `findHudElementExtremes` | mission_overlay/0C0390.c:172 | mission_overlay/0C70B0.c:12: p0; p1 |
| `findSegmentObjectSphereHit` | main/6A6F0.c:21 | main/5D220.c:13: p0 decl u32 def u8 **; p3<br>mission_overlay/0CFB20.c:171: p0 decl u32 def u8 **; p1; p3<br>mission_overlay/0F09E0.c:400: p0; p1; p3 |
| `flattenAnimTreeAndAllocateSlot` | main/832A0.c:227 | mission_overlay/0EA6E0.c:262: ret; p0 decl s32 def UnkAnimHandleNode *; p1 decl s32 def UnkAnimHeader * |
| `func_mission_overlay_800AA6D0` | mission_overlay/0AB2D0.c:29 | mission_overlay/0CAE70.c:289, mission_overlay/0D6BE0.c:268, mission_overlay/0D8450.c:548, mission_overlay/0E9640.c:241: p0; p2 |
| `func_mission_overlay_800E4070` | mission_overlay/0E4C70.c:35 | main/65540.c:27: unprototyped |
| `gameStateByteGatedNpcHelper` | main/700B0.c:1131 | mission_overlay/0D38A0.c:209: p1 decl void * def s32<br>mission_overlay/0E9640.c:45: p1 decl Struct3f * def s32 |
| `generatePerpEmitDirectionWithJitter` | mission_overlay/0F09E0.c:1348 | mission_overlay/0C89C0.c:55, mission_overlay/0CAE70.c:80: p0 decl s32 def UnkEmitter *; p1 |
| `getActorCurrentValueByType` | mission_overlay/0F3E90.c:2022 | mission_overlay/0D8450.c:1201: p0 decl s32 def UnkType1Actor * |
| `getDatItemByName` | main/47220.c:113 | menu_overlay/115E00.c:220: p0 |
| `getEffectIntensity` | mission_overlay/0F09E0.c:1391 | mission_overlay/0D8450.c:1079: p0 decl s32 def UnkEffectIntensity * |
| `getLevelDatItemByName` | main/47220.c:78 | mission_overlay/0D6BE0.c:262, mission_overlay/0D8450.c:538: ret decl s32 def void *<br>mission_overlay/0E9640.c:228: p0 |
| `getNpcContextField8` | main/3F160.c:706 | main/7CEA0.c:1564, mission_overlay/0D8450.c:556: ret |
| `getNpcCurrentHealth` | mission_overlay/0F09E0.c:916 | main/7CEA0.c:1572, mission_overlay/0E9640.c:237: p0<br>mission_overlay/0CAE70.c:316, mission_overlay/0D6BE0.c:264, mission_overlay/0D8450.c:559: p0 decl s32 def UnkNpcHealth * |
| `getNpcHealthPercentage` | mission_overlay/0F09E0.c:937 | mission_overlay/0D8450.c:173: p0 decl s32 def UnkNpcHealth * |
| `getObjectDetailLevel` | mission_overlay/0F09E0.c:1099 | mission_overlay/0D6BE0.c:289, mission_overlay/0D8450.c:1199: p0 decl s32 def UnkNpcDetail * |
| `getObjectMeshTransformOrLocal` | mission_overlay/0F09E0.c:1136 | mission_overlay/0C89C0.c:58: ret decl s32 def void *; unprototyped<br>mission_overlay/0CAE70.c:77: ret; p0 decl s32 def UnkNpcRenderSource *<br>mission_overlay/0D6BE0.c:91: ret; p0 decl s32 def UnkNpcRenderSource *; p1<br>mission_overlay/0E7DD0.c:36: p0 decl s32 def UnkNpcRenderSource *; p1<br>mission_overlay/0EA6E0.c:138: ret; p0; p1 |
| `getObjectNpcTypeId` | mission_overlay/0F09E0.c:1152 | mission_overlay/0C89C0.c:59, mission_overlay/0EA6E0.c:95: p0 decl s32 def UnkObjectNpcOwner *<br>mission_overlay/0D38A0.c:169: p0 |
| `getPlayerAnimChannelEntryByIds` | main/61FC0.c:1026 | menu_overlay/115E00.c:1104: p0 |
| `getTextureTlutEntry` | main/1EE30.c:1023 | main/48A50.c:8: ret |
| `initActorRenderDescriptorIfUninit` | mission_overlay/0F09E0.c:820 | mission_overlay/0CAE70.c:285, mission_overlay/0D6BE0.c:265, mission_overlay/0D8450.c:544: p0 decl s32 def UnkActorRenderOwner *; p2; p4<br>mission_overlay/0E9640.c:238: p0; p2; p4 |
| `initVec4TripletFromArgs` | main/1D000.c:199 | main/5AD20.c:155, mission_overlay/0D6BE0.c:255, mission_overlay/0D8450.c:532, mission_overlay/0E9640.c:221: p0 |
| `isAudioVoiceActive` | main/98960.c:245 | mission_overlay/0D8450.c:452: p0 |
| `isPendingChildNpcActive` | mission_overlay/0F09E0.c:24 | mission_overlay/0D6BE0.c:89, mission_overlay/0E7DD0.c:34: p0 decl s32 def UnkPendingChildHolder *<br>mission_overlay/0EA6E0.c:136: p0 |
| `layoutHudSpriteScreenRect` | menu_overlay/1197D0.c:875 | menu_overlay/11B970.c:2760: p2 |
| `linkHudNodeAndComputeScreenPos` | main/56630.c:70 | cinematic_overlay/1381D0.c:404, mission_overlay/0FAE50.c:283: p0 |
| `loadAndDecodeTexture` | main/1EE30.c:970 | main/55250.c:35: p0 |
| `loadAssetAndIterateSubchunks` | main/55AF0.c:14 | main/40F10.c:17, main/61290.c:191: ret decl s32 def u16 *; p2 |
| `lookupHmtMaterialByName` | main/56F50.c:1309 | main/79E80.c:25: ret; p0; p1 decl s32 def u8 *; p2<br>main/7CEA0.c:1562: p0; p1; p2<br>menu_overlay/11B970.c:80: ret; p0; p1<br>mission_overlay/0D6BE0.c:260: ret decl s32 def u8 *; p0; p1; p2<br>mission_overlay/0D8450.c:10: ret; p0 decl s32 def UnkHmtOwner *; p1 |
| `lookupHmtTextureByName` | main/56F50.c:925 | mission_overlay/0B64C0.c:32: p0 decl s32 def D_main_bss_801394E8_type *; p1; p4 decl s32 def f32 (*)[3]<br>mission_overlay/0B81D0.c:36, mission_overlay/0D6BE0.c:36: p0 decl s32 def D_main_bss_801394E8_type *; p1; p3; p4 decl s32 def f32 (*)[3]<br>mission_overlay/0BAFF0.c:31: p0 decl s32 def D_main_bss_801394E8_type *; p1 decl s32 def u8 *; p3; p4<br>mission_overlay/0BD840.c:203, mission_overlay/0D8450.c:101, mission_overlay/0EA6E0.c:96: p0; p1; p3; p4 decl s32 def f32 (*)[3]<br>mission_overlay/0C89C0.c:54: p0 decl s32 def D_main_bss_801394E8_type *; p1; p3; p4<br>mission_overlay/0D38A0.c:45: p0; p1; p3; p4<br>mission_overlay/0FCA20.c:193: p1 |
| `markModelAnimChannelEntryActive` | main/832A0.c:322 | mission_overlay/0EA6E0.c:263: ret; p0; p1 |
| `mat34CrossRowsAndCopyPos` | main/5A750.c:7 | main/5AD20.c:164, main/79E80.c:34, mission_overlay/0CAE70.c:277, mission_overlay/0D6BE0.c:92, mission_overlay/0D8450.c:550, mission_overlay/0E9640.c:243: p0; p1 |
| `mat34CrossRowsAndCopyPosPtr` | main/5A750.c:22 | mission_overlay/0D8450.c:1187, mission_overlay/0E4C70.c:9: p0; p1; p2 |
| `mat3x3InverseInto` | include/main/1D000.h:9 (still asm) | mission_overlay/0D6BE0.c:93: p0; p1 |
| `mat3x4Multiply` | include/main/192E0.h:6 (still asm) | main/66660.c:16, main/79E80.c:27, main/7CEA0.c:1580: p0; p1; p2 |
| `mostlyMusyxFlagGatedHelper` | main/98960.c:416 | mission_overlay/0C00A0.c:50, mission_overlay/0D8450.c:1196: p0 |
| `npcProbeDriod` | mission_overlay/0CAE70.c:334 | main/65540.c:12: unprototyped |
| `npcTankDroidUpdate` | mission_overlay/0D6BE0.c:314 | main/65540.c:18: unprototyped |
| `npcTieVariantUpdate` | mission_overlay/0D8450.c:1203 | main/65540.c:10: unprototyped |
| `npcWingmanState2` | mission_overlay/0D8450.c:907 | mission_overlay/0D8450.c:47: unprototyped |
| `npcWingmanState3` | mission_overlay/0D8450.c:930 | mission_overlay/0D8450.c:48: unprototyped |
| `npcWingmanState4` | mission_overlay/0D8450.c:955 | mission_overlay/0D8450.c:49: unprototyped |
| `npcWingmanState5` | mission_overlay/0D8450.c:972 | mission_overlay/0D8450.c:50: unprototyped |
| `npcWingmanState6` | mission_overlay/0D8450.c:1001 | mission_overlay/0D8450.c:51: unprototyped |
| `npcWingmanUpdate` | mission_overlay/0D8450.c:574 | main/65540.c:20: unprototyped |
| `orthonormalizeFrame` | main/5A750.c:86 | main/5AD20.c:163, main/5FA70.c:14, main/79E80.c:33, mission_overlay/0CAE70.c:156: p0 |
| `parseDatItemCommon` | main/47220.c:22 | mission_overlay/0E4C70.c:11, mission_overlay/0F09E0.c:817: p1<br>mission_overlay/0EDA10.c:59: p0; p1 |
| `parseSndFiles` | main/97D20.c:152 | main/66FB0.c:137, mission_overlay/0EDD50.c:1007: p0 decl s32 def u8 *; p2; p3 decl s32 def u8 *; p4 decl s32 def u8 * |
| `play3DSoundEventVariant` | main/98960.c:332 | cinematic_overlay/1381D0.c:1292, main/7CEA0.c:1930, menu_overlay/intro_crawl_handling.c:132, mission_overlay/0CAE70.c:282, mission_overlay/0CC9A0.c:273, mission_overlay/0CFB20.c:263, mission_overlay/0D6BE0.c:106, mission_overlay/0D8450.c:1185, mission_overlay/0DDED0.c:309, mission_overlay/0E0790.c:517, mission_overlay/0E9640.c:230: p0; p1; p2 |
| `playNpcAmbientEffect` | mission_overlay/0C89C0.c:291 | mission_overlay/0C89C0.c:49: unprototyped |
| `playNpcStateChangeEffect` | mission_overlay/0C89C0.c:112 | mission_overlay/0C89C0.c:51: unprototyped |
| `playSongById` | main/97D20.c:291 | main/94F50.c:1040: p2 decl s32 def SNG_file_header *<br>menu_overlay/115E00.c:215, menu_overlay/intro_crawl_handling.c:131, mission_overlay/0EDD50.c:117: p2 decl s32 def SNG_file_header *; p3 decl s32 def SongStartOpts * |
| `playSongByIdLockCtl` | main/97D20.c:251 | main/94F50.c:1041: p2 decl s32 def SNG_file_header * |
| `popNpcSlotFromTail` | include/main/3F160.h:40 (still asm) | main/7CEA0.c:1561, mission_overlay/0CAE70.c:278, mission_overlay/0D6BE0.c:259, mission_overlay/0D8450.c:539, mission_overlay/0E9640.c:226: p1 |
| `projectPointOntoObjectSphereHit` | main/6A6F0.c:64 | mission_overlay/0F09E0.c:720: p0 |
| `quatFromAxisAngle` | main/1D000.c:391 | mission_overlay/0D6BE0.c:104: p0; p1<br>mission_overlay/0D8450.c:1037: p1 |
| `register3DAudioListenerNode` | main/98960.c:510 | menu_overlay/intro_crawl_handling.c:133: p0 |
| `releaseMeshAsset` | main/56F50.c:617 | main/5AD20.c:161, mission_overlay/0CAE70.c:288, mission_overlay/0D6BE0.c:267, mission_overlay/0D8450.c:546, mission_overlay/0E4C70.c:13, mission_overlay/0E9640.c:240: p0 |
| `releaseModelAnimSlot` | main/832A0.c:305 | mission_overlay/0EA6E0.c:261: p0 |
| `resolveNpcAttachmentPos` | mission_overlay/0F09E0.c:321 | mission_overlay/0D38A0.c:47: p0; p1<br>mission_overlay/0D6BE0.c:37, mission_overlay/0E7DD0.c:37: p0 decl s32 def void *; p1 |
| `rotateVec3ByMat3x3` | include/main/192E0.h:8 (still asm) | main/544B0.c:30: p0; p1; p2<br>main/5AD20.c:159: p0 |
| `rotateVec3ByQuat` | main/1D000.c:412 | mission_overlay/0D6BE0.c:105: p0; p1; p2<br>mission_overlay/0D8450.c:1038: p1; p2 |
| `rs_memset` | main/08120.c:200 | mission_overlay/0D8450.c:7: p0; p2 |
| `sampleTerrainAtNpcPosition` | main/4D900.c:122 (still asm) | main/6C310.c:210, mission_overlay/0FCA20.c:194: p3<br>mission_overlay/0F09E0.c:399: p0; p3 |
| `scaleVec3ByRandomRange` | main/700B0.c:975 | mission_overlay/0CAE70.c:295, mission_overlay/0D6BE0.c:275, mission_overlay/0D8450.c:1189, mission_overlay/0E9640.c:43: p0 |
| `setMaterialFlagByIdInMeshTree` | main/56F50.c:1393 | menu_overlay/11B970.c:2164: p0 |
| `setModelAnimSlotCycleDuration` | main/832A0.c:394 | mission_overlay/0EA6E0.c:264: p0 |
| `setMusyX3DProperties` | main/98960.c:475 | menu_overlay/intro_crawl_handling.c:238: p0; p1; p2 |
| `setNpcHealth` | mission_overlay/0F09E0.c:899 | mission_overlay/0C89C0.c:52, mission_overlay/0CAE70.c:7, mission_overlay/0D6BE0.c:14, mission_overlay/0D8450.c:8, mission_overlay/0E7DD0.c:40: p0 decl s32 def UnkNpcHealth *; p1; p2<br>mission_overlay/0D38A0.c:43, mission_overlay/0D5AD0.c:66, mission_overlay/0E9640.c:501: p0; p1; p2 |
| `setObjectDetailLevel` | mission_overlay/0F09E0.c:1091 | mission_overlay/0C89C0.c:53, mission_overlay/0CAE70.c:8, mission_overlay/0D6BE0.c:15, mission_overlay/0D8450.c:9, mission_overlay/0E7DD0.c:41: p0 decl s32 def UnkNpcDetail *<br>mission_overlay/0D38A0.c:44, mission_overlay/0D5AD0.c:67: p0 |
| `setObjectFlagBit4` | mission_overlay/0F09E0.c:1187 | main/7CEA0.c:1578, mission_overlay/0CAE70.c:314, mission_overlay/0D6BE0.c:295, mission_overlay/0D8450.c:565, mission_overlay/0E9640.c:257: p0 |
| `setObjectSubstructF10IfReady` | mission_overlay/0F09E0.c:1321 | mission_overlay/0EA6E0.c:97: p0 decl s32 def u8 * |
| `setupCameraMatrices` | cinematic_overlay/1381D0.c:405 (still asm) | main/4D900.c:118, main/6E500.c:59: p0 |
| `slotDispatcherIter` | main/3F160.c:138 | mission_overlay/0D38A0.c:170, mission_overlay/0D6BE0.c:43: p2 |
| `spawnByteAnimDebrisDefault` | main/5D220.c:806 | mission_overlay/0CAE70.c:299, mission_overlay/0D6BE0.c:279, mission_overlay/0D8450.c:1193, mission_overlay/0E9640.c:40: p0 |
| `spawnDatStructureNpcByType` | main/65540.c:134 | mission_overlay/0EDA10.c:64: p0 |
| `spawnDebris1Npc` | main/700B0.c:997 | mission_overlay/0CAE70.c:296, mission_overlay/0D6BE0.c:276, mission_overlay/0D8450.c:1190: p0 decl void * def s32; p1 decl void * def s32<br>mission_overlay/0D38A0.c:213: p0 decl f32 * def s32; p1 decl f32 * def s32<br>mission_overlay/0E9640.c:44: p0 decl Struct3f * def s32; p1 decl Struct3f * def s32 |
| `spawnDestructionEffectBurst` | main/738F0.c:201 | mission_overlay/0CAE70.c:321, mission_overlay/0D38A0.c:210, mission_overlay/0D6BE0.c:277: p0 |
| `spawnDirectionalDebrisBurst` | main/738F0.c:302 | mission_overlay/0CAE70.c:322, mission_overlay/0D38A0.c:215: p0 |
| `spawnNpcAnchoredEffectSlot` | mission_overlay/0F3E90.c:2091 | mission_overlay/0CAE70.c:157, mission_overlay/0D8450.c:1034: p0 decl s32 def UnkType1Actor * |
| `spawnNpcImpactEffectVariant` | mission_overlay/0C89C0.c:144 | mission_overlay/0C89C0.c:50: unprototyped |
| `spawnNpcType0xAFromTemplate` | main/61290.c:241 | main/7CEA0.c:1570: p0 decl f32 * def s32<br>mission_overlay/0CAE70.c:298, mission_overlay/0D38A0.c:208, mission_overlay/0D6BE0.c:278, mission_overlay/0D8450.c:1192, mission_overlay/0E9640.c:41: p0 decl void * def s32 |
| `spawnOrientedEffectIfBudgetOk` | main/700B0.c:1034 | mission_overlay/0CAE70.c:297, mission_overlay/0D8450.c:1191: p0; p1 decl s32 def UnkVec3 * |
| `spawnOrientedNpc` | main/700B0.c:1099 | mission_overlay/0CAE70.c:319: p1; p2 |
| `spawnRandomScaleEffectDefault` | main/61290.c:233 | main/7CEA0.c:1571, mission_overlay/0CAE70.c:320: p0 decl void * def s32 |
| `spawnWaterSprayDebrisAndBurst` | main/738F0.c:1475 | mission_overlay/0CAE70.c:301, mission_overlay/0D8450.c:1195: p0 |
| `startStreamedSampleVoice` | main/98960.c:93 | main/9BB60.c:301: p1 decl s32 def u16 *; p2; p8 |
| `strlen` | menu_overlay/11B970.c:1657 (still asm) | menu_overlay/11B970.c:1657: ret; unprototyped |
| `syncType1ActorFrameToAnchorIfZeroGate` | mission_overlay/0F3E90.c:2049 | mission_overlay/0D8450.c:558: p0 decl s32 def UnkType1Actor * |
| `tallyMidDetailObject` | mission_overlay/0F09E0.c:1496 | mission_overlay/0CAE70.c:313, mission_overlay/0D6BE0.c:293, mission_overlay/0D8450.c:564, mission_overlay/0E9640.c:255: p0 |
| `tickCraftWithPhasedDestruction` | mission_overlay/0E9640.c:262 | main/65540.c:30: unprototyped |
| `tickHudInstanceTargetingAndSpawns` | mission_overlay/0B4EC0.c:64 (still asm) | mission_overlay/0BAFF0.c:59: p3 decl s32 def void * |
| `tickMultiPartVoiceLine` | menu_overlay/132FA0.c:26 | menu_overlay/110410.c:195, menu_overlay/115E00.c:1173: p0 |
| `tickProgressChannel` | mission_overlay/0C89C0.c:56 (still asm) | mission_overlay/0CC9A0.c:167: p0 decl void * def s32; p1; p3 decl s32 def f32 *<br>mission_overlay/0CFB20.c:90, mission_overlay/0DDED0.c:72, mission_overlay/0E5080.c:78: p0 decl void * def s32; p1<br>mission_overlay/0D38A0.c:48: p0 decl u8 * def s32<br>mission_overlay/0D6BE0.c:38, mission_overlay/0E7DD0.c:38: p1<br>mission_overlay/0E0790.c:127: p0 decl void * def s32; p1; p2 decl void * def s32<br>mission_overlay/0F09E0.c:1374: p0 decl UnkProgressOwner * def s32; p1 |
| `transformLimbStrideAnchorsLocal` | main/738F0.c:764 | mission_overlay/0E9640.c:38: p1; p2 decl s32 def f32 * |
| `transformMeshPartIntoWorld` | main/6A6F0.c:90 | mission_overlay/0E9640.c:39: p0; p1 |
| `transformVec3ByMat34` | include/main/192E0.h:7 (still asm) | main/544B0.c:31, mission_overlay/0D6BE0.c:94: p0; p1; p2<br>mission_overlay/0E9640.c:245: p0 |
| `triggerCueWithSlotEffect` | mission_overlay/0F09E0.c:1410 | mission_overlay/0C89C0.c:57, mission_overlay/0CAE70.c:82, mission_overlay/0D8450.c:1080, mission_overlay/0EA6E0.c:99: p0 decl s32 def UnkNpcRenderSource *; p2 decl void * def s32; p3 decl void * def s32<br>mission_overlay/0D38A0.c:49: p0; p2 decl void * def s32; p3 decl void * def s32<br>mission_overlay/0D6BE0.c:39: p0 decl s32 def UnkNpcRenderSource *; p2 decl TickMtx * def s32; p3 decl void * def s32<br>mission_overlay/0E7DD0.c:39: p0 decl s32 def UnkNpcRenderSource *; p2 decl AttachMtx * def s32; p3 decl void * def s32 |
| `tryPlaySpatialSoundWithGates` | mission_overlay/0AEFF0.c:1125 | mission_overlay/0B4EC0.c:161, mission_overlay/0BAFF0.c:102, mission_overlay/0BC930.c:97, mission_overlay/0BD840.c:101: p1 |
| `unregisterAndFreeNpcSlot` | main/3F160.c:112 | main/7CEA0.c:1574, mission_overlay/0CAE70.c:311, mission_overlay/0D6BE0.c:291, mission_overlay/0D8450.c:562, mission_overlay/0E9640.c:253: p1 |
| `updateActive3DAudioSource` | main/98960.c:220 | menu_overlay/intro_crawl_handling.c:239, mission_overlay/0C00A0.c:49, mission_overlay/0CAE70.c:310, mission_overlay/0D6BE0.c:286, mission_overlay/0D8450.c:453, mission_overlay/0E9640.c:249: p0; p1; p2 |
| `updateAnimatedTextureStreaming` | cinematic_overlay/1381D0.c:842 (still asm) | main/544B0.c:101: p0; p1 |
| `updateObjectFlags110` | mission_overlay/0F3E90.c:1984 | mission_overlay/0D6BE0.c:263, mission_overlay/0D8450.c:1186: p0 decl s32 def UnkType1Actor *<br>mission_overlay/0E9640.c:229: p0 |
| `updatePlayerHudFrame` | mission_overlay/0B4EC0.c:165 (still asm) | mission_overlay/0CFB20.c:862: p2 |
| `uploadTextureDescriptorData` | main/1EE30.c:1004 | main/55250.c:36: p0 |
| `validateActorTargetLOS` | mission_overlay/0F09E0.c:103 | main/7CEA0.c:1567, mission_overlay/0CAE70.c:291, mission_overlay/0D6BE0.c:271, mission_overlay/0D8450.c:1078, mission_overlay/0D8450.c:494: p0 decl s32 def UnkLosActor * |
| `vec3Cross` | include/main/192E0.h:9 (still asm) | mission_overlay/0D6BE0.c:102: p0; p1; p2 |
| `vec3Dot` | main/1D000.c:326 | mission_overlay/0D6BE0.c:99: p0; p1 |
| `vec3Length` | main/1D000.c:297 | mission_overlay/0D38A0.c:216, mission_overlay/0D6BE0.c:100: p0 |
| `vec3NormalizeInto` | main/1D000.c:316 | mission_overlay/0D6BE0.c:95: p0; p1 |
| `walkDatTreeAndScaleLeafByFloat` | main/700B0.c:1243 | mission_overlay/0CAE70.c:304, mission_overlay/0E4C70.c:14: p0; p1 decl void * def s32 |
| `walkDatTreeAndVisitChildren` | main/700B0.c:630 | mission_overlay/0CAE70.c:308, mission_overlay/0E4C70.c:16: p0; p1; p2 |
| `walkMeshdef0List` | main/56F50.c:374 | main/5AD20.c:149, menu_overlay/11B970.c:78, mission_overlay/0B4EC0.c:156, mission_overlay/0BAFF0.c:97, mission_overlay/0BC930.c:92, mission_overlay/0BD840.c:96, mission_overlay/0C89C0.c:61, mission_overlay/0CAE70.c:275, mission_overlay/0D6BE0.c:253, mission_overlay/0D8450.c:530, mission_overlay/0E4C70.c:8: ret; p0<br>main/7B470.c:166, mission_overlay/0E9640.c:219: ret; p0 decl s32 def u8 * |
| `wrapAngleToCyclicRange` | main/4D900.c:123 (still asm) | main/5D220.c:317, main/738F0.c:48, main/7CEA0.c:1033, mission_overlay/0AEFF0.c:459, mission_overlay/0CAE70.c:158, mission_overlay/0CC9A0.c:721, mission_overlay/0CFB20.c:169, mission_overlay/0D8450.c:1035, mission_overlay/0E0790.c:1060, mission_overlay/0F3E90.c:213: p3 decl s32 def f32 *<br>main/6C310.c:176, main/700B0.c:184, main/79E80.c:29: p3 |

## Globals with conflicting types (25)

```text
D_main_bss_80130B4C
    u32: [menu_overlay/110410.c:661, mission_overlay/0FCA20.c:23 ]
    s32: [mission_overlay/0FAE50.c:515]
D_main_bss_80130B50
    s32: [cinematic_overlay/1381D0.c:2099, cinematic_overlay/1381D0.c:680, main/42AF0.c:845]
    u32: [mission_overlay/0AEFF0.c:1214, mission_overlay/0AEFF0.c:130, mission_overlay/0BF800.c:155 ]
D_main_bss_80130B58
    s32: [cinematic_overlay/1381D0.c:678, mission_overlay/0BC930.c:15 , mission_overlay/0BD840.c:20 ]
    s32[]: [mission_overlay/0C00A0.c:46 ]
D_main_bss_80130C04
    s32: [cinematic_overlay/1381D0.c:1800, main/700B0.c:83, main/738F0.c:193]
    void  : [main/40F10.c:15 , main/7CEA0.c:1292]
D_main_bss_80130C08
    u8  : [cinematic_overlay/1381D0.c:1799, main/700B0.c:458, mission_overlay/0CC9A0.c:662]
    void  : [main/40F10.c:16 ]
    s32: [main/738F0.c:194, main/7CEA0.c:957, mission_overlay/0D8450.c:355 ]
D_main_bss_80136DC0
    hmp_context: [main/42AF0.c:20, main/4A300.c:34, mission_overlay/0AEFF0.c:456]
    GridHdr: [main/463D0.c:81 ]
    SkyCameraSet: [main/5AD20.c:139 ]
    TerrainGridInfo: [main/68990.c:17 ]
    D_main_bss_80136DC0_view: [mission_overlay/0FAE50.c:801]
D_main_bss_80136E08
    SkyLightDir  : [main/5AD20.c:140 ]
    CurvedPathRefA  : [main/6C310.c:205]
D_main_bss_801375D8
    UnkLevelDat: [main/47220.c:18 ]
    DatObjectList  : [mission_overlay/0AB2D0.c:25 ]
    SceneObjectList  : [mission_overlay/0AEFF0.c:408]
    (unnamed at mission_overlay/0E0790.c:892:8)  : [mission_overlay/0E0790.c:895]
    CmTable  : [mission_overlay/0ED2F0.c:68 ]
    SceneDat  : [mission_overlay/0EDD50.c:757]
D_main_bss_80137A5C
    GridCellNode  : [main/48A50.c:37 ]
    GridCell  : [main/4A300.c:33]
D_main_bss_80137F3C
    u16: [mission_overlay/0C00A0.c:47 , mission_overlay/0C4DB0.c:728]
    u32: [mission_overlay/0FAE50.c:668]
D_main_bss_8013800C
    (unnamed at main/4D900.c:136:8)[]: [main/4D900.c:139 ]
    UnkPlayerMtx[]: [mission_overlay/0AEFF0.c:192]
    u8[]: [mission_overlay/0CFB20.c:77]
    u8[][]: [mission_overlay/0FAE50.c:83]
D_main_bss_80138268
    UnkEffectObject[][]: [main/4D900.c:105 ]
    D_main_bss_80138268_view[]: [mission_overlay/0FAE50.c:84]
D_main_bss_8013889C
    u32: [include/main/bss_80136FD0.h:11, main/42AF0.c:660, main/56F50.c:108]
    s32: [mission_overlay/0FAE50.c:78]
D_main_bss_80138A28
    (unnamed at main/4D900.c:140:8)[]: [main/4D900.c:143 ]
    UnkSlot3E0[]: [mission_overlay/0AEFF0.c:594]
D_main_bss_80138D18
    CameraHolder: [main/42AF0.c:847]
    UnkSceneNode[]: [main/4D900.c:102 ]
    (unnamed at mission_overlay/0ADF80.c:29:8): [mission_overlay/0ADF80.c:29 ]
    UnkSceneSlot144[]: [mission_overlay/0AEFF0.c:549]
    XwCell[]: [mission_overlay/0B4EC0.c:61 ]
    u8[]: [mission_overlay/0B64C0.c:29 ]
    EffectCueMeta[]: [mission_overlay/0B81D0.c:32 ]
    FalconUpdCam[]: [mission_overlay/0BAFF0.c:93 ]
    TieCell[]: [mission_overlay/0BC930.c:89 ]
    T16Cell[]: [mission_overlay/0BD840.c:93 ]
    AtStViewEntry[]: [mission_overlay/0CFB20.c:829]
    UnkTriggerVolume[]: [mission_overlay/0F09E0.c:1053]
    D_main_bss_80138D18_view[]: [mission_overlay/0FAE50.c:85]
D_main_bss_80138D1C
    void  : [cinematic_overlay/1381D0.c:505]
    u8  : [main/42AF0.c:1192, main/42AF0.c:654, main/544B0.c:104 ]
    UnkListenerSource  : [main/66FB0.c:173]
    CurvedPathRefB  : [main/6C310.c:206]
    UnkCameraObject  : [main/738F0.c:43]
    RadarCamRef  : [mission_overlay/0C4DB0.c:727]
D_main_bss_80139560
    u16[]: [include/main/bss_80139020.h:19, main/7CEA0.c:1559 , main/7CEA0.c:1924]
    AtStNpcSlotHeads: [mission_overlay/0CFB20.c:828]
    u8[]: [mission_overlay/0D6BE0.c:249 , mission_overlay/0D8450.c:567 ]
D_main_bss_80139574
    u16: [main/40F10.c:114 , main/6C310.c:132, main/700B0.c:178]
    u16[]: [main/61290.c:69 , mission_overlay/0EDA10.c:58 ]
D_main_bss_801398C0
    u8[][]: [main/61290.c:188 ]
    u8[]: [main/738F0.c:671, main/7CEA0.c:959, mission_overlay/0CC9A0.c:664]
D_main_bss_80139900
    u8[]: [main/61290.c:67 ]
    u16[]: [main/700B0.c:364]
D_main_bss_80139920
    u8[][]: [main/61290.c:189 ]
    u8[]: [main/738F0.c:672, main/7CEA0.c:960, mission_overlay/0CC9A0.c:665]
D_mission_overlay_8010BE18
    ControllerSettings[]: [include/mission_overlay/0BF800.h:29, mission_overlay/0B4EC0.c:60 , mission_overlay/0BAFF0.c:18 ]
    AtStSettingsBE18: [mission_overlay/0CFB20.c:827]
D_mission_overlay_8010BEA8
    f32[][]: [include/mission_overlay/0BF800.h:30, mission_overlay/0BF800.c:44]
    s32[][]: [mission_overlay/0BC930.c:17 , mission_overlay/0BD840.c:22 ]
D_mission_overlay_8010CA1C
    u32: [include/mission_overlay/0FAE50.h:10, mission_overlay/0AEFF0.c:602, mission_overlay/0AEFF0.c:706]
    s32: [mission_overlay/0CFB20.c:832]
D_mission_overlay_8010CA20
    u32: [include/mission_overlay/0FAE50.h:11, mission_overlay/0AEFF0.c:1215, mission_overlay/0AEFF0.c:131]
    s32: [mission_overlay/0D8450.c:177 ]
```
