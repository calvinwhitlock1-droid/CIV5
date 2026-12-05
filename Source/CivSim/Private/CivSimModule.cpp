#include "Modules/ModuleManager.h"

// Registers the CivSim module with Unreal's module system.
// The module itself holds no engine state; it exists so UBT builds it as a
// separate unit that CivView can depend on.
IMPLEMENT_MODULE(FDefaultModuleImpl, CivSim);
