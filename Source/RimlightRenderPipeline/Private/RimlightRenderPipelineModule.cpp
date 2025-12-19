// Copyright © 2024-2025 kafues511 All Rights Reserved.

#include "RimlightRenderPipelineModule.h"
#include "ShaderCore.h"
#include "Interfaces/IPluginManager.h"
#include "Misc/Paths.h"
#include "Modules/ModuleManager.h"

#define LOCTEXT_NAMESPACE "FRimlightRenderPipelineModule"

void FRimlightRenderPipelineModule::StartupModule()
{
	FString PluginShaderDir = FPaths::Combine(IPluginManager::Get().FindPlugin(TEXT("RimlightRenderPipeline"))->GetBaseDir(), TEXT("Shaders"));
	AddShaderSourceDirectoryMapping(TEXT("/Plugin/RimlightRenderPipeline"), PluginShaderDir);
}

void FRimlightRenderPipelineModule::ShutdownModule()
{
}

#undef LOCTEXT_NAMESPACE
	
IMPLEMENT_MODULE(FRimlightRenderPipelineModule, RimlightRenderPipeline)
