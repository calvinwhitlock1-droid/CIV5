#pragma once

#include "Modules/ModuleManager.h"

// CivView module entry point: rendering, input, and UI.
// Reads game state from CivSim and never mutates rules directly.
class FCivViewModule : public IModuleInterface
{
public:
	virtual void StartupModule() override;
	virtual void ShutdownModule() override;
};
