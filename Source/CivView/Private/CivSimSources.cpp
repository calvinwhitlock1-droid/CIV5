// Compiles the CivSim sources into the CivView binary.
//
// CivSim is plain C++ with no Unreal dependency. Built as its own DLL it allocates
// with the C runtime heap, while Unreal modules allocate with FMemory. CivSim types
// own std containers that are filled on one side and freed on the other, so two DLLs
// corrupt the heap and crash the editor. One binary means one allocator.
//
// Add every new file in Source/CivSim/Private here.
#include "../../CivSim/Private/Hex.cpp"
#include "../../CivSim/Private/Ai.cpp"
#include "../../CivSim/Private/Cities.cpp"
#include "../../CivSim/Private/Combat.cpp"
#include "../../CivSim/Private/Map.cpp"
#include "../../CivSim/Private/Tables.cpp"
#include "../../CivSim/Private/Units.cpp"
#include "../../CivSim/Private/Visibility.cpp"
#include "../../CivSim/Private/Movement.cpp"
#include "../../CivSim/Private/TurnLoop.cpp"
