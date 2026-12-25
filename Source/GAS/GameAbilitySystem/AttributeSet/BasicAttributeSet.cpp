// Fill out your copyright notice in the Description page of Project Settings.


#include "BasicAttributeSet.h"

#include "GameplayEffectExtension.h"
#include "Net/UnrealNetwork.h"

UBasicAttributeSet::UBasicAttributeSet()
{
	Health=100.0f;
	MaxHealth=100.0f;
	Stamina=100.0f;
	MaxStamina=100.0f;
	Shield=0.0f;
	MaxShield=100.0f;
	SkillPoints=10.0f;
}

void UBasicAttributeSet::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME_CONDITION_NOTIFY(UBasicAttributeSet, Health,	COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UBasicAttributeSet, MaxHealth, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UBasicAttributeSet, Stamina, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UBasicAttributeSet, MaxStamina, COND_None, REPNOTIFY_Always);
}

void UBasicAttributeSet::PreAttributeChange(const FGameplayAttribute& Attribute, float& NewValue)
{
	Super::PreAttributeChange(Attribute, NewValue);
	if (Attribute == GetHealthAttribute())
	{
		NewValue = FMath::Clamp(NewValue, 0.0f, GetMaxHealth());
	}
	else if (Attribute == GetStaminaAttribute())
	{
		NewValue = FMath::Clamp(NewValue, 0.0f, GetMaxStamina());
	}
	else if (Attribute == GetShieldAttribute())
	{
		NewValue = FMath::Clamp(NewValue, 0.0f, GetMaxShield());
	}
}

void UBasicAttributeSet::PostGameplayEffectExecute(const FGameplayEffectModCallbackData& Data)
{
	Super::PostGameplayEffectExecute(Data);
	
	if (Data.EvaluatedData.Attribute == GetDamageAttribute())
	{
		float TotalDamage = GetDamage();
		
		FGameplayCueParameters CueParams;
		CueParams.RawMagnitude = TotalDamage;
		
		AActor* TargetActor = Data.Target.GetAvatarActor();
		if (!TargetActor)
		{
			TargetActor = Data.Target.GetOwnerActor();
		}
		
		if (TargetActor)
		{
			const FVector2D Rand2D = FMath::RandPointInCircle(50.f);
			const float RandZ = FMath::FRandRange(-60.f, -20.f);

			CueParams.Location = TargetActor->GetActorLocation() + FVector(Rand2D.X, Rand2D.Y, RandZ);
		}
		else
		{
			CueParams.Location = FVector::ZeroVector;
		}
	
		if (TotalDamage > 0.f)
		{
			Data.Target.ExecuteGameplayCue(
				FGameplayTag::RequestGameplayTag("GameplayCue.Damage.Cues"),
				CueParams);
		}
	
		SetDamage(0.0f);
		
		float CurrentShield = GetShield();
		if (TotalDamage > 0.0f)
		{
			if (CurrentShield > 0.0f)
			{
			// SetShield(CurrentShield-TotalDamage);
			// float RemainDamage = TotalDamage - CurrentShield;
			// 	if (RemainDamage > 0.0f)
			// 	{
			// 		SetHealth(GetHealth() - RemainDamage);
			// 	}	
				
				//float CurrentShield = GetShield();            
				// 处理护盾吸收
				if (CurrentShield > 0.0f)
				{
					// 护盾不能小于0
					float NewShield = FMath::Max(0.0f, CurrentShield - TotalDamage);
					SetShield(NewShield);
                
					// 计算穿透护盾的剩余伤害
					TotalDamage = FMath::Max(0.0f, TotalDamage - CurrentShield);
				}
				// 如果还有剩余伤害，或者没护盾，扣除血量
				if (TotalDamage > 0.0f)
				{
					float NewHealth = GetHealth() - TotalDamage;				
					SetHealth(NewHealth);
                					
					//TriggerHitReaction(Data);
				}
			}
			else 
			{
				SetHealth(GetHealth() - TotalDamage);
			}				
		}
		
		if (Data.EffectSpec.Def->GetAssetTags().HasTag(FGameplayTag::RequestGameplayTag(FName("Effects.HitReaction"))))
		{					
			FGameplayTagContainer HitReactionTagContainer;
			HitReactionTagContainer.AddTag(FGameplayTag::RequestGameplayTag(FName("GamePlayAbility.HitReaction")));
			GetOwningAbilitySystemComponent()->TryActivateAbilitiesByTag(HitReactionTagContainer);	
			//GetOwningAbilitySystemComponent()->TryActivateAbilitiesByTag(FName("GamePlayAbility.HitReaction"));
		}	
		
	}	
	
	if (Data.EvaluatedData.Attribute == GetHealthAttribute())
	{		
		SetHealth(GetHealth());
			
	}	
	else if (Data.EvaluatedData.Attribute == GetStaminaAttribute())
	{
		SetStamina(GetStamina());
	}
	else if (Data.EvaluatedData.Attribute == GetSkillPointsAttribute())
	{
		SetSkillPoints(GetSkillPoints());
	}
}

void UBasicAttributeSet::PostAttributeChange(const FGameplayAttribute& Attribute, float OldValue, float NewValue)
{
	Super::PostAttributeChange(Attribute, OldValue, NewValue);
	//if (Attribute == GetHealthAttribute()&&NewValue<=0.0f)
	if (Attribute == GetHealthAttribute())
	{
		//UE_LOG(LogTemp, Error, TEXT("Health changed! O""ld: %f, New: %f"), OldValue, NewValue);
		if (NewValue <= 0.0f)
		{
			//UE_LOG(LogTemp, Error, TEXT("Health dropped to 0, triggering Death!"));
			// Handle death logic here
			GetOwningAbilitySystemComponent()->TryActivateAbilitiesByTag(FGameplayTagContainer(FGameplayTag::RequestGameplayTag(FName("GamePlayAbility.Death"))));
	
		}
	}
}

