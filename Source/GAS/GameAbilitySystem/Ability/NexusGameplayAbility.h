// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
//#include "../../../../../../Epic Games/UE_5.6/Engine/Plugins/Runtime/USDCore/Source/ThirdParty/USD/include/pxr/usd/usdGeom/cone.h"
#include "Abilities/GameplayAbility.h"
#include "NexusGameplayAbility.generated.h"

/**
 * 
 */
UENUM(BlueprintType,Category="Input")
enum class EAbilityInputID : uint8
{
	None  UMETA(DisplayName="None"),//0
	PrimaryAbility UMETA(DisplayName="Primary Ability"),//1
	SecondaryAbility UMETA(DisplayName="Secondary Ability"),//2
	MovementAbility UMETA(DisplayName="Movement Ability"),//3
	DefenseAbility UMETA(DisplayName="Defense Ability"),//4
};
 
UCLASS()
class GAS_API UNexusGameplayAbility : public UGameplayAbility
{
	GENERATED_BODY()
	
public:
    UNexusGameplayAbility();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "UI")
	bool ShouldShowInAbilitiesBar=false;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "UI")
	UTexture2D* AbilityIcon;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Input")
	EAbilityInputID InputID=EAbilityInputID::None;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Input")
	FText SkillDisplayName;	
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Input")
	bool bShouldAutoActivate=false;
	
	UFUNCTION(BlueprintCallable, Category = "Helpers")
	bool HasPC() const; 	
	
};
