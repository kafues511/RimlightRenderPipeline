// Copyright © 2024-2025 kafues511 All Rights Reserved.

#pragma once

#include "Modules/ModuleManager.h"

class FRimlightRenderPipelineModule : public IModuleInterface
{
public:
	virtual void StartupModule() override;
	virtual void ShutdownModule() override;
};
