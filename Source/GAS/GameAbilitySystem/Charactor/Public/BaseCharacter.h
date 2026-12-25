// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "AbilitySystemInterface.h"
#include "AbilitySystemComponent.h"
#include "InputMappingContext.h"
#include "InputAction.h"         
#include "InputActionValue.h"
#include "GameAbilitySystem/Component/SkillTreeComponent.h"
#include "BaseCharacter.generated.h"

UCLASS()
class GAS_API ABaseCharacter : public ACharacter ,public IAbilitySystemInterface
{
	GENERATED_BODY()

public:
	// Sets default values for this character's properties
	ABaseCharacter();
	
	//Ability System Component
	UPROPERTY(VisibleAnywhere,BlueprintReadOnly,Category = "AbilitySystem")
	UAbilitySystemComponent* AbilitySystemComponent;
	
	//UPROPERTY(EditAnywhere,BlueprintReadOnly,Category = "AbilitySystem")
	//USkillTreeComponent* SkillTreeComponent;
	
	UPROPERTY(VisibleAnywhere,BlueprintReadOnly,Category = "AbilitySystem")
	class UBasicAttributeSet* BaseAttributeSet;
	
	UPROPERTY(VisibleAnywhere,BlueprintReadOnly,Category = "AbilitySystem")
	class UCombatAttributeSet* CombatAttributeSet;
protected:
	UPROPERTY(EditAnywhere,BlueprintReadWrite,Category = "AbilitySystem")
	EGameplayEffectReplicationMode AscReplicationMode=EGameplayEffectReplicationMode::Mixed;

	UPROPERTY(EditAnywhere,BlueprintReadWrite,Category = "AbilitySystem")
	TArray<TSubclassOf<UGameplayAbility>> DefaultAbilities;	
	
protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;
	
	virtual void PossessedBy(AController*NewController) override;
	virtual void OnRep_PlayerState() override;
	virtual void OnDeadTagChanged(const FGameplayTag CallbackTag, int32 NewCount) ;
	
	UFUNCTION(BlueprintNativeEvent,BlueprintCallable,Category = "Damage")
	void HandleDead();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Input")
	UInputMappingContext* DefaultMappingContext;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Input")
	UInputAction* MoveAction;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Input")
	UInputAction* LookAction;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Input")
	UInputAction* JumpAction;
	
	// ==================== 输入处理函数 ====================
	void Move(const FInputActionValue& Value);
	void Look(const FInputActionValue& Value);
	void StartJump(const FInputActionValue& Value);
	void StopJump(const FInputActionValue& Value);
	
public:	
	// Called every frame
	virtual void Tick(float DeltaTime) override;

	// Called to bind functionality to input
	virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;

	virtual class UAbilitySystemComponent* GetAbilitySystemComponent() const override;
	
	UFUNCTION(BlueprintCallable, Category = "AbilitySystem")
	TArray<FGameplayAbilitySpecHandle>GrantAbilities(const TArray<TSubclassOf<UGameplayAbility>>& AbilitiesToGrant);
	//TArray<FGameplayAbilitySpecHandle>GrantAbilities( TArray<TSubclassOf<UGameplayAbility>> AbilitiesToGrant);
	
	 UFUNCTION(BlueprintCallable, Category = "AbilitySystem")
	 void RemoveAbility(TArray<FGameplayAbilitySpecHandle> AbilitiesToRemove);
	
	 UFUNCTION(BlueprintCallable, Category = "AbilitySystem")
	 void SendAbilitiesChangeEvent();
	
	UFUNCTION(Server,Reliable,BlueprintCallable, Category = "AbilitySystem")
	void ServerSendGameplayEventToSelf(FGameplayEventData EventData);
};
