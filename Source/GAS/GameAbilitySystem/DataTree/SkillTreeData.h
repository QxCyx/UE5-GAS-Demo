// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "GameplayAbilitySpec.h"
#include "GameAbilitySystem/Ability/NexusGameplayAbility.h"
#include "SkillTreeData.generated.h"

/**
 * 
 */

USTRUCT(BlueprintType)
struct FSkillNodeInfo
{
	GENERATED_BODY()

	// 唯一标识符（比如 Skill.Fireball, Skill.Teleport）
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	FGameplayTag SkillTag;

	// 对应的技能类
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	TSubclassOf<UGameplayAbility> AbilityClass;

	// 最大等级
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	int32 MaxLevel = 3;

	// 升级消耗数组：索引 0 代表升到 2 级的花费，索引 1 代表升到 3 级的花费
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	TArray<int32> UpgradeCosts = { 1, 2 }; 
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	EAbilityInputID AssignInputID = EAbilityInputID::None; 
	
	// 技能图标
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
    UTexture2D* SkillIcon; 
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	UTexture2D* UngetSkillIcon; 
	
	// 技能名称
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	FText SkillName;	
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Skill")
	TSubclassOf<UGameplayEffect> PassiveEffectClass;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Skill")
	TSubclassOf<UGameplayEffect> InstantEffectClass;
};


UCLASS()
class GAS_API USkillTreeData : public UPrimaryDataAsset
{
	GENERATED_BODY()
public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Skill Tree")
	TArray<FSkillNodeInfo> SkillNodes;
};
