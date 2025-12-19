// Copyright © 2024-2025 kafues511 All Rights Reserved.

#include "RimlightController.h"
#include "RimlightSettingsDataAsset.h"
#include "RimlightSubsystem.h"

ARimlightController::ARimlightController()
{
	PrimaryActorTick.bCanEverTick = false;
	PrimaryActorTick.bStartWithTickEnabled = false;
}

void ARimlightController::BeginPlay()
{
	Super::BeginPlay();
	
	if (URimlightSubsystem* Subsystem = URimlightSubsystem::GetCurrent(GetWorld()))
	{
		Subsystem->SetRimlightSettings(RimlightSettings);
	}
}

void ARimlightController::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (URimlightSubsystem* Subsystem = URimlightSubsystem::GetCurrent(GetWorld()))
	{
		Subsystem->SetRimlightSettings(nullptr);
	}

	Super::EndPlay(EndPlayReason);
}

void ARimlightController::BeginDestroy()
{
	if (URimlightSubsystem* Subsystem = URimlightSubsystem::GetCurrent(GetWorld()))
	{
		Subsystem->SetRimlightSettings(nullptr);
	}

	Super::BeginDestroy();
}

void ARimlightController::Destroyed()
{
	if (URimlightSubsystem* Subsystem = URimlightSubsystem::GetCurrent(GetWorld()))
	{
		Subsystem->SetRimlightSettings(nullptr);
	}

	Super::Destroyed();
}

#if WITH_EDITOR
void ARimlightController::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);

	if (URimlightSubsystem* Subsystem = URimlightSubsystem::GetCurrent(GetWorld()))
	{
		Subsystem->SetRimlightSettings(RimlightSettings);
	}
}
#endif  // WITH_EDITOR
