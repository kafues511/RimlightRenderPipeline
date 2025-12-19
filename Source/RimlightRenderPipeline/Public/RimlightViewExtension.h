// Copyright © 2024-2025 kafues511 All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "SceneViewExtension.h"
#include "RimlightSettingsDataAsset.h"

class URimlightSubsystem;

class RIMLIGHTRENDERPIPELINE_API FRimlightViewExtension : public FSceneViewExtensionBase
{
public:
	FRimlightViewExtension(const FAutoRegister& AutoRegister, URimlightSubsystem* InRimlightSubsystem);

	virtual ~FRimlightViewExtension() = default;
	virtual void SetupViewFamily(FSceneViewFamily& InViewFamily) override;
	virtual void SetupView(FSceneViewFamily& InViewFamily, FSceneView& InView) override {}
	virtual void BeginRenderViewFamily(FSceneViewFamily& InViewFamily) override {}

	/**
	 * This will be called at the beginning of post processing to make sure that each view extension gets a chance to subscribe to a post-processing pass event.
	 *  - The pass MUST write to the override output texture if it is active (this occurs when the pass is the last in the post processing chain writing to the back buffer).
	 *    For performance reasons it is recommended to only subscribe to a pass when the pass will produce a GPU resource.
	 */
	virtual void SubscribeToPostProcessingPass(EPostProcessingPass Pass, const FSceneView& InView, FPostProcessingPassDelegateArray& InOutPassCallbacks, bool bIsPassEnabled) override;

public:
	void Invalidate();

	FScreenPassTexture PostProcessPass_RenderThread(FRDGBuilder& GraphBuilder, const FSceneView& View, const FPostProcessMaterialInputs& Inputs);

private:
	UPROPERTY()
	URimlightSubsystem* RimlightSubsystem;

	/**
	 * The final settings for the current viewer position.
	 * Setup by the main thread, passed to the render thread and never touched again by the main thread.
	 */
	FRimlightSettings FinalRimlightSettings;
};
