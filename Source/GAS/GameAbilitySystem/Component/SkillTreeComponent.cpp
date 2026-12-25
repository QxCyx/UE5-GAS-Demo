// Fill out your copyright notice in the Description page of Project Settings.


#include "SkillTreeComponent.h"
#include "GameplayAbilitySpec.h"
#include "AbilitySystemComponent.h"
#include "AbilitySystemInterface.h"
#include "GameAbilitySystem/DataTree/SkillTreeData.h"


// Sets default values for this component's properties
USkillTreeComponent::USkillTreeComponent()
{
	// Set this component to be initialized when the game starts, and to be ticked every frame.  You can turn these features
	// off to improve performance if you don't need them.
	PrimaryComponentTick.bCanEverTick = true;

	// ...
}


// Called when the game starts
void USkillTreeComponent::BeginPlay()
{
	Super::BeginPlay();

	// ...
	
}


// Called every frame
void USkillTreeComponent::TickComponent(float DeltaTime, ELevelTick TickType,
                                        FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	// ...
}

bool USkillTreeComponent::TryUpgradeSkill( FGameplayTag SkillTag)
{
	// Implementation for trying to upgrade a skill
	AActor* Owner = GetOwner();
	if (!Owner) 
	{
		UE_LOG(LogTemp, Error, TEXT("技能树组件没有 Owner！"));
		return false;
	}
	UAbilitySystemComponent* ASC =Owner->FindComponentByClass<UAbilitySystemComponent>();
	
	if (!ASC || !ASC->IsOwnerActorAuthoritative()) return false;
	
	FSkillNodeInfo* NodeInfo = CurrentTreeData->SkillNodes.FindByPredicate(
	 	[&](const FSkillNodeInfo& Info) { return Info.SkillTag == SkillTag; }	);
	if (!NodeInfo) return false;
	
	// FSkillNodeInfo* NodeInfo = CurrentTreeData->GetDefaultObject<USkillTreeData>()->SkillNodes.FindByPredicate(
	// 	[&](const FSkillNodeInfo& Info) { return Info.SkillTag == SkillTag; }	);
	// if (!NodeInfo) return false;
	
	// 通过技能类找到当前实例的 Spec
	FGameplayAbilitySpec* Spec = ASC->FindAbilitySpecFromClass(NodeInfo->AbilityClass);
	
	int32 NewLevel = 0;
	
	if (!Spec)
	{		
		if (!ConsumeSkillPoints(NodeInfo->UpgradeCosts[0])) return false; // 扣费
		
		int32 NewInputID = static_cast<int32>(NodeInfo->AssignInputID);

		FGameplayAbilitySpec NewSpec(NodeInfo->AbilityClass, 1, NewInputID, GetOwner());
		ASC->GiveAbility(NewSpec); 
		
		//float CurrentSkillPoints = GetCurrentSkillPoints();
		NewLevel = NewSpec.Level;		
	}
	else
	{
		//已解锁升级
		if (Spec->Level >= NodeInfo->MaxLevel) return false;

		int32 CostIndex = Spec->Level - 1;   // 当前等级 1 级，在数组索引 0
		if (!ConsumeSkillPoints(NodeInfo->UpgradeCosts[CostIndex])) return false;

		Spec->Level += 1;
		ASC->MarkAbilitySpecDirty(*Spec);  // 通知 GAS 同步给客户端
		NewLevel = Spec->Level;
	}
	//
	//
	// if (Spec->Level >= NodeInfo->MaxLevel) return false;
	//
	// int32 CostIndex = Spec->Level - 1; // 当前等级 1 级，在数组索引 0
	// if (!ConsumeSkillPoints(NodeInfo->UpgradeCosts[CostIndex])) return false;
	//
	// Spec->Level += 1; // 升级！
	// ASC->MarkAbilitySpecDirty(*Spec); // 极其重要：通知 GAS 同步给客户端
	
	//OnSkillUpgraded.Broadcast(SkillTag, 1); 
	//OnSkillPointsChanged.Broadcast(GetCurrentSkillPoints()); // 广播技能点变化事件，供 UI 更新
	
	ApplyPassiveEffectForLevel(SkillTag, *NodeInfo, ASC, NewLevel);
	ApplyInstantEffect(*NodeInfo, ASC);

	OnSkillUpgraded.Broadcast(SkillTag,NewLevel); // 广播升级事件，供 UI 更新
	OnSkillPointsChanged.Broadcast(GetCurrentSkillPoints()); // 广播技能点变化事件，供 UI 更新
	return true;
	//return true;
}

int32 USkillTreeComponent::GetCurrentSkillPoints() 
{
	// 1. 获取拥有者
	AActor* Owner = GetOwner();
	if (!Owner) return 0;

	// 2. 转换为 GAS 接口
	IAbilitySystemInterface* ASI = Cast<IAbilitySystemInterface>(Owner);
	if (!ASI) return 0;

	// 3. 获取 ASC
	UAbilitySystemComponent* ASC = ASI->GetAbilitySystemComponent();
	if (!ASC) return 0;

	// 4. 通过 ASC 读取属性值
	float SkillPointsFloat = ASC->GetNumericAttribute(UBasicAttributeSet::GetSkillPointsAttribute());
    
	// 5. 转成整数返回
	return FMath::FloorToInt(SkillPointsFloat); 
}

int32 USkillTreeComponent::GetAbilityLevelByTag(FGameplayTag SkillTag) const
{
	// 1. 获取 Owner 和 ASC
	AActor* Owner = GetOwner();
	if (!Owner) return 0;

	IAbilitySystemInterface* ASI = Cast<IAbilitySystemInterface>(Owner);
	if (!ASI) return 0;

	UAbilitySystemComponent* ASC = ASI->GetAbilitySystemComponent();
	if (!ASC) return 0;

	// 2. 检查当前是否有配置数据资产
	if (!CurrentTreeData) return 0;

	// 3. 在数据资产中查找对应的技能节点
	const FSkillNodeInfo* NodeInfo = CurrentTreeData->SkillNodes.FindByPredicate(
		[&](const FSkillNodeInfo& Info) { return Info.SkillTag == SkillTag; }
	);
    
	// 如果资产里根本没配这个技能，直接返回 0
	if (!NodeInfo || !NodeInfo->AbilityClass) return 0;

	// 4. 在 ASC 中查找该技能类的实例（Spec）
	FGameplayAbilitySpec* Spec = ASC->FindAbilitySpecFromClass(NodeInfo->AbilityClass);
    
	// 5. 如果找到了 Spec，返回它的当前等级；如果没找到（说明没解锁），返回 0
	if (Spec)
	{
		return Spec->Level;
	}

	return 0;
}

bool USkillTreeComponent::ConsumeSkillPoints(int32 Amount)
{	
	if (Amount <= 0) return true;
	
	if (GetCurrentSkillPoints() < Amount) return false; // 点数不够

	// 获取 ASC
	AActor* Owner = GetOwner();
	IAbilitySystemInterface* ASI = Cast<IAbilitySystemInterface>(Owner);
	UAbilitySystemComponent* ASC = ASI->GetAbilitySystemComponent();
	
	// 构造 GE 并应用
	FGameplayEffectSpecHandle Spec = ASC->MakeOutgoingSpec(CostSkillPointEffectClass, 1, ASC->MakeEffectContext());
	Spec.Data->SetSetByCallerMagnitude(FGameplayTag::RequestGameplayTag("Data.Cost"), -Amount); // 传负数表示扣除
	ASC->ApplyGameplayEffectSpecToSelf(*Spec.Data.Get());
    
	return true;    
	
}

void USkillTreeComponent::ApplyPassiveEffectForLevel
(FGameplayTag SkillTag,	const FSkillNodeInfo& NodeInfo,	UAbilitySystemComponent* ASC,int32 NewLevel)
{	
	if (!NodeInfo.PassiveEffectClass) return;

	//移除上一级已应用的 Infinite GE
	if (FActiveGameplayEffectHandle* OldHandle = ActivePassiveEffectHandles.Find(SkillTag))
	{
		if (OldHandle->IsValid())
		{
			ASC->RemoveActiveGameplayEffect(*OldHandle);
		}
		ActivePassiveEffectHandles.Remove(SkillTag);
	}

	//应用新的GE
	FGameplayEffectContextHandle Context = ASC->MakeEffectContext();
	Context.AddSourceObject(this);

	const UGameplayEffect* EffectInstance =
	NodeInfo.PassiveEffectClass->GetDefaultObject<UGameplayEffect>();

	FActiveGameplayEffectHandle NewHandle =
		ASC->ApplyGameplayEffectToSelf(EffectInstance, NewLevel, Context);

	if (NewHandle.IsValid())
	{
		ActivePassiveEffectHandles.Add(SkillTag, NewHandle);
	}
}

void USkillTreeComponent::ApplyInstantEffect(const FSkillNodeInfo& NodeInfo,UAbilitySystemComponent* ASC)
{
	if (!NodeInfo.InstantEffectClass) return;
	
	const UGameplayEffect* InstantEffect =
	NodeInfo.InstantEffectClass->GetDefaultObject<UGameplayEffect>();
	
	ASC->ApplyGameplayEffectToSelf(InstantEffect,1,ASC->MakeEffectContext());
}

bool USkillTreeComponent::ResetAllSkills()
{
    AActor* Owner = GetOwner();
    if (!Owner) return false;

    UAbilitySystemComponent* ASC = Owner->FindComponentByClass<UAbilitySystemComponent>();
    if (!ASC || !ASC->IsOwnerActorAuthoritative()) return false;

    if (!CurrentTreeData) return false;

    bool bAnyReset = false;
    int32 TotalRefundPoints = 0;

    // 移除所有已应用的被动GE，属性恢复到基础值
    for (auto It = ActivePassiveEffectHandles.CreateIterator(); It; ++It)
    {
        if (It.Value().IsValid())
        {
            ASC->RemoveActiveGameplayEffect(It.Value());
        }
        It.RemoveCurrent();
    }

    //遍历技能树节点，清理 GA 并计算退还点数
    for (const FSkillNodeInfo& NodeInfo : CurrentTreeData->SkillNodes)
    {
        if (!NodeInfo.AbilityClass) continue;

        FGameplayAbilitySpec* Spec = ASC->FindAbilitySpecFromClass(NodeInfo.AbilityClass);
        if (!Spec) continue;

        bAnyReset = true;

        const int32 CurrentLevel = Spec->Level;

        // 按 TryUpgradeSkill 的扣费规则累计：
        // 解锁 1 级：UpgradeCosts[0]
        // 1 升 2：CostIndex = 0 -> UpgradeCosts[0]
        // 2 升 3：CostIndex = 1 -> UpgradeCosts[1]
        if (CurrentLevel > 0 && NodeInfo.UpgradeCosts.IsValidIndex(0))
        {
            TotalRefundPoints += NodeInfo.UpgradeCosts[0];
        }

        for (int32 Level = 1; Level < CurrentLevel; ++Level)
        {
            int32 CostIndex = Level - 1;
            if (NodeInfo.UpgradeCosts.IsValidIndex(CostIndex))
            {
                TotalRefundPoints += NodeInfo.UpgradeCosts[CostIndex];
            }
        }

        // 撤销技能
        ASC->ClearAbility(Spec->Handle);

        // 通知 UI 该节点等级归零
        OnSkillUpgraded.Broadcast(NodeInfo.SkillTag, 0);
    }

    //退还技能点
    if (TotalRefundPoints > 0 && CostSkillPointEffectClass)
    {
        FGameplayEffectSpecHandle RefundSpec = ASC->MakeOutgoingSpec(
            CostSkillPointEffectClass, 1, ASC->MakeEffectContext());

        if (RefundSpec.IsValid())
        {
            RefundSpec.Data->SetSetByCallerMagnitude(
                FGameplayTag::RequestGameplayTag("Data.Cost"),
                TotalRefundPoints);

            ASC->ApplyGameplayEffectSpecToSelf(*RefundSpec.Data.Get());
        }
    }

    // 4. 广播重置和技能点变化
    OnSkillTreeReset.Broadcast();
    OnSkillPointsChanged.Broadcast(GetCurrentSkillPoints());

    return bAnyReset;
}