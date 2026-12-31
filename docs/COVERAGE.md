# What the sessions reach

Written by `python3 tools/md/coverage.py`: the port replaying every session of
`tests/replay/sessions.toml`, with the fixes off, with its own and with all. The sessions prove
the port equal to DOS only in the code they run. A function listed under "Never run" is unproved.

| Part | Functions run | Lines run |
|---|---|---|
| GAME.EXE's sources (`SRC/`) | 596 of 632 (94%) | 13273 of 16276 (81%) |
| MARTIAN.EXE's sources (`SRC_M/`) | 38 of 57 (66%) | 626 of 2444 (25%) |
| the port's own C (`port/`) | 223 of 537 (41%) | 1807 of 10456 (17%) |
| the shared runtime (`runtime/`) | 247 of 384 (64%) | 1877 of 3509 (53%) |

## GAME.EXE's sources

| File | Functions run | Lines run |
|---|---|---|
| `SRC/barge.c` | 15 of 15 (100%) | 168 of 183 (91%) |
| `SRC/belt.c` | 2 of 2 (100%) | 54 of 81 (66%) |
| `SRC/bridge.c` | 3 of 3 (100%) | 83 of 99 (83%) |
| `SRC/canmove.c` | 3 of 3 (100%) | 177 of 200 (88%) |
| `SRC/combat.c` | 63 of 65 (96%) | 1439 of 1750 (82%) |
| `SRC/console.c` | 37 of 41 (90%) | 859 of 1162 (73%) |
| `SRC/cutscene.c` | 15 of 16 (93%) | 358 of 376 (95%) |
| `SRC/disk.c` | 1 of 4 (25%) | 7 of 22 (31%) |
| `SRC/dream.c` | 5 of 5 (100%) | 310 of 326 (95%) |
| `SRC/dreamobj.c` | 9 of 9 (100%) | 192 of 235 (81%) |
| `SRC/dreamstg.c` | 12 of 12 (100%) | 322 of 373 (86%) |
| `SRC/egg.c` | 5 of 6 (83%) | 127 of 139 (91%) |
| `SRC/gameloop.c` | 16 of 17 (94%) | 921 of 1045 (88%) |
| `SRC/gfx.c` | 23 of 23 (100%) | 415 of 454 (91%) |
| `SRC/jet.c` | 2 of 2 (100%) | 29 of 44 (65%) |
| `SRC/lever.c` | 4 of 4 (100%) | 142 of 156 (91%) |
| `SRC/LIB/emsmerge.c` | 1 of 1 (100%) | 13 of 16 (81%) |
| `SRC/LIB/HEAP.C` | 7 of 9 (77%) | 93 of 165 (56%) |
| `SRC/LIB/HEAPFREE.C` | 1 of 2 (50%) | 5 of 11 (45%) |
| `SRC/LIB/LIBOPEN.C` | 2 of 2 (100%) | 36 of 41 (87%) |
| `SRC/LIB/LIBREAD.C` | 1 of 1 (100%) | 9 of 9 (100%) |
| `SRC/LIB/LIBSEEK.C` | 1 of 1 (100%) | 12 of 17 (70%) |
| `SRC/LIB/LIBSIZE.C` | 1 of 1 (100%) | 12 of 14 (85%) |
| `SRC/LIB/LZC.C` | 1 of 1 (100%) | 43 of 68 (63%) |
| `SRC/LIB/LZCLOAD.C` | 1 of 1 (100%) | 14 of 17 (82%) |
| `SRC/LIB/LZCTYPE.C` | 1 of 1 (100%) | 20 of 27 (74%) |
| `SRC/LIB/MEMORY.C` | 6 of 8 (75%) | 39 of 67 (58%) |
| `SRC/main.c` | 10 of 12 (83%) | 219 of 324 (67%) |
| `SRC/map.c` | 14 of 14 (100%) | 334 of 372 (89%) |
| `SRC/music.c` | 30 of 34 (88%) | 452 of 584 (77%) |
| `SRC/npctrack.c` | 36 of 40 (90%) | 828 of 1041 (79%) |
| `SRC/objcmd.c` | 26 of 28 (92%) | 848 of 1049 (80%) |
| `SRC/object.c` | 65 of 69 (94%) | 1154 of 1303 (88%) |
| `SRC/objtype.c` | 17 of 17 (100%) | 82 of 87 (94%) |
| `SRC/power.c` | 3 of 3 (100%) | 49 of 56 (87%) |
| `SRC/rest.c` | 4 of 4 (100%) | 186 of 206 (90%) |
| `SRC/revive.c` | 1 of 1 (100%) | 17 of 34 (50%) |
| `SRC/sound.c` | 19 of 19 (100%) | 244 of 280 (87%) |
| `SRC/status.c` | 20 of 21 (95%) | 348 of 437 (79%) |
| `SRC/talk.c` | 9 of 9 (100%) | 350 of 533 (65%) |
| `SRC/talkdr.c` | 9 of 10 (90%) | 415 of 721 (57%) |
| `SRC/typetest.c` | 4 of 4 (100%) | 12 of 12 (100%) |
| `SRC/use.c` | 12 of 12 (100%) | 139 of 166 (83%) |
| `SRC/useact1.c` | 28 of 28 (100%) | 532 of 628 (84%) |
| `SRC/useact2.c` | 24 of 24 (100%) | 483 of 578 (83%) |
| `SRC/useact3.c` | 23 of 24 (95%) | 509 of 591 (86%) |
| `SRC/visible.c` | 4 of 4 (100%) | 173 of 177 (97%) |

### Never run

- `SRC/combat.c`: `ComputeLevel`, `COMBAT_CanalWormGulp`
- `SRC/console.c`: `CON_PutStrAt`, `MouseInPartyView`, `MouseInPortraitView`, `mkMouseCommand`
- `SRC/cutscene.c`: `Cutscene13`
- `SRC/disk.c`: `DISK_NullCallback`, `DISK_Unused`, `DISK_full`
- `SRC/egg.c`: `EGG_GivePossessions`
- `SRC/gameloop.c`: `TileDamage`
- `SRC/LIB/HEAP.C`: `HEAP_allocTop`, `HEAP_size`
- `SRC/LIB/HEAPFREE.C`: `HEAP_totalFree`
- `SRC/LIB/MEMORY.C`: `MEM_size`, `MEM_totalFree`
- `SRC/main.c`: `InitError`, `FileErrorHandler`
- `SRC/music.c`: `SetSoundParam`, `StopSound`, `WaitMusicFlags`, `SetMusicOn`
- `SRC/npctrack.c`: `FindFurnitureHere`, `PTH_BuildPath`, `PTH_ReversePath`, `__DoOnPath`
- `SRC/objcmd.c`: `GetPartyObjOrVehicle`, `ResistStrVsStr`
- `SRC/object.c`: `OBJ_NextOfTypeAt`, `AddObj`, `TransferObj`, `HoldOrphan`
- `SRC/status.c`: `STAT_ShowPortrait`
- `SRC/talkdr.c`: `TALK_ResolveAddress`
- `SRC/useact3.c`: `UseBattleFrenzy`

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
| `port/game/dosbytes.c` | 2 of 5 (40%) | 3 of 8 (37%) |
| `port/game/journey.c` | 2 of 7 (28%) | 11 of 88 (12%) |
| `port/game/rpport.c` | 26 of 36 (72%) | 259 of 296 (87%) |
| `port/gfx/mcga.c` | 60 of 70 (85%) | 552 of 695 (79%) |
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
| `port/sys/blackbox.c` | 4 of 23 (17%) | 13 of 189 (6%) |
| `port/sys/jrnfile.c` | 3 of 6 (50%) | 14 of 29 (48%) |
| `port/sys/osilib.c` | 0 of 1 (0%) | 0 of 2 (0%) |
| `port/sys/portmain.c` | 9 of 16 (56%) | 199 of 318 (62%) |
| `port/sys/session.c` | 3 of 20 (15%) | 12 of 132 (9%) |

### Never run

- `port/game/dosbytes.c`: `with_seg_hi`, `md_set_status_m1`, `md_set_animshift_m1`
- `port/game/journey.c`: `name_of`, `md_journey_open`, `put_line`, `begin`, `leader`
- `port/game/rpport.c`: `cheat_scripted`, `bc_open_host`, `vga_plane`, `vga_reg_crtc`, `vga_get_dac`, `port_rand_seed`, `md_rp_set_record`, `md_rp_set_blackbox`, `md_rp_set_watch`, `md_dos_str`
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
- `port/sys/blackbox.c`: `bb_enabled`, `bb_recording`, `bb_name`, `add_rec`, `cmp_desc`, `prune`, `bb_home`, `list_recordings`, `bb_list`, `join_log`, `bb_open_map`, `find_ci`, `path_ci`, `stage_savegame`, `on_fault`, `exec_self`, `is_args_opt`, `bb_restart_game`, `bb_restart`
- `port/sys/jrnfile.c`: `jrn_set_file`, `open_self`, `build_id`
- `port/sys/osilib.c`: `OSI_resetVideo`
- `port/sys/portmain.c`: `md_game_home`, `write_screenshot`, `bios_word`, `usage`, `has_character`, `session_left_replay`, `overlay_idle`
- `port/sys/session.c`: `session_apply_settings`, `base_name`, `find_savegame`, `savegame_of`, `back_up`, `session_begin_replay`, `session_is_replaying`, `session_is_recording`, `session_status`, `session_recordings`, `restart`, `session_play_recording`, `session_take_over`, `session_replay_speed`, `session_set_replay_speed`, `session_can_start_new_game`, `session_new_game`

## The shared runtime

| File | Functions run | Lines run |
|---|---|---|
| `runtime/platform/hostfs.c` | 5 of 12 (41%) | 18 of 71 (25%) |
| `runtime/platform/sdl2/plat_sdl2.c` | 20 of 49 (40%) | 68 of 396 (17%) |
| `runtime/platform/speaker.c` | 0 of 6 (0%) | 0 of 71 (0%) |
| `runtime/sys/borland.c` | 1 of 3 (33%) | 5 of 11 (45%) |
| `runtime/sys/dosfs.c` | 36 of 41 (87%) | 331 of 417 (79%) |
| `runtime/sys/dosmem.c` | 13 of 14 (92%) | 83 of 116 (71%) |
| `runtime/sys/rtfixes.c` | 7 of 10 (70%) | 53 of 81 (65%) |
| `runtime/ui/cartographer.c` | 0 of 2 (0%) | 0 of 27 (0%) |
| `runtime/ui/overlay.c` | 3 of 22 (13%) | 11 of 322 (3%) |
| `runtime/ui/settings.c` | 3 of 5 (60%) | 26 of 64 (40%) |
| `runtime/wou/dosfile.c` | 7 of 8 (87%) | 50 of 71 (70%) |
| `runtime/wou/dosint.c` | 16 of 25 (64%) | 138 of 263 (52%) |
| `runtime/wou/ems.c` | 37 of 39 (94%) | 302 of 362 (83%) |
| `runtime/wou/farptr.c` | 3 of 4 (75%) | 11 of 16 (68%) |
| `runtime/wou/kbd.c` | 6 of 7 (85%) | 42 of 58 (72%) |
| `runtime/wou/lzw.c` | 5 of 5 (100%) | 91 of 97 (93%) |
| `runtime/wou/mouse.c` | 12 of 15 (80%) | 96 of 130 (73%) |
| `runtime/wou/osi.c` | 10 of 18 (55%) | 51 of 148 (34%) |
| `runtime/wou/pit.c` | 12 of 15 (80%) | 81 of 97 (83%) |
| `runtime/wou/rand.c` | 6 of 9 (66%) | 34 of 45 (75%) |
| `runtime/wou/strax.c` | 32 of 41 (78%) | 316 of 414 (76%) |
| `runtime/wou/timer.c` | 8 of 24 (33%) | 51 of 143 (35%) |
| `runtime/wou/video.c` | 4 of 9 (44%) | 11 of 81 (13%) |
| `runtime/wou/wou.c` | 1 of 1 (100%) | 8 of 8 (100%) |

### Never run

- `runtime/platform/hostfs.c`: `hostfs_list`, `hostfs_copy_file`, `copy_one`, `hostfs_copy_tree`, `remove_one`, `hostfs_remove_tree`, `hostfs_temp_dir`
- `runtime/platform/sdl2/plat_sdl2.c`: `plat_message`, `plat_open_url`, `plat_fatal`, `audio_cb`, `plat_speaker_pit`, `plat_speaker`, `make_window`, `plat_apply_config`, `picture_rect`, `present`, `plat_video_frame`, `plat_video_capture`, `scan_of`, `ascii_of`, `bios_word`, `push_key`, `plat_push_key`, `plat_key_get`, `plat_key_shift`, `update_shift`, `plat_test_mouse`, `plat_set_mouse`, `plat_mouse_state`, `set_mouse_from_window`, `plat_clock_pause`, `plat_mouse_raw`, `plat_real_ms`, `plat_base_dir`, `plat_choose_folder`
- `runtime/platform/speaker.c`: `speaker_reset`, `speaker_event`, `half_ns`, `set_state`, `run`, `speaker_render`
- `runtime/sys/borland.c`: `port_rand`, `port_srand`
- `runtime/sys/dosfs.c`: `host_mkdir`, `host_copy`, `dosfs_shutdown`, `copy_up`, `dosfs_canonical`
- `runtime/sys/dosmem.c`: `dos_free_paragraphs`
- `runtime/sys/rtfixes.c`: `fixes_kind_mask`, `fixes_info`, `fixes_list`
- `runtime/ui/cartographer.c`: `file_url`, `cartographer_open`
- `runtime/ui/overlay.c`: `tab_width`, `overlay_is_open`, `key_hook`, `nearest`, `prepare_colours`, `glyph_row`, `put_char`, `put_text`, `fill`, `saved_flags`, `save_flags`, `flag_rows`, `build_rows`, `change`, `draw`, `handle_key`, `handle_click`, `overlay_run_modal`, `fullscreen_changed`
- `runtime/ui/settings.c`: `clampi`, `mend_cut_list`
- `runtime/wou/dosfile.c`: `DOS_defaultHandler`
- `runtime/wou/dosint.c`: `log_once`, `dos_current_drive`, `dos_drive_valid`, `dos_select_drive`, `fail`, `intdosx`, `bdos`, `dos_exit`, `dos_divide_error`
- `runtime/wou/ems.c`: `ems_mapped_dword`, `EMS_largestFree`
- `runtime/wou/farptr.c`: `MemMove`
- `runtime/wou/kbd.c`: `osi_kbd_translate`
- `runtime/wou/mouse.c`: `wou_mouse_poll`, `MOUSE_0297`, `MOUSE_02CF`
- `runtime/wou/osi.c`: `osi_null_callback`, `OSI_callback`, `call_handler`, `OSI_Read`, `OSI_copy`, `OSI_memory`, `OSI_selectDrive`, `OSI_getDrive`
- `runtime/wou/pit.c`: `UnhookVector`, `LoopDelay`, `wou_timer_divisor`
- `runtime/wou/rand.c`: `OSI_Rand`, `osi_seed_from_time`, `OSI_timeSeed`
- `runtime/wou/strax.c`: `audio_tick`, `play_due`, `render`, `video_write`, `strax_video_begin`, `strax_video_render`, `strax_state`, `trace_call`, `STRAX_setPort`
- `runtime/wou/timer.c`: `raw_ticks`, `tick_start_ms`, `osi_replay_speed`, `osi_ticks_live`, `osi_ticks`, `pace_to`, `osi_wait_tick`, `OSI_delay_init`, `OSI_delay_clean`, `OSI_delay`, `osi_loop_ns`, `osi_spin_loops`, `osi_video_ticks`, `osi_video_part`, `osi_cxax_loops`, `OSI_sDelay`
- `runtime/wou/video.c`: `ffmpeg`, `video_open`, `audio_to`, `write_frame`, `clock_to`
