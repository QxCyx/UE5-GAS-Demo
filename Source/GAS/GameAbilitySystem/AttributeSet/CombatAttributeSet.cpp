// Fill out your copyright notice in the Description page of Project Settings.


#include "CombatAttributeSet.h"

//#include "GameplayEffectExtension.h"
#include "Net/UnrealNetwork.h"

UCombatAttributeSet::UCombatAttributeSet()
{
	Strength=0.0f;
	MaxStrength=100.0f;
	Armour=0.0f;
	MaxArmour=50.0f;
}

void UCombatAttributeSet::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME_CONDITION_NOTIFY(UCombatAttributeSet, Strength,	COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UCombatAttributeSet, MaxStrength, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UCombatAttributeSet, Armour, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UCombatAttributeSet, MaxArmour, COND_None, REPNOTIFY_Always);
}

void UCombatAttributeSet::PreAttributeChange(const FGameplayAttribute& Attribute, float& NewValue)
{
	Super::PreAttributeChange(Attribute, NewValue);
	
	if (Attribute == GetStrengthAttribute())
	{
		// Handle strength change
		NewValue=FMath::Clamp(NewValue, 0.0f, GetMaxStrength());		
	}
	else if (Attribute == GetArmourAttribute())
	{
		// Handle armour change
		NewValue=FMath::Clamp(NewValue, 0.0f, GetMaxArmour());
	}else if (Attribute == GetMaxStrengthAttribute())
	{
		// Handle max strength change
		NewValue=FMath::Clamp(NewValue, 0.0f, GetMaxArmour());
	}else if (Attribute == GetMaxArmourAttribute())
	{
		// Handle max armour change
		NewValue=FMath::Clamp(NewValue, 0.0f, GetMaxArmour());
	}
}
	

