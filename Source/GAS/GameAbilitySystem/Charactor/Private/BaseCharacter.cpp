// Fill out your copyright notice in the Description page of Project Settings.


// #include "BaseCharacter.h"
#include "GameAbilitySystem/Charactor/Public/BaseCharacter.h"
#include "GameAbilitySystem/Ability/NexusGameplayAbility.h"
#include "AbilitySystemBlueprintLibrary.h"
#include "AbilitySystemComponent.h"
#include "Abilities/GameplayAbility.h"
#include "GameplayAbilitySpec.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "Components/CapsuleComponent.h"
#include "GameAbilitySystem/Component/NexusAbilitySystemComponent.h"
#include "GameAbilitySystem/AttributeSet/BasicAttributeSet.h"
#include "GameAbilitySystem/AttributeSet/CombatAttributeSet.h"
#include "GameFramework/CharacterMovementComponent.h"

// Sets default values
ABaseCharacter::ABaseCharacter()
{
 	// Set this character to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;

	//Add the Ability System Component
	AbilitySystemComponent = CreateDefaultSubobject<UNexusAbilitySystemComponent>(TEXT("AbilitySystemComponent"));
	AbilitySystemComponent->SetIsReplicated(true);
	AbilitySystemComponent->SetReplicationMode(AscReplicationMode);
	
	// Set size for collision capsule
	GetCapsuleComponent()->InitCapsuleSize(35.0f, 90.0f);

	// Don't rotate when the controller rotates. Let that just affect the camera.
	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = false;
	bUseControllerRotationRoll = false;

	// Configure character movement
	GetCharacterMovement()->bOrientRotationToMovement = true;
	GetCharacterMovement()->RotationRate = FRotator(0.0f, 300.0f, 0.0f);
	bUseControllerRotationYaw=false;
	
	GetCharacterMovement()->JumpZVelocity = 500.f;
	GetCharacterMovement()->AirControl = 0.35f;
	GetCharacterMovement()->MaxWalkSpeed = 500.f;
	GetCharacterMovement()->MinAnalogWalkSpeed = 20.f;
	GetCharacterMovement()->BrakingDecelerationWalking = 2000.f;
	GetCharacterMovement()->BrakingDecelerationFalling = 1500.f;
	
	//Add the Attribute Sets
	BaseAttributeSet = CreateDefaultSubobject<UBasicAttributeSet>(TEXT("BaseAttributeSet"));
	CombatAttributeSet = CreateDefaultSubobject<UCombatAttributeSet>(TEXT("CombatAttributeSet"));
	
	AbilitySystemComponent->RegisterGameplayTagEvent(FGameplayTag::RequestGameplayTag(("State.Dead")))
	.AddUObject(this, &ABaseCharacter::OnDeadTagChanged);
}

// Called when the game starts or when spawned
void ABaseCharacter::BeginPlay()
{
	//Super::BeginPlay();
	Super::BeginPlay();
	// if (APlayerController* PC = Cast<APlayerController>(Controller))
	// {
	// 	FInputModeGameOnly InputMode;
	// 	PC->SetInputMode(InputMode);
	// 	PC->bShowMouseCursor = false;
	// }
	if (APlayerController* PC = Cast<APlayerController>(Controller))
	{
		if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PC->GetLocalPlayer()))
		{
			Subsystem->AddMappingContext(DefaultMappingContext, 0);
			UE_LOG(LogTemp, Warning, TEXT("IMC Registered!"));
		}
		PC->bShowMouseCursor = false;
		FInputModeGameOnly InputMode;
		PC->SetInputMode(InputMode);
	}
	
}

void ABaseCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	if (UEnhancedInputComponent* EnhancedInput = Cast<UEnhancedInputComponent>(PlayerInputComponent))
	{
		EnhancedInput->BindAction(MoveAction, ETriggerEvent::Triggered, this, &ABaseCharacter::Move);
		EnhancedInput->BindAction(LookAction, ETriggerEvent::Triggered, this, &ABaseCharacter::Look);
		EnhancedInput->BindAction(JumpAction, ETriggerEvent::Started, this, &ABaseCharacter::StartJump);
		EnhancedInput->BindAction(JumpAction, ETriggerEvent::Completed, this, &ABaseCharacter::StopJump);
	}
}

TArray<FGameplayAbilitySpecHandle> ABaseCharacter::GrantAbilities(
	const TArray<TSubclassOf<UGameplayAbility>>&AbilitiesToGrant)
{
	if (!AbilitySystemComponent || !HasAuthority())
	{
		return TArray<FGameplayAbilitySpecHandle>();
	}
	
	TArray<FGameplayAbilitySpecHandle> AbilityHandles;
	
	for (TSubclassOf<UGameplayAbility> Ability : AbilitiesToGrant)
	{
		int32 InputID = -1;	
		bool bShouldAutoActivate = false;		
		
		if (const UNexusGameplayAbility* DefaultAbility = GetDefault<UNexusGameplayAbility>(Ability))
		{	
			InputID = static_cast<int32>(DefaultAbility->InputID);			
			bShouldAutoActivate = DefaultAbility->bShouldAutoActivate;
		}		
			
		FGameplayAbilitySpecHandle SpecHandle = AbilitySystemComponent->GiveAbility
		(FGameplayAbilitySpec(	Ability,1,InputID,this));
		
		AbilityHandles.Add(SpecHandle);
		
		if (bShouldAutoActivate)
		{
			AbilitySystemComponent->TryActivateAbility(SpecHandle);
		}		
	}
	
	SendAbilitiesChangeEvent();
	return AbilityHandles;
}

void ABaseCharacter::RemoveAbility(TArray<FGameplayAbilitySpecHandle> AbilitiesToRemove)
{
	if (!AbilitySystemComponent || !HasAuthority())
	{
		return;
	}
	for (FGameplayAbilitySpecHandle AbilityHandle : AbilitiesToRemove)
	{
		AbilitySystemComponent->ClearAbility(AbilityHandle);
	}
	SendAbilitiesChangeEvent();
}

void ABaseCharacter::SendAbilitiesChangeEvent()
{	
	if (!AbilitySystemComponent)
	{
		return;
	}
	FGameplayEventData	EventData;
	EventData.EventTag = FGameplayTag::RequestGameplayTag(FName("Event.Ability.Changed"));
	EventData.Instigator = this;
	EventData.Target = this;
	
	UE_LOG(LogTemp, Warning, TEXT("SendGameplayEvent called"));
	UAbilitySystemBlueprintLibrary::SendGameplayEventToActor(this, EventData.EventTag, EventData);
}

void ABaseCharacter::ServerSendGameplayEventToSelf_Implementation(FGameplayEventData EventData)
{
	UAbilitySystemBlueprintLibrary::SendGameplayEventToActor(this, EventData.EventTag, EventData);
}


void ABaseCharacter::Move(const FInputActionValue& Value)
{ 
	FVector2D MovementVector = Value.Get<FVector2D>();
	if (Controller != nullptr)
	{
		const FRotator YawRotation(0, Controller->GetControlRotation().Yaw, 0);
		const FVector ForwardDirection = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::X);
		const FVector RightDirection = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::Y);
		AddMovementInput(ForwardDirection, MovementVector.Y);
		AddMovementInput(RightDirection, MovementVector.X);
	}
}

void ABaseCharacter::Look(const FInputActionValue& Value)
{
	UE_LOG(LogTemp, Warning, TEXT("Look called"));
	FVector2D LookAxisVector = Value.Get<FVector2D>();
	if (Controller != nullptr)
	{
		AddControllerYawInput(LookAxisVector.X);
		AddControllerPitchInput(LookAxisVector.Y);
	}
}

void ABaseCharacter::StartJump(const FInputActionValue& Value)
{
	Jump();
}

void ABaseCharacter::StopJump(const FInputActionValue& Value)
{
	StopJumping();
}

// Called every frame
void ABaseCharacter::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

}

// Called to bind functionality to input
// void ABaseCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
// {
// 	Super::SetupPlayerInputComponent(PlayerInputComponent);
//
// }

class UAbilitySystemComponent* ABaseCharacter::GetAbilitySystemComponent() const
{
	return AbilitySystemComponent;
}

void ABaseCharacter::PossessedBy(AController*NewController)
{
	Super::PossessedBy(NewController);
	if (AbilitySystemComponent)
	{
		AbilitySystemComponent->InitAbilityActorInfo(this,this);
		GrantAbilities(DefaultAbilities);
	}
}

void ABaseCharacter::OnRep_PlayerState()
{
	Super::OnRep_PlayerState();
	if (AbilitySystemComponent)
	{
		AbilitySystemComponent->InitAbilityActorInfo(this,this);
	}
}

void ABaseCharacter::OnDeadTagChanged(const FGameplayTag CallbackTag, int32 NewCount)
{
	if (NewCount > 0)
	{
		HandleDead();
	}
}

void ABaseCharacter::HandleDead_Implementation()
{
	// Handle character death logic here
	// For example, play death animation, disable input, etc.
	UE_LOG(LogTemp, Warning, TEXT("Character is dead!"));
	GetMesh()->SetSimulatePhysics(true);
	GetMesh()->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	GetCharacterMovement()->DisableMovement();
	
	FVector Impulse = GetActorForwardVector() * -20000.0f ;
	Impulse.Z = 15000.0f; // Add some upward force
	
	GetMesh()->AddImpulseAtLocation(Impulse, GetActorLocation());
		
}
