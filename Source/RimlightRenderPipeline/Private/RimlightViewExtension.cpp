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
	class FRimlightType : SHADER_PERMUTATION_ENUM_CLASS("RIMLIGHT_TYPE", ERimlightType);
	using FPermutationDomain = TShaderPermutationDomain<FWorldSpaceUnit, FRimlightType>;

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

class FRimlightBlurPS : public FGlobalShader
{
public:
	DECLARE_GLOBAL_SHADER(FRimlightBlurPS);
	SHADER_USE_PARAMETER_STRUCT(FRimlightBlurPS, FGlobalShader);

	class FHorizontalPass : SHADER_PERMUTATION_BOOL("HORIZONTAL_PASS");
	using FPermutationDomain = TShaderPermutationDomain<FHorizontalPass>;

	BEGIN_SHADER_PARAMETER_STRUCT(FParameters, )
		SHADER_PARAMETER_STRUCT_REF(FViewUniformShaderParameters, View)
		SHADER_PARAMETER_STRUCT_INCLUDE(FSceneTextureShaderParameters, SceneTextures)
		SHADER_PARAMETER(uint32, Kernel)
		SHADER_PARAMETER(float, Sigma)
		SHADER_PARAMETER(FVector3f, Color)
		SHADER_PARAMETER_RDG_TEXTURE(Texture2D, RimlightWeightTexture)
		RENDER_TARGET_BINDING_SLOTS()
	END_SHADER_PARAMETER_STRUCT()

	static bool ShouldCompilePermutation(const FGlobalShaderPermutationParameters& Parameters)
	{
		return IsFeatureLevelSupported(Parameters.Platform, ERHIFeatureLevel::SM5) || IsFeatureLevelSupported(Parameters.Platform, ERHIFeatureLevel::SM6);
	}
};

IMPLEMENT_GLOBAL_SHADER(FRimlightPS, "/Plugin/RimlightRenderPipeline/Private/Rimlight.usf", "MainPS", SF_Pixel);
IMPLEMENT_GLOBAL_SHADER(FRimlightBlurPS, "/Plugin/RimlightRenderPipeline/Private/RimlightBlur.usf", "MainPS", SF_Pixel);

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

	if (FinalRimlightSettings.Type == ERimlightType::Simple)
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

	if (FinalRimlightSettings.Type == ERimlightType::Simple)
	{
		FRimlightPS::FPermutationDomain PermutationVector;
		PermutationVector.Set<FRimlightPS::FWorldSpaceUnit>(FinalRimlightSettings.bWorldSpaceRadiusUnit);
		PermutationVector.Set<FRimlightPS::FRimlightType>(FinalRimlightSettings.Type);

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
	else if (FinalRimlightSettings.Type == ERimlightType::Blur)
	{
		FRDGTextureRef RimlightDepthTexture, RimlightWeightTexture, RimlightBlurHorizontalTexture;
		{
			FRDGTextureDesc RimlightDepthDesc = FRDGTextureDesc::Create2D(
				SceneColorOutput.TextureSRV->Desc.Texture->Desc.Extent,
				PF_DepthStencil,
				FClearValueBinding(0.0, 255u),
				TexCreate_DepthStencilTargetable);
			RimlightDepthTexture = GraphBuilder.CreateTexture(RimlightDepthDesc, TEXT("Rimlight.Depth"));

			FRDGTextureDesc RimlightWeightDesc = FRDGTextureDesc::Create2D(
				SceneColorOutput.TextureSRV->Desc.Texture->Desc.Extent,
				PF_R8G8,
				FClearValueBinding::Black,
				TexCreate_RenderTargetable | TexCreate_ShaderResource);
			RimlightWeightTexture = GraphBuilder.CreateTexture(RimlightWeightDesc, TEXT("Rimlight.Weight"));

			FRDGTextureDesc RimlightBlurHorizontalDesc = FRDGTextureDesc::Create2D(
				SceneColorOutput.TextureSRV->Desc.Texture->Desc.Extent,
				PF_R8G8,
				FClearValueBinding::Black,
				TexCreate_RenderTargetable | TexCreate_ShaderResource);
			RimlightBlurHorizontalTexture = GraphBuilder.CreateTexture(RimlightBlurHorizontalDesc, TEXT("Rimlight.Blur.Horizontal"));
		}

		{
			FRimlightPS::FPermutationDomain PermutationVector;
			PermutationVector.Set<FRimlightPS::FWorldSpaceUnit>(FinalRimlightSettings.bWorldSpaceRadiusUnit);
			PermutationVector.Set<FRimlightPS::FRimlightType>(FinalRimlightSettings.Type);

			TShaderMapRef<FScreenVS> VertexShader(ShaderMap);
			TShaderMapRef<FRimlightPS> PixelShader(ShaderMap, PermutationVector);

			FRimlightPS::FParameters* PassParameters = GraphBuilder.AllocParameters<FRimlightPS::FParameters>();
			PassParameters->View = View.ViewUniformBuffer;
			PassParameters->SceneTextures = Inputs.SceneTextures;
			PassParameters->Radius = FinalRimlightSettings.Radius;
			PassParameters->Bias = FinalRimlightSettings.Bias;
			PassParameters->Color = FVector3f(FinalRimlightSettings.Color);
			PassParameters->RenderTargets[0] = FRenderTargetBinding(RimlightWeightTexture, ERenderTargetLoadAction::EClear);
			PassParameters->RenderTargets.DepthStencil = FDepthStencilBinding(RimlightDepthTexture, ERenderTargetLoadAction::ENoAction, ERenderTargetLoadAction::EClear, FExclusiveDepthStencil::DepthNop_StencilWrite);
			
			AddDrawScreenPass(
				GraphBuilder,
				RDG_EVENT_NAME("RimlightWeight"),
				View,
				OutputViewport,
				InputViewport,
				VertexShader,
				PixelShader,
				TStaticBlendState<CW_RG>::GetRHI(),
				TStaticDepthStencilState<
					false, CF_Always,
					true,  CF_Always, SO_Keep, SO_Keep, SO_Replace,
					false, CF_Always, SO_Keep, SO_Keep, SO_Replace>::GetRHI(),
				PassParameters);
		}

		{
			FRimlightBlurPS::FPermutationDomain PermutationVector;
			PermutationVector.Set<FRimlightBlurPS::FHorizontalPass>(true);

			TShaderMapRef<FScreenVS> VertexShader(ShaderMap);
			TShaderMapRef<FRimlightBlurPS> PixelShader(ShaderMap, PermutationVector);

			FRimlightBlurPS::FParameters* PassParameters = GraphBuilder.AllocParameters<FRimlightBlurPS::FParameters>();
			PassParameters->View = View.ViewUniformBuffer;
			PassParameters->SceneTextures = Inputs.SceneTextures;
			PassParameters->Kernel = static_cast<uint32>(FMath::Max(1, FinalRimlightSettings.Kernel));
			PassParameters->Sigma = FMath::Max(0.0001f, FinalRimlightSettings.Sigma);
			PassParameters->Color = FVector3f(FinalRimlightSettings.Color);
			PassParameters->RimlightWeightTexture = RimlightWeightTexture;
			PassParameters->RenderTargets[0] = FRenderTargetBinding(RimlightBlurHorizontalTexture, ERenderTargetLoadAction::EClear);
			PassParameters->RenderTargets.DepthStencil = FDepthStencilBinding(RimlightDepthTexture, ERenderTargetLoadAction::ENoAction, ERenderTargetLoadAction::ELoad, FExclusiveDepthStencil::DepthNop_StencilRead);

			AddDrawScreenPass(
				GraphBuilder,
				RDG_EVENT_NAME("RimlightBlur (Horizontal)"),
				View,
				OutputViewport,
				InputViewport,
				VertexShader,
				PixelShader,
				TStaticBlendState<CW_RG>::GetRHI(),
				TStaticDepthStencilState<
					false, CF_Always,
					true,  CF_Equal,  SO_Keep, SO_Keep, SO_Keep,
					false, CF_Always, SO_Keep, SO_Keep, SO_Keep>::GetRHI(),
				PassParameters);
		}

		{
			FRimlightBlurPS::FPermutationDomain PermutationVector;
			PermutationVector.Set<FRimlightBlurPS::FHorizontalPass>(false);

			TShaderMapRef<FScreenVS> VertexShader(ShaderMap);
			TShaderMapRef<FRimlightBlurPS> PixelShader(ShaderMap, PermutationVector);

			FRimlightBlurPS::FParameters* PassParameters = GraphBuilder.AllocParameters<FRimlightBlurPS::FParameters>();
			PassParameters->View = View.ViewUniformBuffer;
			PassParameters->SceneTextures = Inputs.SceneTextures;
			PassParameters->Kernel = static_cast<uint32>(FMath::Max(1, FinalRimlightSettings.Kernel));
			PassParameters->Sigma = FMath::Max(0.0001f, FinalRimlightSettings.Sigma);
			PassParameters->Color = FVector3f(FinalRimlightSettings.Color);
			PassParameters->RimlightWeightTexture = RimlightBlurHorizontalTexture;
			PassParameters->RenderTargets[0] = Output.GetRenderTargetBinding();
			PassParameters->RenderTargets.DepthStencil = FDepthStencilBinding(RimlightDepthTexture, ERenderTargetLoadAction::ENoAction, ERenderTargetLoadAction::ELoad, FExclusiveDepthStencil::DepthNop_StencilRead);

			AddDrawScreenPass(
				GraphBuilder,
				RDG_EVENT_NAME("RimlightBlur (Vertical)"),
				View,
				OutputViewport,
				InputViewport,
				VertexShader,
				PixelShader,
				TStaticBlendState<CW_RGB, BO_Add, BF_DestColor, BF_Zero, BO_Add, BF_One, BF_Zero>::GetRHI(),
				TStaticDepthStencilState<
					false, CF_Always,
					true,  CF_Equal,  SO_Keep, SO_Keep, SO_Keep,
					false, CF_Always, SO_Keep, SO_Keep, SO_Keep>::GetRHI(),
				PassParameters);
		}
	}

	return MoveTemp(Output);
}
