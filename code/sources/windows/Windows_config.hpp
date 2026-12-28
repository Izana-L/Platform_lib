#pragma once

// Header PRIVADO: el único punto de entrada a windows.h. Lo incluyen los .cpp de
// code/sources/windows y sus tests. Nunca un header de code/headers.

// Sin esto, windows.h define min y max como macros y arrastra cabeceras que no hacen falta.
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif

#include <windows.h>
