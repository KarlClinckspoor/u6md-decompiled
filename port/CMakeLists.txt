# Martian Dreams, native port: GAME.EXE's C from ../SRC (shared with the DOS build, its library C in
# ../SRC/LIB and ../SRC/OSILIB), the port's own C in this folder, and the shared runtime of the
# engine's ports (../runtime, the u6-runtime submodule: its Worlds of Ultima layer too), on SDL2.
# Savage Empire's port/CMakeLists.txt is the model (docs/PORT_PLAN.md); MARTIAN.EXE, the
# character creation, joins in Phase F.
#
#   cmake -S port -B build/port -DCMAKE_BUILD_TYPE=Release
#   cmake --build build/port
cmake_minimum_required(VERSION 3.16)
# macOS 11 (the release's target) unless set: from macOS 12, Apple's linker writes chained fixups,
# which refuse a pointer at an unaligned offset, and DOS's data layout has them
if(NOT CMAKE_OSX_DEPLOYMENT_TARGET AND NOT DEFINED ENV{MACOSX_DEPLOYMENT_TARGET})
	set(CMAKE_OSX_DEPLOYMENT_TARGET 11.0 CACHE STRING "The oldest macOS the port runs on")
endif()
project(mdport C)

set(CMAKE_C_STANDARD 99)
set(GAME_SRC ${CMAKE_CURRENT_SOURCE_DIR}/../SRC)
set(EXHUME_INC ${CMAKE_CURRENT_SOURCE_DIR}/../exhume/runtime/include)
if(NOT EXISTS ${EXHUME_INC}/portable.h)
	message(FATAL_ERROR "exhume/runtime/include/portable.h is missing: git submodule update --init")
endif()

find_package(SDL2 CONFIG QUIET)
if(NOT SDL2_FOUND)
	find_package(PkgConfig REQUIRED)
	pkg_check_modules(SDL2 REQUIRED IMPORTED_TARGET sdl2)
	set(SDL2_TARGET PkgConfig::SDL2)
else()
	if(TARGET SDL2::SDL2)
		set(SDL2_TARGET SDL2::SDL2)
	else()
		set(SDL2_TARGET ${SDL2_LIBRARIES})
		include_directories(${SDL2_INCLUDE_DIRS})
	endif()
endif()

# the shared runtime (runtime/README.md): Martian Dreams gives it rt_game (sys/rtgame.c), the
# fixes' table (sys/fixes.c) and include/gamecompat.h
set(RT_DIR ${CMAKE_CURRENT_SOURCE_DIR}/../runtime)
if(NOT EXISTS ${RT_DIR}/runtime.cmake)
	message(FATAL_ERROR "runtime/runtime.cmake is missing: git submodule update --init")
endif()
include(${RT_DIR}/runtime.cmake)
set(RT_HOST_INC ${RT_DIR}/platform ${RT_DIR}/sys ${RT_DIR}/ui ${RT_DIR}/third_party)

set(GAME_C_OPTS -std=gnu89 -fsigned-char -fwrapv -fno-strict-aliasing "SHELL:-include ${RT_INCLUDE}/compat.h" -w)

# ---- GAME.EXE's C, compiled as Turbo C saw it ----
file(GLOB GAME_C ${GAME_SRC}/*.c)
# the library C GAME.EXE links (SRC/modules.txt's LIB/ and OSILIB/ lines)
set(LIB_C ${GAME_SRC}/LIB/emsmerge.c ${GAME_SRC}/LIB/HEAP.C ${GAME_SRC}/LIB/HEAPFREE.C
	${GAME_SRC}/LIB/MEMORY.C ${GAME_SRC}/LIB/LZC.C ${GAME_SRC}/LIB/LIBSIZE.C ${GAME_SRC}/LIB/LZCTYPE.C
	${GAME_SRC}/LIB/LZCLOAD.C ${GAME_SRC}/LIB/LIBOPEN.C ${GAME_SRC}/LIB/LIBREAD.C
	${GAME_SRC}/LIB/LIBSEEK.C ${GAME_SRC}/OSILIB/drvnames.c)
# (the .C files: C, not the C++ that the upper-case extension means to CMake and gcc)
set_source_files_properties(${LIB_C} PROPERTIES LANGUAGE C COMPILE_OPTIONS "-xc")
# Exhume's record and replay (runtime/replay/replay.c, compiled where it is, as the replay DOS
# build compiles it), with the port's bindings (include/rpport.h, through SRC/rpgame.h) and their
# helpers (game/rpport.c)
set(EXHUME_REPLAY ${CMAKE_CURRENT_SOURCE_DIR}/../exhume/runtime/replay/replay.c)
# the port's C of GAME.EXE's data-only modules and of what the replay dumps need (game/)
file(GLOB GAME_PORT_C ${CMAKE_CURRENT_SOURCE_DIR}/game/*.c)
# gamestat.c's variables keep DOS's layout: when the port defines them as a packed block of their
# own (game/gamestat_port.c), the original is out of the list
if(EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/game/gamestat_port.c)
	list(REMOVE_ITEM GAME_C ${GAME_SRC}/gamestat.c)
endif()
# the sources with statics in GAME's near data are compiled through a wrapper that lists them
# (game/tu_NAME.c), for the replay dumps' DATA section
file(GLOB TU_WRAP ${CMAKE_CURRENT_SOURCE_DIR}/game/tu_*.c)
list(REMOVE_ITEM GAME_PORT_C ${TU_WRAP})
foreach(w ${TU_WRAP})
	get_filename_component(n ${w} NAME_WE)
	string(REGEX REPLACE "^tu_" "" n ${n})
	list(REMOVE_ITEM GAME_C ${GAME_SRC}/${n}.c)
	set_property(SOURCE ${w} APPEND PROPERTY COMPILE_DEFINITIONS PORT_TU_${n})
endforeach()
add_library(mdgame OBJECT ${GAME_C} ${LIB_C} ${TU_WRAP} ${GAME_PORT_C} ${EXHUME_REPLAY})
target_include_directories(mdgame PRIVATE ${GAME_SRC} ${CMAKE_CURRENT_SOURCE_DIR}/include ${RT_INCLUDE} ${EXHUME_INC}
	${RT_DIR}/sys ${RT_WOU_DIR})
foreach(f ${GAME_C} ${LIB_C})
	get_filename_component(n ${f} NAME_WE)
	set_property(SOURCE ${f} APPEND PROPERTY COMPILE_DEFINITIONS PORT_TU_${n})
endforeach()
if(MSVC AND NOT CMAKE_C_COMPILER_ID MATCHES "Clang")
	message(FATAL_ERROR "build with clang-cl, MinGW or MSYS2: MSVC's cl does not take the game's C89")
endif()
target_compile_options(mdgame PRIVATE ${GAME_C_OPTS})
if(CMAKE_C_COMPILER_ID MATCHES "Clang")
	target_compile_options(mdgame PRIVATE -Wno-everything)
endif()

# ---- the port: its own C, and the runtime's Worlds of Ultima layer (runtime/wou: the OSI, timer,
# input, DOS calls, STRAX.DRV, the library's EMS, PIT, file and LZW routines) ----
file(GLOB PORT_C sys/*.c gfx/*.c)
list(APPEND PORT_C ${RT_WOU_C})
add_executable(md ${PORT_C} $<TARGET_OBJECTS:rt> $<TARGET_OBJECTS:mdgame>)
target_include_directories(md PRIVATE ${CMAKE_CURRENT_SOURCE_DIR} ${CMAKE_CURRENT_SOURCE_DIR}/sys ${RT_WOU_DIR}
	${CMAKE_CURRENT_SOURCE_DIR}/gfx ${CMAKE_CURRENT_SOURCE_DIR}/include ${RT_HOST_INC})
target_compile_options(md PRIVATE -fsigned-char -fwrapv -fno-strict-aliasing "SHELL:-iquote ${RT_INCLUDE}")
target_link_libraries(md PRIVATE ${SDL2_TARGET} m)
if(WIN32)
	target_link_options(md PRIVATE -mwindows)
	target_link_libraries(md PRIVATE ole32 shell32)
endif()
if(NOT WIN32)
	target_compile_definitions(md PRIVATE _POSIX_C_SOURCE=200809L _DEFAULT_SOURCE)
endif()
