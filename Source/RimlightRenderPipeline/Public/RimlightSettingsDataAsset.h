// Copyright © 2024-2025 kafues511 All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "RimlightSettingsDataAsset.generated.h"

/**
 * @brief リムライトの種類
 */
UENUM(BlueprintType)
enum class ERimlightType : uint8
{
	/**
	 * @brief シンプルなリムライト
	 */
	Simple,
	/**
	 * @brief リムを書いた後にブラーを適用する
	 */
	Blur,

	MAX UMETA(Hidden)
};

/**
 * @brief リムライトの設定
 */
USTRUCT(BlueprintType, meta = (HiddenByDefault))
struct FRimlightSettings
{
	GENERATED_BODY()

public:
	/**
	 * @brief リムライトの有効性
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Rimlight Settings", meta = (DisplayName = "Enabled / 有効性"))
	bool bEnabled = false;

	/**
	 * @brief リムライトの太さ
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Rimlight Settings", meta = (DisplayName = "Radius / 線の太さ"))
	float Radius = 1.0f;

	/**
	 * @brief 線の太さの単位をワールド単位にするか
	 * trueの場合はワールド単位, falseの場合はスクリーンスペース単位
	 * ワールド単位にすると画面サイズが変わっても太さを保てます。
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Rimlight Settings", meta = (DisplayName = "World Space Radius Unit / 線の太さの単位をワールド単位にするか"))
	bool bWorldSpaceRadiusUnit = false;

	/**
	 * @brief リムライトのバイアス
	 * 値を上げるとリムが描かれる範囲を狭められます。
	 * 値を小さくするとリムが描かれる範囲が広がりますが、アーティファクトが発生しやすいです。
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Rimlight Settings", meta = (DisplayName = "Bias"))
	float Bias = 1.0f;

	/**
	 * @brief ぼかしの範囲
	 * 値が大きいと広範囲になるため負荷が高いです。
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Rimlight Settings", meta = (DisplayName = "Kernel", EditCondition = "Type == ERimlightType::Blur"))
	int32 Kernel = 16;

	/**
	 * @brief ぼかし度合い
	 * 値が小さいほどくっきりします。
	 * 値が大きいほどぼやけます。
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Rimlight Settings", meta = (DisplayName = "Sigma", EditCondition = "Type == ERimlightType::Blur"))
	float Sigma = 1.0f;

	/**
	 * @brief リムライトの色
	 * SceneColorに対して乗算影響です。
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Rimlight Settings", meta = (DisplayName = "Color / リムの色"))
	FLinearColor Color = FLinearColor::Red;

	/**
	 * @brief リムライトの種類
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Rimlight Settings", meta = (DisplayName = "Type / リムの種類"))
	ERimlightType Type = ERimlightType::Simple;
};

/**
 * @brief リムライトの設定
 */
UCLASS(BlueprintType, Category = "Rimlight")
class RIMLIGHTRENDERPIPELINE_API URimlightSettingsDataAsset : public UDataAsset
{
	GENERATED_BODY()

public:
	/**
	 * @brief リムライトの設定
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Rimlight Settings")
	FRimlightSettings Settings;
};
