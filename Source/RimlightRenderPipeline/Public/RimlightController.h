// Copyright © 2024-2025 kafues511 All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "RimlightController.generated.h"

class URimlightSettingsDataAsset;

UCLASS()
class RIMLIGHTRENDERPIPELINE_API ARimlightController : public AActor
{
	GENERATED_BODY()

public:
	ARimlightController();

public:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void BeginDestroy() override;
	virtual void Destroyed() override;
#if WITH_EDITOR
	virtual void OnConstruction(const FTransform& Transform) override;
#endif  // WITH_EDITOR

public:
	/**
	 * @brief リムの設定
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rimlight")
	URimlightSettingsDataAsset* RimlightSettings;
};
