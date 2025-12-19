// Copyright © 2024-2025 kafues511 All Rights Reserved.

#include "RimlightViewExtension.h"
#include "PostProcess/PostProcessMaterialInputs.h"
#include "ScreenRendering.h"
#include "SystemTextures.h"
#include "DataDrivenShaderPlatformInfo.h"
#include "RimlightSubsystem.h"

DECLARE_GPU_STAT(Rimlight);

class FRimlightPS : public FGlobalShader
{
public:
	DECLARE_GLOBAL_SHADER(FRimlightPS);
	SHADER_USE_PARAMETER_STRUCT(FRimlightPS, FGlobalShader);

	class FWorldSpaceUnit : SHADER_PERMUTATION_BOOL("WORLD_SPACE_UNIT");
	using FPermutationDomain = TShaderPermutationDomain<FWorldSpaceUnit>;

	BEGIN_SHADER_PARAMETER_STRUCT(FParameters, )
		SHADER_PARAMETER_STRUCT_REF(FViewUniformShaderParameters, View)
		SHADER_PARAMETER_STRUCT_INCLUDE(FSceneTextureShaderParameters, SceneTextures)
		SHADER_PARAMETER(float, Radius)
		SHADER_PARAMETER(float, Bias)
		SHADER_PARAMETER(FVector3f, Color)
		RENDER_TARGET_BINDING_SLOTS()
	END_SHADER_PARAMETER_STRUCT()

	static bool ShouldCompilePermutation(const FGlobalShaderPermutationParameters& Parameters)
	{
		return IsFeatureLevelSupported(Parameters.Platform, ERHIFeatureLevel::SM5) || IsFeatureLevelSupported(Parameters.Platform, ERHIFeatureLevel::SM6);
	}
};

IMPLEMENT_GLOBAL_SHADER(FRimlightPS, "/Plugin/RimlightRenderPipeline/Private/Rimlight.usf", "MainPS", SF_Pixel);

FRimlightViewExtension::FRimlightViewExtension(const FAutoRegister& AutoRegister, URimlightSubsystem* InRimlightSubsystem)
	: FSceneViewExtensionBase(AutoRegister)
	, RimlightSubsystem(InRimlightSubsystem)
{
}

void FRimlightViewExtension::Invalidate()
{
	RimlightSubsystem = nullptr;
}

void FRimlightViewExtension::SetupViewFamily(FSceneViewFamily& InViewFamily)
{
	check(IsInGameThread());

	if (!IsValid(RimlightSubsystem))
	{
		return;
	}

	FinalRimlightSettings = RimlightSubsystem->GetRimlightSettings();
}

void FRimlightViewExtension::SubscribeToPostProcessingPass(EPostProcessingPass Pass, const FSceneView& InView, FPostProcessingPassDelegateArray& InOutPassCallbacks, bool bIsPassEnabled)
{
	if (Pass == EPostProcessingPass::BeforeDOF)
	{
		InOutPassCallbacks.Add(FAfterPassCallbackDelegate::CreateRaw(this, &FRimlightViewExtension::PostProcessPass_RenderThread));
	}
}

FScreenPassTexture FRimlightViewExtension::PostProcessPass_RenderThread(FRDGBuilder& GraphBuilder, const FSceneView& View, const FPostProcessMaterialInputs& Inputs)
{
	Inputs.Validate();
	
	const FScreenPassTextureSlice SceneColorOutput = Inputs.GetSceneColorOutput(EBlendableLocation::BL_SceneColorBeforeDOF);
	const FScreenPassTexture SceneColor = FScreenPassTexture::CopyFromSlice(GraphBuilder, SceneColorOutput);

	FScreenPassRenderTarget Output = Inputs.OverrideOutput;

	if (!Output.IsValid())
	{
		Output = FScreenPassRenderTarget(SceneColor, ERenderTargetLoadAction::ELoad);
	}

	if (!FinalRimlightSettings.bEnabled)
	{
		return MoveTemp(Output);
	}

	{
		FRDGTextureDesc OutputDesc = SceneColorOutput.TextureSRV->Desc.Texture->Desc;
		OutputDesc.Dimension = ETextureDimension::Texture2D;
		OutputDesc.ArraySize = 1;

		OutputDesc.Reset();
		if (Inputs.OutputFormat != PF_Unknown)
		{
			OutputDesc.Format = Inputs.OutputFormat;
		}
		OutputDesc.ClearValue = FClearValueBinding(FLinearColor::Black);
		OutputDesc.Flags &= (~ETextureCreateFlags::FastVRAM);

		Output = FScreenPassRenderTarget(GraphBuilder.CreateTexture(OutputDesc, TEXT("PostProcessMaterial")), SceneColorOutput.ViewRect, View.GetOverwriteLoadAction());
	}

	RDG_EVENT_SCOPE(GraphBuilder, "Rimlight");
	RDG_GPU_STAT_SCOPE(GraphBuilder, Rimlight);

	const FScreenPassTextureViewport InputViewport(SceneColor);
	const FScreenPassTextureViewport OutputViewport(InputViewport);

	FGlobalShaderMap* ShaderMap = GetGlobalShaderMap(View.GetFeatureLevel());

	{
		FRimlightPS::FPermutationDomain PermutationVector;
		PermutationVector.Set<FRimlightPS::FWorldSpaceUnit>(FinalRimlightSettings.bWorldSpaceRadiusUnit);

		TShaderMapRef<FScreenVS> VertexShader(ShaderMap);
		TShaderMapRef<FRimlightPS> PixelShader(ShaderMap, PermutationVector);

		FRimlightPS::FParameters* PassParameters = GraphBuilder.AllocParameters<FRimlightPS::FParameters>();
		PassParameters->View = View.ViewUniformBuffer;
		PassParameters->SceneTextures = Inputs.SceneTextures;
		PassParameters->Radius = FinalRimlightSettings.Radius;
		PassParameters->Bias = FinalRimlightSettings.Bias;
		PassParameters->Color = FVector3f(FinalRimlightSettings.Color);
		PassParameters->RenderTargets[0] = Output.GetRenderTargetBinding();

		AddDrawScreenPass(
			GraphBuilder,
			RDG_EVENT_NAME("Rimlight"),
			View,
			OutputViewport,
			InputViewport,
			VertexShader,
			PixelShader,
			TStaticBlendState<>::GetRHI(),
			TStaticDepthStencilState<false, CF_Always>::GetRHI(),
			PassParameters);
	}

	return MoveTemp(Output);
}
