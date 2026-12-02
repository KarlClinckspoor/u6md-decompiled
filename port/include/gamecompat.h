/* Martian Dreams' own declarations for the runtime's compat.h (runtime/include/compat.h includes
   this file, force-included into every game source compiled for the host). Savage Empire's
   port/include/gamecompat.h is the model. */
#ifndef PORT_GAMECOMPAT_H
#define PORT_GAMECOMPAT_H

/* STRAX.DRV's AdLib entry (runtime/wou/strax.c): SRC/music.c's InitSound takes its driver's
   entries from there (its host branch, Phase E) */
#include "strax.h"

#endif
