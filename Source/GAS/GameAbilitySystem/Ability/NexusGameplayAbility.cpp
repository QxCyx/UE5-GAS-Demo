// Fill out your copyright notice in the Description page of Project Settings.


#include "NexusGameplayAbility.h"

UNexusGameplayAbility::UNexusGameplayAbility()
{
	ActivationOwnedTags.AddTag(FGameplayTag::RequestGameplayTag(FName("GamePlayAbility.Active")));
}

bool UNexusGameplayAbility::HasPC() const
{
	if (const AActor* actor = GetAvatarActorFromActorInfo()	)
	{
		if (const APawn* player = Cast<APawn>(actor))
		{
			if (const AController* controller = player->GetController())
			{
				if (controller->IsPlayerController())
				{
					return true;
				}
			}
		}			
	}
	return false;	
}
