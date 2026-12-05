#pragma once

// Export macros for the DLL build.
// Unreal Build Tool defines CIVSIM_API as DLLEXPORT (when compiling CivSim) or DLLIMPORT
// (when compiling a module that uses CivSim). Unreal normally defines those two names in
// its platform header, which CivSim does not include, so they are defined here if missing.
// Headless builds leave CIVSIM_API empty.
#if defined(_MSC_VER)
#ifndef DLLEXPORT
#define DLLEXPORT __declspec(dllexport)
#endif
#ifndef DLLIMPORT
#define DLLIMPORT __declspec(dllimport)
#endif
#endif

#ifndef CIVSIM_API
#define CIVSIM_API
#endif
