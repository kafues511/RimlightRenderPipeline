// Copyright © 2024-2025 kafues511 All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "RimlightSubsystem.generated.h"

class URimlightSettingsDataAsset;
class FRimlightViewExtension;

UCLASS()
class RIMLIGHTRENDERPIPELINE_API URimlightSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

public:
	/**
	 * @brief RimlightSubsystemを取得
	 * @param World 
	 * @return 
	 */
	static URimlightSubsystem* GetCurrent(const UWorld* World);

	UFUNCTION(BlueprintCallable)
	const FRimlightSettings GetRimlightSettings() const;

	UFUNCTION(BlueprintCallable)
	void SetRimlightSettings(URimlightSettingsDataAsset* NewValue);

private:
	TSharedPtr<FRimlightViewExtension, ESPMode::ThreadSafe> ViewExtension;

	/**
	 * @brief リムの設定
	 */
	UPROPERTY()
	URimlightSettingsDataAsset* RimlightSettings;
};
