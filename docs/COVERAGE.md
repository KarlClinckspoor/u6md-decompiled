# What the sessions reach

Written by `python3 tools/md/coverage.py`: the port replaying every session of
`tests/replay/sessions.toml`, with the fixes off, with its own and with all. The sessions prove
the port equal to DOS only in the code they run. A function listed under "Never run" is unproved.

| Part | Functions run | Lines run |
|---|---|---|
| GAME.EXE's sources (`SRC/`) | 417 of 621 (67%) | 7888 of 16084 (49%) |
| MARTIAN.EXE's sources (`SRC_M/`) | 38 of 57 (66%) | 626 of 2444 (25%) |
| the port's own C (`port/`) | 217 of 518 (41%) | 1766 of 10227 (17%) |
| the shared runtime (`runtime/`) | 241 of 376 (64%) | 1834 of 3430 (53%) |

## GAME.EXE's sources

| File | Functions run | Lines run |
|---|---|---|
| `SRC/barge.c` | 8 of 15 (53%) | 102 of 183 (55%) |
| `SRC/belt.c` | 2 of 2 (100%) | 54 of 81 (66%) |
| `SRC/bridge.c` | 3 of 3 (100%) | 69 of 99 (69%) |
| `SRC/canmove.c` | 3 of 3 (100%) | 137 of 200 (68%) |
| `SRC/combat.c` | 45 of 63 (71%) | 792 of 1725 (45%) |
| `SRC/console.c` | 34 of 41 (82%) | 746 of 1156 (64%) |
| `SRC/cutscene.c` | 6 of 16 (37%) | 150 of 376 (39%) |
| `SRC/disk.c` | 1 of 4 (25%) | 7 of 22 (31%) |
| `SRC/dream.c` | 4 of 5 (80%) | 205 of 326 (62%) |
| `SRC/dreamobj.c` | 1 of 9 (11%) | 4 of 235 (1%) |
| `SRC/dreamstg.c` | 7 of 12 (58%) | 244 of 373 (65%) |
| `SRC/egg.c` | 5 of 6 (83%) | 114 of 139 (82%) |
| `SRC/gameloop.c` | 13 of 17 (76%) | 442 of 1048 (42%) |
| `SRC/gfx.c` | 17 of 23 (73%) | 290 of 454 (63%) |
| `SRC/jet.c` | 2 of 2 (100%) | 29 of 44 (65%) |
| `SRC/lever.c` | 3 of 4 (75%) | 42 of 156 (26%) |
| `SRC/LIB/emsmerge.c` | 1 of 1 (100%) | 13 of 16 (81%) |
| `SRC/LIB/HEAP.C` | 7 of 9 (77%) | 93 of 165 (56%) |
| `SRC/LIB/HEAPFREE.C` | 1 of 2 (50%) | 5 of 11 (45%) |
| `SRC/LIB/LIBOPEN.C` | 2 of 2 (100%) | 34 of 41 (82%) |
| `SRC/LIB/LIBREAD.C` | 1 of 1 (100%) | 9 of 9 (100%) |
| `SRC/LIB/LIBSEEK.C` | 1 of 1 (100%) | 12 of 17 (70%) |
| `SRC/LIB/LIBSIZE.C` | 1 of 1 (100%) | 12 of 14 (85%) |
| `SRC/LIB/LZC.C` | 1 of 1 (100%) | 43 of 68 (63%) |
| `SRC/LIB/LZCLOAD.C` | 1 of 1 (100%) | 14 of 17 (82%) |
| `SRC/LIB/LZCTYPE.C` | 1 of 1 (100%) | 20 of 27 (74%) |
| `SRC/LIB/MEMORY.C` | 6 of 8 (75%) | 39 of 67 (58%) |
| `SRC/main.c` | 10 of 12 (83%) | 219 of 324 (67%) |
| `SRC/map.c` | 13 of 14 (92%) | 291 of 372 (78%) |
| `SRC/music.c` | 29 of 34 (85%) | 441 of 584 (75%) |
| `SRC/npctrack.c` | 29 of 40 (72%) | 586 of 1035 (56%) |
| `SRC/objcmd.c` | 5 of 21 (23%) | 52 of 910 (5%) |
| `SRC/object.c` | 63 of 68 (92%) | 1060 of 1288 (82%) |
| `SRC/objtype.c` | 14 of 17 (82%) | 69 of 87 (79%) |
| `SRC/power.c` | 3 of 3 (100%) | 46 of 56 (82%) |
| `SRC/rest.c` | 4 of 4 (100%) | 140 of 206 (67%) |
| `SRC/revive.c` | 0 of 1 (0%) | 0 of 34 (0%) |
| `SRC/sound.c` | 14 of 19 (73%) | 167 of 280 (59%) |
| `SRC/status.c` | 15 of 21 (71%) | 248 of 437 (56%) |
| `SRC/talk.c` | 8 of 9 (88%) | 110 of 533 (20%) |
| `SRC/talkdr.c` | 9 of 10 (90%) | 359 of 721 (49%) |
| `SRC/typetest.c` | 3 of 4 (75%) | 9 of 12 (75%) |
| `SRC/use.c` | 10 of 11 (90%) | 109 of 162 (67%) |
| `SRC/useact1.c` | 2 of 28 (7%) | 34 of 628 (5%) |
| `SRC/useact2.c` | 3 of 24 (12%) | 36 of 578 (6%) |
| `SRC/useact3.c` | 2 of 24 (8%) | 33 of 591 (5%) |
| `SRC/visible.c` | 4 of 4 (100%) | 158 of 177 (89%) |

### Never run

- `SRC/barge.c`: `BargeDumpOpen`, `BargeDumpNewLine`, `BargeDumpStr`, `BargeDumpInt`, `BargeDumpArray`, `BargeDump`, `BargePumps`
- `SRC/combat.c`: `COMBAT_DirTo`, `ComputeLevel`, `COMBAT_Spray`, `COMBAT_NoPartyInLine`, `COMBAT_PickRangedWeapon`, `COMBAT_AI_Range`, `COMBAT_AI_Immobile`, `COMBAT_AI_ChaseCape`, `COMBAT_AI_HiddenInSand`, `COMBAT_AI_Tentacle`, `COMBAT_AI_Thief`, `COMBAT_WormBackUp`, `COMBAT_AI_Worm`, `COMBAT_AI_WormFlee`, `COMBAT_AI_MoveSouth`, `COMBAT_CanalWormGulp`, `COMBAT_Explode`, `COMBAT_RasputinThrow`
- `SRC/console.c`: `DrawTile2OnBg`, `DrawSlotTile2`, `CON_PutStrAt`, `mkMouseDir`, `MouseInPartyView`, `MouseInPortraitView`, `mkMouseCommand`
- `SRC/cutscene.c`: `Cutscene1`, `ShowMdMap`, `Cutscene5`, `Cutscene6`, `Cutscene7`, `Cutscene8`, `Cutscene9`, `Cutscene10`, `Cutscene12`, `Cutscene13`
- `SRC/disk.c`: `DISK_NullCallback`, `DISK_Unused`, `DISK_full`
- `SRC/dream.c`: `DreamReleaseNpc`
- `SRC/dreamobj.c`: `DreamAnimFaster`, `DreamerPassesOut`, `DreamLastFoeKilled`, `DreamStepScore`, `AI_SeekSeed`, `BurnMoney`, `FireBurnAt`, `FireSpread`
- `SRC/dreamstg.c`: `DreamEndStageA0`, `DreamStage25`, `DreamStage40`, `DreamStage44`, `DreamEndStage44`
- `SRC/egg.c`: `EGG_GivePossessions`
- `SRC/gameloop.c`: `TileDamage`, `GrowPlant`, `ShrinkWormsbane`, `ReadDecNumber`
- `SRC/gfx.c`: `Explosion`, `MissileSpray`, `ShakeScreen`, `ShowDreamPicture`, `peer_tile`, `PeerMap`
- `SRC/lever.c`: `LeverObjects`
- `SRC/LIB/HEAP.C`: `HEAP_allocTop`, `HEAP_size`
- `SRC/LIB/HEAPFREE.C`: `HEAP_totalFree`
- `SRC/LIB/MEMORY.C`: `MEM_size`, `MEM_totalFree`
- `SRC/main.c`: `InitError`, `FileErrorHandler`
- `SRC/map.c`: `GoThroughEntrance`
- `SRC/music.c`: `SetSoundParam`, `StopSound`, `StopAllSounds`, `WaitMusicFlags`, `SetMusicOn`
- `SRC/npctrack.c`: `FindFurnitureHere`, `PTH_BuildPath`, `PTH_Visit`, `PTH_ReversePath`, `__DoOnPath`, `ApproachNearestMember`, `TalkToParty`, `PTH_AddObjResist`, `__ComputeResistance`, `NPC_BecomeObject`, `TalkWhenNear`
- `SRC/objcmd.c`: `GetPartyObjOrVehicle`, `GetObjXOrVehicle`, `GetObjYOrVehicle`, `GetOuterHolder`, `ResistStrVsStr`, `CanPutInContainer`, `FindNonIgnoredObjAt`, `SearchObj`, `CmdLook`, `HasSupportAt`, `AskHowMany`, `CanPlaceObjAt`, `CmdDrop`, `CmdGet`, `PushObj`, `CmdMove`
- `SRC/object.c`: `OBJ_MapObjAt`, `OBJ_NextOfTypeAt`, `NextInvOfType`, `AddObj`, `TransferObj`
- `SRC/objtype.c`: `IsFragileType`, `IsBurnableType`, `IsPlantType`
- `SRC/revive.c`: `SPELL_ReviveNPC`
- `SRC/sound.c`: `MUS_SweepSfx`, `MUS_MachinerySfx`, `MUS_SplashSfx`, `MUS_PlayMelody`, `MUS_StopSfx`
- `SRC/status.c`: `STAT_ShowPortrait`, `STAT_FindEquipSlot`, `STAT_Ready`, `STAT_CheckUnready`, `STAT_StopEquipEffect`, `STAT_Unready`
- `SRC/talk.c`: `TALK_Event`
- `SRC/talkdr.c`: `TALK_ResolveAddress`
- `SRC/typetest.c`: `IsEarthenWallTile`
- `SRC/use.c`: `ListRemove`
- `SRC/useact1.c`: `UseRead`, `DirtLoadKind`, `LoadKindDirt`, `UseTakeAndReady`, `UseFastenSwitch`, `UseInstallDrill`, `UseFastenPanel`, `UseFixRail`, `UseOnCrate`, `UseOpenHatch`, `UseInstallHeartstone`, `UseOpenPod`, `UsePickBerries`, `UseWrongTool`, `SearchHole`, `UseUprootPlant`, `UseDigHole`, `UseLoadDirt`, `UseFillHole`, `UseMoveDirt`, `UseBury`, `UseDirtOnBelt`, `UseUnloadCart`, `UseGunSetting`, `UseRadium`, `UseRadiumOnMechMan`
- `SRC/useact2.c`: `UseBilliards`, `UseOrgan`, `UseFixRollers`, `UseCannon`, `UseLoadCannon`, `PanelDreamMachine`, `PanelRubberSprayer`, `PanelRubyLenses`, `UseCabinetPanel`, `UseChargeSprayGun`, `UseSprayGun`, `UseInstallHeadgear`, `UseSextant`, `UseOxiumBin`, `UseHarvestSeed`, `UsePlantSeed`, `UseSpittoon`, `UseDreamstuffHoard`, `UseHealingElixir`, `UseValve`, `UseOxygenatedAir`
- `SRC/useact3.c`: `UsePutOutLight`, `UseBurn`, `UseRefuelLantern`, `UseSwitch`, `UseDrill`, `UseTelescope`, `UseBucket`, `UseChemicals`, `UseOil`, `UseInstallLenses`, `UseEatBerries`, `UseBattleFrenzy`, `UseManuscript`, `UseMirror`, `UseGateB5`, `UseChest`, `UseMap`, `UseGate`, `UseLoadSprayer`, `UseAutoDoor`, `UseInstrument`, `UsePourBucket`

## MARTIAN.EXE's sources

| File | Functions run | Lines run |
|---|---|---|
| `SRC_M/LIB/palfile.c` | 1 of 1 (100%) | 10 of 12 (83%) |
| `SRC_M/LIB/screen.c` | 2 of 2 (100%) | 25 of 56 (44%) |
| `SRC_M/LIB/supertm.c` | 1 of 1 (100%) | 12 of 12 (100%) |
| `SRC_M/LIB/surface.c` | 1 of 2 (50%) | 23 of 84 (27%) |
| `SRC_M/LIB/tmdrv.c` | 1 of 1 (100%) | 31 of 31 (100%) |
| `SRC_M/main.c` | 19 of 25 (76%) | 366 of 1871 (19%) |
| `SRC_M/OSILIB/FADEIN.C` | 2 of 2 (100%) | 38 of 38 (100%) |
| `SRC_M/OSILIB/FADESTEP.C` | 1 of 1 (100%) | 31 of 38 (81%) |
| `SRC_M/OSILIB/PALSAVE.C` | 2 of 2 (100%) | 12 of 12 (100%) |
| `SRC_M/OSILIB/PALUSED.C` | 1 of 1 (100%) | 10 of 10 (100%) |
| `SRC_M/OSILIB/SHPHIGH.C` | 0 of 1 (0%) | 0 of 7 (0%) |
| `SRC_M/OSILIB/VMODE.C` | 1 of 4 (25%) | 11 of 32 (34%) |
| `SRC_M/sprites.c` | 0 of 2 (0%) | 0 of 16 (0%) |
| `SRC_M/title.c` | 6 of 12 (50%) | 57 of 225 (25%) |

### Never run

- `SRC_M/LIB/surface.c`: `M_SurfaceSize`
- `SRC_M/main.c`: `M_Quit`, `M_Fatal`, `M_FlushKeys`, `M_Endgame`, `M_PlayIntro`, `M_ScrollCredits`
- `SRC_M/OSILIB/SHPHIGH.C`: `M_SHP_height`
- `SRC_M/OSILIB/VMODE.C`: `M_PAL_alloc`, `M_PAL_free`, `M_PAL_dump`
- `SRC_M/sprites.c`: `M_ClearSprites`, `M_DrawSprites`
- `SRC_M/title.c`: `M_PlaySunFrames`, `M_DrawMountains`, `M_LettersFlyApart`, `M_MountainsRise`, `M_TitleSparkles`, `M_TitleSpeed`

## The port's own C

| File | Functions run | Lines run |
|---|---|---|
| `port/game/dosbytes.c` | 0 of 5 (0%) | 0 of 8 (0%) |
| `port/game/journey.c` | 2 of 6 (33%) | 11 of 82 (13%) |
| `port/game/rpport.c` | 25 of 35 (71%) | 249 of 287 (86%) |
| `port/gfx/mcga.c` | 60 of 70 (85%) | 546 of 695 (78%) |
| `port/gfx/vgadac.c` | 4 of 4 (100%) | 11 of 11 (100%) |
| `port/martian/keep/stu_port_martian_objhdr.c` | 1 of 1 (100%) | 3 of 3 (100%) |
| `port/martian/keep/stu_port_martian_osilib_calibdrv.c` | 1 of 1 (100%) | 11 of 11 (100%) |
| `port/martian/keep/stu_port_martian_osilib_events.c` | 1 of 1 (100%) | 35 of 35 (100%) |
| `port/martian/keep/stu_port_martian_osilib_hw.c` | 1 of 1 (100%) | 7 of 7 (100%) |
| `port/martian/keep/stu_port_martian_osilib_keyb.c` | 1 of 1 (100%) | 4 of 4 (100%) |
| `port/martian/keep/stu_port_martian_osilib_mouse.c` | 1 of 1 (100%) | 12 of 12 (100%) |
| `port/martian/keep/stu_port_martian_osilib_random.c` | 1 of 1 (100%) | 3 of 3 (100%) |
| `port/martian/keep/stu_port_martian_osilib_text.c` | 1 of 1 (100%) | 25 of 25 (100%) |
| `port/martian/keep/stu_src_m_lib_drvdata.c` | 1 of 1 (100%) | 34 of 34 (100%) |
| `port/martian/keep/stu_src_m_lib_screen.c` | 1 of 1 (100%) | 7 of 7 (100%) |
| `port/martian/keep/stu_src_m_main.c` | 1 of 1 (100%) | 12 of 12 (100%) |
| `port/martian/keep/stu_src_m_osilib_fadestep.c` | 1 of 1 (100%) | 3 of 3 (100%) |
| `port/martian/keep/stu_src_m_osilib_palused.c` | 1 of 1 (100%) | 3 of 3 (100%) |
| `port/martian/keep/stu_src_m_osilib_vmode.c` | 1 of 1 (100%) | 7 of 7 (100%) |
| `port/martian/keep/stu_src_m_sprites.c` | 1 of 1 (100%) | 4 of 4 (100%) |
| `port/martian/keep/stu_src_m_title.c` | 1 of 1 (100%) | 5 of 5 (100%) |
| `port/martian/mkeep.c` | 1 of 1 (100%) | 18 of 18 (100%) |
| `port/martian/mrun.c` | 19 of 21 (90%) | 106 of 156 (67%) |
| `port/martian/osilib/calibdrv.c` | 3 of 3 (100%) | 39 of 45 (86%) |
| `port/martian/osilib/events.c` | 0 of 32 (0%) | 0 of 365 (0%) |
| `port/martian/osilib/hw.c` | 8 of 11 (72%) | 31 of 69 (44%) |
| `port/martian/osilib/keyb.c` | 0 of 9 (0%) | 0 of 72 (0%) |
| `port/martian/osilib/mosi.h` | 2 of 4 (50%) | 7 of 13 (53%) |
| `port/martian/osilib/mouse.c` | 0 of 11 (0%) | 0 of 128 (0%) |
| `port/martian/osilib/random.c` | 3 of 3 (100%) | 13 of 13 (100%) |
| `port/martian/osilib/shape.c` | 0 of 4 (0%) | 0 of 33 (0%) |
| `port/martian/osilib/text.c` | 13 of 20 (65%) | 91 of 184 (49%) |
| `port/martian/osilib/video.c` | 4 of 6 (66%) | 22 of 30 (73%) |
| `port/martian/supertm.c` | 1 of 140 (0%) | 3 of 6711 (0%) |
| `port/martian/tm.c` | 40 of 68 (58%) | 228 of 676 (33%) |
| `port/sys/blackbox.c` | 4 of 17 (23%) | 13 of 121 (10%) |
| `port/sys/jrnfile.c` | 3 of 6 (50%) | 14 of 29 (48%) |
| `port/sys/osilib.c` | 0 of 1 (0%) | 0 of 2 (0%) |
| `port/sys/portmain.c` | 9 of 25 (36%) | 189 of 304 (62%) |

### Never run

- `port/game/dosbytes.c`: `seg_hi`, `with_seg_hi`, `md_status_m1`, `md_set_status_m1`, `md_set_animshift_m1`
- `port/game/journey.c`: `md_journey_open`, `put_line`, `begin`, `leader`
- `port/game/rpport.c`: `cheat_scripted`, `bc_open_host`, `vga_plane`, `vga_reg_crtc`, `vga_get_dac`, `port_rand_seed`, `md_rp_set_record`, `md_rp_set_blackbox`, `md_dos_byte`, `md_dos_str`
- `port/gfx/mcga.c`: `mcga_segment`, `GRDRV_18`, `GRDRV_1B`, `GRDRV_21`, `GRDRV_24`, `GRDRV_27`, `GRDRV_3C`, `GRDRV_3F`, `tri`, `GRDRV_4E`
- `port/martian/mrun.c`: `take_key`, `m_wait_retrace`
- `port/martian/osilib/events.c`: `M_EvtNoCallback`, `EvtIret`, `EvtDebugStub`, `EvtDebugMark`, `EvtReadClock`, `EvtInstall`, `EvtUninstall`, `EvtSetRate`, `EvtMouseInit`, `EvtMouseFree`, `EvtQueue`, `EvtPollMouse`, `EvtTimerHandler`, `EvtCheckKeys`, `EvtFillScreen`, `EvtKeyCallback`, `EvtFlush`, `EvtQueueHeldKeys`, `EvtFind`, `EvtPeek`, `EvtTake`, `EvtDiscard`, `EvtPending`, `checkAltX`, `M_EvtCheckAltX`, `EvtUpdate`, `EvtSetMousePos`, `EvtSetTickCallback`, `EvtSetAltXCallback`, `EvtSetPeriodicCallback`, `M_EvtGetMousePos`, `EVT_get`
- `port/martian/osilib/hw.c`: `sosi_int33`, `sosi_bioskey`, `sosi_reboot`
- `port/martian/osilib/keyb.c`: `flushBios`, `KEYB_nullCallback`, `M_KeyboardInstall`, `M_KeyboardClear`, `M_KeyboardClearAll`, `M_KeyboardRemove`, `M_KeyboardSetCallback`, `KEYB_interrupt`, `KEYB_vector`
- `port/martian/osilib/mosi.h`: `s_rd16`, `s_wr16`
- `port/martian/osilib/mouse.c`: `no_mouse`, `int33`, `drivers_busy`, `MOUSE_init`, `MOUSE_serve`, `MOUSE_show`, `MOUSE_hide`, `MOUSE_restoreBG`, `MOUSE_saveBG`, `MOUSE_clamp`, `MOUSE_draw`
- `port/martian/osilib/shape.c`: `SHP_count`, `SHP_rect`, `SHP_size`, `SHP_maxSize`
- `port/martian/osilib/text.c`: `TXT_copyLine`, `TXT_clearLine`, `TXT_scrollUp1`, `TXT_scrollUp`, `TXT_putc`, `TXT_lineRight`, `TXT_lineFull`
- `port/martian/osilib/video.c`: `VID_inRetrace`, `sosi_vsync_poll`
- `port/martian/supertm.c`: `cs8`, `cs16`, `cs8w`, `cs16w`, `lo`, `hi`, `setlo`, `sethi`, `cseg`, `aseg`, `rb`, `rw`, `wb`, `line_of`, `ssr16`, `div_fault`, `div8`, `div16`, `mul16`, `mid16`, `movs`, `stos`, `movs_back`, `stos_back`, `skip_run`, `unpack`, `setup`, `bb_shrink0`, `bb_shrink90`, `bb_grow0`, `bb_grow90`, `rot_shrink_prep`, `rot_grow_prep`, `rmul`, `bb_rot`, `bbox`, `outside`, `run_shrink`, `clipnum`, `run_shrink_clip`, `rows_shrink`, `rows_shrink_clip`, `draw_shrink0`, `run_grow`, `run_grow_clip`, `rows_grow`, `rows_grow_clip`, `draw_grow0`, `draw_plain`, `run_shrink90`, `run_shrink90_clip`, `scan_row`, `rows_shrink90`, `rows_shrink90_clip`, `draw_shrink90`, `run_grow90`, `run_grow90_clip`, `cols_grow90`, `cols_grow90_clip`, `draw_grow90`, `lstep_y`, `lput`, `addc`, `cnt_out`, `line_u0`, `line_c0`, `line_u2`, `line_c2`, `line`, `run_rot_shrink`, `rclipdiv`, `radv`, `run_rot_shrink_clip`, `rows_rot_shrink`, `draw_rot_shrink`, `gpush`, `gpop`, `zs8`, `zs16`, `add8`, `add16`, `sub8`, `sub16`, `logic8`, `logic16`, `inc8`, `inc16`, `dec8`, `dec16`, `neg16`, `shr8`, `shr16`, `shl16`, `rcl16`, `mul_16`, `stosw2`, `cs_value`, `g3EA3`, `g4023`, `g5FBF`, `g60D3`, `g411F`, `g4298`, `g4424`, `g4C0E`, `g5CC1`, `g5E40`, `g61F0`, `g696C`, `g4172`, `g41FE`, `g42EF`, `g438A`, `g4514`, `g4877`, `g4CFA`, `g5038`, `g5D16`, `g5DA4`, `g5E95`, `g5F23`, `g62E1`, `g65D2`, `g69E2`, `g6DB7`, `grow_row`, `grow_run`, `draw_rot_grow`, `call_run`, `unimplemented`, `stuck`, `flush`, `map_shape`, `STM_02`, `rect`, `STM_04`, `STM_06`, `STM_08`, `STM_0A`
- `port/martian/tm.c`: `the_cs`, `shape_of`, `tm_segment`, `TM_04`, `TM_06`, `unpack32`, `skip_packed`, `TM_32`, `shape_box`, `save_restore`, `TM_10`, `TM_12`, `TM_14`, `TM_24`, `hline`, `vline`, `TM_26`, `TM_2C`, `not_ported`, `TM_1E`, `TM_20`, `TM_22`, `TM_28`, `cs32`, `cs32w`, `sar32`, `ellipse_rows`, `TM_2A`
- `port/sys/blackbox.c`: `bb_enabled`, `bb_recording`, `bb_name`, `add_rec`, `cmp_desc`, `prune`, `find_ci`, `path_ci`, `stage_savegame`, `on_fault`, `exec_self`, `is_args_opt`, `bb_restart_game`
- `port/sys/jrnfile.c`: `jrn_set_file`, `open_self`, `build_id`
- `port/sys/osilib.c`: `OSI_resetVideo`
- `port/sys/portmain.c`: `md_game_home`, `write_screenshot`, `bios_word`, `usage`, `session_is_replaying`, `session_is_recording`, `session_status`, `session_recordings`, `session_play_recording`, `session_take_over`, `session_replay_speed`, `session_set_replay_speed`, `session_apply_settings`, `session_can_start_new_game`, `session_new_game`, `overlay_idle`

## The shared runtime

| File | Functions run | Lines run |
|---|---|---|
| `runtime/platform/hostfs.c` | 5 of 12 (41%) | 18 of 71 (25%) |
| `runtime/platform/sdl2/plat_sdl2.c` | 19 of 47 (40%) | 67 of 387 (17%) |
| `runtime/platform/speaker.c` | 0 of 6 (0%) | 0 of 71 (0%) |
| `runtime/sys/borland.c` | 1 of 3 (33%) | 4 of 11 (36%) |
| `runtime/sys/dosfs.c` | 36 of 41 (87%) | 331 of 417 (79%) |
| `runtime/sys/dosmem.c` | 13 of 14 (92%) | 83 of 116 (71%) |
| `runtime/sys/rtfixes.c` | 6 of 10 (60%) | 40 of 81 (49%) |
| `runtime/ui/overlay.c` | 3 of 20 (15%) | 10 of 307 (3%) |
| `runtime/ui/settings.c` | 3 of 4 (75%) | 26 of 53 (49%) |
| `runtime/wou/dosfile.c` | 5 of 8 (62%) | 36 of 71 (50%) |
| `runtime/wou/dosint.c` | 16 of 25 (64%) | 138 of 263 (52%) |
| `runtime/wou/ems.c` | 37 of 39 (94%) | 302 of 362 (83%) |
| `runtime/wou/farptr.c` | 3 of 4 (75%) | 11 of 16 (68%) |
| `runtime/wou/kbd.c` | 6 of 7 (85%) | 42 of 58 (72%) |
| `runtime/wou/lzw.c` | 5 of 5 (100%) | 91 of 97 (93%) |
| `runtime/wou/mouse.c` | 12 of 15 (80%) | 96 of 130 (73%) |
| `runtime/wou/osi.c` | 10 of 18 (55%) | 51 of 148 (34%) |
| `runtime/wou/pit.c` | 12 of 15 (80%) | 81 of 97 (83%) |
| `runtime/wou/rand.c` | 6 of 9 (66%) | 34 of 45 (75%) |
| `runtime/wou/strax.c` | 31 of 41 (75%) | 311 of 414 (75%) |
| `runtime/wou/timer.c` | 7 of 23 (30%) | 43 of 126 (34%) |
| `runtime/wou/video.c` | 4 of 9 (44%) | 11 of 81 (13%) |
| `runtime/wou/wou.c` | 1 of 1 (100%) | 8 of 8 (100%) |

### Never run

- `runtime/platform/hostfs.c`: `hostfs_list`, `hostfs_copy_file`, `copy_one`, `hostfs_copy_tree`, `remove_one`, `hostfs_remove_tree`, `hostfs_temp_dir`
- `runtime/platform/sdl2/plat_sdl2.c`: `plat_message`, `plat_fatal`, `audio_cb`, `plat_speaker_pit`, `plat_speaker`, `make_window`, `plat_apply_config`, `picture_rect`, `present`, `plat_video_frame`, `plat_video_capture`, `scan_of`, `ascii_of`, `bios_word`, `push_key`, `plat_push_key`, `plat_key_get`, `plat_key_shift`, `update_shift`, `plat_test_mouse`, `plat_set_mouse`, `plat_mouse_state`, `set_mouse_from_window`, `plat_clock_pause`, `plat_mouse_raw`, `plat_real_ms`, `plat_base_dir`, `plat_choose_folder`
- `runtime/platform/speaker.c`: `speaker_reset`, `speaker_event`, `half_ns`, `set_state`, `run`, `speaker_render`
- `runtime/sys/borland.c`: `port_rand`, `port_srand`
- `runtime/sys/dosfs.c`: `host_mkdir`, `host_copy`, `dosfs_shutdown`, `copy_up`, `dosfs_canonical`
- `runtime/sys/dosmem.c`: `dos_free_paragraphs`
- `runtime/sys/rtfixes.c`: `fixes_kind_mask`, `fixes_info`, `fixes_list`, `fixes_from_recording`
- `runtime/ui/overlay.c`: `tab_width`, `overlay_is_open`, `key_hook`, `nearest`, `prepare_colours`, `put_char`, `put_text`, `fill`, `saved_flags`, `save_flags`, `flag_rows`, `build_rows`, `change`, `draw`, `handle_key`, `handle_click`, `overlay_run_modal`
- `runtime/ui/settings.c`: `clampi`
- `runtime/wou/dosfile.c`: `DOS_defaultHandler`, `DOS_create`, `DOS_write`
- `runtime/wou/dosint.c`: `log_once`, `dos_current_drive`, `dos_drive_valid`, `dos_select_drive`, `fail`, `intdosx`, `bdos`, `dos_exit`, `dos_divide_error`
- `runtime/wou/ems.c`: `ems_mapped_dword`, `EMS_largestFree`
- `runtime/wou/farptr.c`: `MemMove`
- `runtime/wou/kbd.c`: `osi_kbd_translate`
- `runtime/wou/mouse.c`: `wou_mouse_poll`, `MOUSE_0297`, `MOUSE_02CF`
- `runtime/wou/osi.c`: `osi_null_callback`, `OSI_callback`, `call_handler`, `OSI_Read`, `OSI_copy`, `OSI_memory`, `OSI_selectDrive`, `OSI_getDrive`
- `runtime/wou/pit.c`: `UnhookVector`, `LoopDelay`, `wou_timer_divisor`
- `runtime/wou/rand.c`: `OSI_Rand`, `osi_seed_from_time`, `OSI_timeSeed`
- `runtime/wou/strax.c`: `audio_tick`, `play_due`, `render`, `video_write`, `strax_video_begin`, `strax_video_render`, `strax_set_volume`, `strax_state`, `trace_call`, `STRAX_setPort`
- `runtime/wou/timer.c`: `raw_ticks`, `tick_start_ms`, `osi_replay_speed`, `osi_ticks_live`, `osi_ticks`, `pace_to`, `osi_wait_tick`, `OSI_delay_init`, `OSI_delay_clean`, `OSI_delay`, `osi_loop_ns`, `osi_spin_loops`, `osi_video_ticks`, `osi_video_part`, `osi_cxax_loops`, `OSI_sDelay`
- `runtime/wou/video.c`: `ffmpeg`, `video_open`, `audio_to`, `write_frame`, `clock_to`
