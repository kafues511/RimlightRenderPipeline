// Copyright © 2024-2025 kafues511 All Rights Reserved.

#include "RimlightSubsystem.h"
#include "RimlightSettingsDataAsset.h"
#include "RimlightViewExtension.h"

void URimlightSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	ViewExtension = FSceneViewExtensions::NewExtension<FRimlightViewExtension>(this);
}

void URimlightSubsystem::Deinitialize()
{
	ENQUEUE_RENDER_COMMAND(RimlightSubsystem_Deinitialize)([this](FRHICommandListImmediate& RHICmdList)
	{
		ViewExtension->Invalidate();
		ViewExtension.Reset();
		ViewExtension = nullptr;
	});
}

URimlightSubsystem* URimlightSubsystem::GetCurrent(const UWorld* World)
{
	return UWorld::GetSubsystem<URimlightSubsystem>(World);
}

const FRimlightSettings URimlightSubsystem::GetRimlightSettings() const
{
	if (IsValid(RimlightSettings))
	{
		return RimlightSettings->Settings;
	}
	return FRimlightSettings();
}

void URimlightSubsystem::SetRimlightSettings(URimlightSettingsDataAsset* NewValue)
{
	RimlightSettings = NewValue;
}
