// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Components/ActorComponent.h"
#include "GameAbilitySystem/DataTree/SkillTreeData.h"
#include "GAS/GameAbilitySystem/AttributeSet/BasicAttributeSet.h"
#include "SkillTreeComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FSkillTreeReset);

class USkillTreeData;

UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class GAS_API USkillTreeComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	// Sets default values for this component's properties
	USkillTreeComponent();

protected:
	// Called when the game starts
	virtual void BeginPlay() override;
	
	UFUNCTION(BlueprintCallable, Category = "Skill Tree")
	bool TryUpgradeSkill( FGameplayTag SkillTag) ;
	
	UFUNCTION(BlueprintPure, Category = "SkillTree")
	//int32 GetCurrentSkillPoints() const;
	int32 GetCurrentSkillPoints() ;
	
	// 获取当前技能点（供 UI 显示）
	//UFUNCTION(BlueprintPure, Category = "SkillTree")
	//int32 GetCurrentSkillPoints() const { return CurrentSkillPoints; }
	
	UFUNCTION(BlueprintPure, Category = "SkillTree")
	int32 GetAbilityLevelByTag(FGameplayTag SkillTag) const;
	
	/** 重置所有技能树技能等级，并退还已消耗的技能点 */
	UFUNCTION(BlueprintCallable, Category = "SkillTree")
	bool ResetAllSkills();

	/** 技能树重置完成，供 UI 整体刷新 */
	

protected:
	UPROPERTY()
	TMap<FGameplayTag, FActiveGameplayEffectHandle> ActivePassiveEffectHandles;
	
	UPROPERTY(BlueprintAssignable, Category = "SkillTree")
	FSkillTreeReset OnSkillTreeReset;
	
	// 策划配置的技能树数
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SkillTree")
	TObjectPtr<USkillTreeData> CurrentTreeData;
	//TSubclassOf<USkillTreeData> CurrentTreeData;

	// 玩家当前拥有的技能点（存放在 BasicAttributeSet 中）
	//UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "SkillTree")
	//UBasicAttributeSet* CurrentSkillPoints;
	UPROPERTY(EditDefaultsOnly, Category = "SkillTree")
	TSubclassOf<UGameplayEffect> CostSkillPointEffectClass;

	DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnSkillUpgraded, FGameplayTag, SkillTag, int32, NewLevel);
	UPROPERTY(BlueprintAssignable, Category = "SkillTree")
	FOnSkillUpgraded OnSkillUpgraded;
	
	DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnSkillPointsChanged,int32, CurrentSkillPoints);
	UPROPERTY(BlueprintAssignable, Category = "SkillTree")
	FOnSkillPointsChanged OnSkillPointsChanged;
	// 辅助函数：扣除技能点
	bool ConsumeSkillPoints(int32 Amount);

public:
	// Called every frame
	virtual void TickComponent(float DeltaTime, ELevelTick TickType,
	                           FActorComponentTickFunction* ThisTickFunction) override;
	
	void ApplyPassiveEffectForLevel(FGameplayTag SkillTag, const FSkillNodeInfo& NodeInfo,
								UAbilitySystemComponent* ASC, int32 NewLevel);
	
	void ApplyInstantEffect(const FSkillNodeInfo& NodeInfo,	UAbilitySystemComponent* ASC);
};
