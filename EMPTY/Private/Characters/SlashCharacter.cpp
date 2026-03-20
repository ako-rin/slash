// Fill out your copyright notice in the Description page of Project Settings.


#include "Characters/SlashCharacter.h"
#include "GameFramework/SpringArmComponent.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Components/AttributeComponent.h"
#include "Items/Item.h"
#include "Items/Weapons/Weapon.h"
#include "Animation/AnimMontage.h"
#include "Components/CapsuleComponent.h"
#include "HUD/SlashHUD.h"
#include "HUD/SlashOverlay.h"
#include "Items/Soul.h"
#include "Items/Treasure.h"

// Sets default values
ASlashCharacter::ASlashCharacter()
{
	PrimaryActorTick.bCanEverTick = true;

	// 关闭角色随相机方向转动，应该是角色随移动方向转动
	// 而移动方向又由相机方向控制
	// 相机本身不会存储 XYZ 向量但是存储了旋转欧拉角
	// 通过计算欧拉角来获得相机的前向向量(X 向量)
	bUseControllerRotationYaw = false;
	bUseControllerRotationPitch = false;
	bUseControllerRotationRoll = false;

	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("ArmSpring"));
	CameraBoom->SetupAttachment(GetRootComponent());
	ViewCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("ViewCamera"));
	ViewCamera->SetupAttachment(CameraBoom);

	// 角色朝向由移动方向控制
	GetCharacterMovement()->bOrientRotationToMovement = true;
	GetCharacterMovement()->RotationRate = FRotator(0.f, 660.f, 0.f);

	GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::Type::QueryAndPhysics);
	GetCapsuleComponent()->SetCollisionObjectType(ECC_Player);
	GetCapsuleComponent()->SetCollisionResponseToAllChannels(ECR_Block);
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Visibility, ECR_Ignore);
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Vehicle, ECR_Ignore);
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Destructible, ECR_Overlap);
	GetCapsuleComponent()->SetGenerateOverlapEvents(true);

	GetMesh()->SetCollisionEnabled(ECollisionEnabled::Type::QueryOnly);
	GetMesh()->SetCollisionObjectType(ECC_Player);
	GetMesh()->SetCollisionResponseToAllChannels(ECR_Block);
	GetMesh()->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
	GetMesh()->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
	GetMesh()->SetCollisionResponseToChannel(ECC_Vehicle, ECR_Ignore);
	GetMesh()->SetCollisionResponseToChannel(ECC_Enemy, ECR_Ignore);
	GetMesh()->SetCollisionResponseToChannel(ECC_Player, ECR_Ignore);
	GetMesh()->SetGenerateOverlapEvents(true);
}

void ASlashCharacter::InitializeSlashOverlay()
{
	if (APlayerController* PlayerController = Cast<APlayerController>(GetController()))
	{
		if (ASlashHUD* SlashHUD = Cast<ASlashHUD>(PlayerController->GetHUD()))
		{
			SlashOverlay = SlashHUD->GetSlashOverlay();
			if (SlashOverlay && Attribute)
			{
				SlashOverlay->SetHealthBarPercent(Attribute->GetHealthPercent());
				SlashOverlay->SetStaminaBarPercent(1.f);
				SlashOverlay->SetGold(0);
				SlashOverlay->SetSouls(0);
			}
		}
	}
}

void ASlashCharacter::BeginPlay()
{
	Super::BeginPlay();

	Tags.Add(FName("SlashCharacter"));

	AttackObjectType.Add(UEngineTypes::ConvertToObjectType(ECC_Enemy));
	AttackObjectType.Add(UEngineTypes::ConvertToObjectType(ECC_WorldDynamic));
	AttackObjectType.Add(UEngineTypes::ConvertToObjectType(ECC_WorldStatic));
	AttackObjectType.Add(UEngineTypes::ConvertToObjectType(ECC_Destructible));

	InitializeSlashOverlay();
}

void ASlashCharacter::MoveForward(float Value)
{
	if (Controller && !(Value == 0) && ActionState == EActionState::EAS_Unoccupied)
	{
		// 获取欧拉角
		const FRotator ControlRotation = GetControlRotation();
		// 将俯仰角和翻滚角设置为0，仅保留航向角
		// 这样来保证获取到的单位前向向量是在x-y平面内
		const FRotator YawRotation(0.f, ControlRotation.Yaw, 0.f);
		// UE5 规定 x-前， y-右， z-上
		const FVector Direction = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::Type::X);

		AddMovementInput(Direction, Value);
	}
}

void ASlashCharacter::MoveRight(float Value)
{
	if (Controller && !(Value == 0) && ActionState == EActionState::EAS_Unoccupied)
	{
		const FRotator ControlRotation = GetControlRotation();
		const FRotator YawRotation(0.f, ControlRotation.Yaw, 0.f);
		const FVector Direction = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::Type::Y);

		AddMovementInput(Direction, Value);
	}
}

void ASlashCharacter::Jump()
{
	
	if (ActionState == EActionState::EAS_Unoccupied && (Attribute && Attribute->IsEnoughStamina(Attribute->GetJumpCost())))
	{
		bEnableRecoverStamina = false;
		GetWorldTimerManager().SetTimer(RecoverStaminaTimer, this, &ASlashCharacter::SetRecoverStamina, RecoveryTime);
		if (Attribute && SlashOverlay)
		{
			Attribute->UseStamina(Attribute->GetJumpCost());
			SlashOverlay->SetStaminaBarPercent(Attribute->GetStaminaPercent());
		}
		Super::Jump();
	}
	
}

void ASlashCharacter::EKeyPressed()
{
	if (AWeapon* OverlappingWeapon = Cast<AWeapon>(OverlappingItem))
	{
		OverlappingWeapon->Equip(GetMesh(), FName("RightHandSocket"), this, this);

		CharacterState = ECharacterState::ECS_EquippedOneHandedWeapon;
		// 捡完东西需要立刻把重叠的物品缓存进行重置
		OverlappingItem = nullptr;
		EquippedWeapon = OverlappingWeapon;

		// 捡起（装备）武器时禁用 Sphere 碰撞检测
		EquippedWeapon->DisableSphereCollision();
		EquippedWeapon->DisableNiagara();
	}
	else
	{
		if (CanDisarm())
		{
			PlayEquipMontage(FName("Unequip"));
			CharacterState = ECharacterState::ECS_Unequipped;
			// 正在装备或者卸掉装备都不应该被打断
			// 只有动作状态处于 Unoccupied 时才能进行下一个动作
			ActionState = EActionState::EAS_EquippingWeapon;
		}
		else if (CanArm())
		{
			PlayEquipMontage(FName("Equip"));
			CharacterState = ECharacterState::ECS_EquippedOneHandedWeapon;
			ActionState = EActionState::EAS_EquippingWeapon;
		}
	}
}

void ASlashCharacter::Attack()
{
	if (CanAttack() && (Attribute && Attribute->IsEnoughStamina(Attribute->GetAttackCost())))
	{
		bEnableRecoverStamina = false;
		GetWorldTimerManager().SetTimer(RecoverStaminaTimer, this, &ASlashCharacter::SetRecoverStamina, RecoveryTime);
		if (Attribute && SlashOverlay)
		{
			Attribute->UseStamina(Attribute->GetAttackCost());
			SlashOverlay->SetStaminaBarPercent(Attribute->GetStaminaPercent());
		}
		
		PlayAttackMontage(FName("Attack1"));
		ActionState = EActionState::EAS_Attacking;
	}
}

void ASlashCharacter::AttackHeavily()
{
	if (CanAttack() && (Attribute && Attribute->IsEnoughStamina(Attribute->GetAttackCost())))
	{
		bEnableRecoverStamina = false;
		GetWorldTimerManager().SetTimer(RecoverStaminaTimer, this, &ASlashCharacter::SetRecoverStamina, RecoveryTime);
		if (Attribute && SlashOverlay)
		{
			Attribute->UseStamina(Attribute->GetAttackCost());
			SlashOverlay->SetStaminaBarPercent(Attribute->GetStaminaPercent());
		}
		
		PlayAttackMontage(FName("Attack2"));
		ActionState = EActionState::EAS_Attacking;
	}
}

FName ASlashCharacter::GetDodgeSectionName()
{
	FName SectionName = FName("DodgeBackward");
	if (APlayerController* PlayerController = Cast<APlayerController>(GetController()))
	{
		const bool bW = PlayerController->IsInputKeyDown(EKeys::W);
		const bool bS = PlayerController->IsInputKeyDown(EKeys::S);
		const bool bA = PlayerController->IsInputKeyDown(EKeys::A);
		const bool bD = PlayerController->IsInputKeyDown(EKeys::D);

		const float Forward = (bW ? 1.f : 0.f) + (bS ? -1.f : 0.f);
		const float Right = (bD ? 1.f : 0.f) + (bA ? -1.f : 0.f);


		// UE5 规定 x-前， y-右， z-上

		if (FMath::IsNearlyZero(Forward) && FMath::IsNearlyZero(Right))
		{
			return SectionName;
		}

		const FRotator ControlRotation = GetControlRotation();
		const FRotator YawRotation(0.f, ControlRotation.Yaw, 0.f);
		const FVector ForwardDirectrion = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::Type::X);
		const FVector RightDirectrion = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::Type::Y);

		const FVector ActorForward = GetActorForwardVector();

		FVector WorldDirection = ForwardDirectrion * Forward + RightDirectrion * Right;
		WorldDirection.Z = 0.f;
		WorldDirection = WorldDirection.GetSafeNormal();

		const double Theta = GetForwardToVectorsAngle(ActorForward, WorldDirection);

		if (Theta < 45 && Theta >= -45)
		{
			SectionName = FName("DodgeForward");
		}
		else if (Theta < -45 && Theta >= -135)
		{
			SectionName = FName("DOdgeLeft");
		}
		else if (Theta < 135 && Theta >= 45)
		{
			SectionName = FName("DodgeRight");
		}
	}
	return SectionName;
}

void ASlashCharacter::Dodge()
{
	// TODO: 给闪避增加无敌
	
	if (!CanDodge() || (Attribute && !Attribute->IsEnoughStamina(Attribute->GetDodgeCost()))) return;
	
	bEnableRecoverStamina = false;
	// 如果已经有 Timer 了，重新设定时会自动清理掉之前的 Timer
	GetWorldTimerManager().SetTimer(RecoverStaminaTimer, this, &ASlashCharacter::SetRecoverStamina, RecoveryTime);

	ActionState = EActionState::EAS_Dodging;

	if (Attribute && SlashOverlay)
	{
		Attribute->UseStamina(Attribute->GetDodgeCost());
		SlashOverlay->SetStaminaBarPercent(Attribute->GetStaminaPercent());
	}

	PlayDodgeMontage(GetDodgeSectionName());
}

bool ASlashCharacter::CanDodge() const
{
	return ActionState == EActionState::EAS_Unoccupied;
}

void ASlashCharacter::DodgeEnd()
{
	Super::DodgeEnd();
	ActionState = EActionState::EAS_Unoccupied;
}


bool ASlashCharacter::CanAttack() const
{
	// 角色目前没有其余动作并且装备了武器
	return ActionState == EActionState::EAS_Unoccupied && CharacterState != ECharacterState::ECS_Unequipped;
}

/** 角色装备了武器并且处于未占用状态同时收回武器蒙太奇就绪 */
bool ASlashCharacter::CanDisarm() const
{
	return CharacterState != ECharacterState::ECS_Unequipped && ActionState == EActionState::EAS_Unoccupied;
}

bool ASlashCharacter::CanArm() const
{
	return CharacterState == ECharacterState::ECS_Unequipped && ActionState == EActionState::EAS_Unoccupied &&
		EquippedWeapon;
}

void ASlashCharacter::HitReactEnd()
{
	ActionState = EActionState::EAS_Unoccupied;
}

void ASlashCharacter::Dead()
{
	Super::Dead();
	if (DodgeMontage) StopAnimMontage(DodgeMontage);
	if (DeadMontageSections.Num() <= 0) return;
	const int32 MaxSectionIndex = DeadMontageSections.Num() - 1;
	const int32 Selection = FMath::RandRange(0, MaxSectionIndex);
	PlayDeadMontage(DeadMontageSections[Selection]);

	ActionState = EActionState::EAS_Dead;
}

void ASlashCharacter::AttackEnd()
{
	ActionState = EActionState::EAS_Unoccupied;
	ClearWeaponBoxIgnoreArray();
}

void ASlashCharacter::Disarm()
{
	if (EquippedWeapon)
	{
		EquippedWeapon->Equip(GetMesh(), FName("SpineSocket"), this, this);
	}
}

void ASlashCharacter::Arm()
{
	if (EquippedWeapon)
	{
		EquippedWeapon->Equip(GetMesh(), FName("RightHandSocket"), this, this);
	}
}

void ASlashCharacter::FinishEquipping()
{
	ActionState = EActionState::EAS_Unoccupied;
}

void ASlashCharacter::SetRecoverStamina()
{
	bEnableRecoverStamina = true;
}

void ASlashCharacter::GetHit_Implementation(const FVector& ImpactPoint, const AActor* Hitter)
{
	if (Attribute && !Attribute->IsAlive())
	{
		// TODO: 完成死亡逻辑
		Dead();
	}
	else if (Attribute && Attribute->IsAlive())
	{
		PlayHitReactMontage(GetDirectionalHitReactName(Hitter->GetActorLocation()));
		ActionState = EActionState::EAS_HitReaction;
		SetWeaponCollisionEnabled(ECollisionEnabled::NoCollision);
	}

	PlaHitySound(ImpactPoint);
	PlayHitParticle(ImpactPoint); // 播放受击特效
}

void ASlashCharacter::SetOverlappingItem_Implementation(class AItem* Itenm)
{
	IPickupInterface::SetOverlappingItem_Implementation(Itenm);
	OverlappingItem = Itenm;
}

void ASlashCharacter::AddSouls_Implementation(class ASoul* Soul)
{
	IPickupInterface::AddSouls_Implementation(Soul);
	if (Attribute && SlashOverlay)
	{
		Attribute->AddSouls(Soul->GetSouls());

		SlashOverlay->SetSouls(Attribute->GetSouls());
	}
}

void ASlashCharacter::AddGold_Implementation(class ATreasure* Treasure)
{
	IPickupInterface::AddGold_Implementation(Treasure);
	if (Attribute)
	{
		Attribute->AddGold(Treasure->GetGold());

		SlashOverlay->SetGold(Attribute->GetGold());
	}
}


void ASlashCharacter::Turn(float Value)
{
	AddControllerYawInput(Value);
}

void ASlashCharacter::LookUp(float Value)
{
	AddControllerPitchInput(Value);
}


void ASlashCharacter::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	if (Attribute && SlashOverlay && bEnableRecoverStamina && Attribute->IsNotFullOfStamina())
	{
		Attribute->RegenStamina(DeltaTime);
		SlashOverlay->SetStaminaBarPercent(Attribute->GetStaminaPercent());
	}
}

void ASlashCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	PlayerInputComponent->BindAxis(TEXT("MoveForward"), this, &ASlashCharacter::MoveForward);
	PlayerInputComponent->BindAxis(TEXT("MoveRight"), this, &ASlashCharacter::MoveRight);
	PlayerInputComponent->BindAxis(TEXT("Turn"), this, &ASlashCharacter::Turn);
	PlayerInputComponent->BindAxis(TEXT("LookUp"), this, &ASlashCharacter::LookUp);

	PlayerInputComponent->BindAction(TEXT("Jump"), IE_Pressed, this, &ASlashCharacter::Jump);
	PlayerInputComponent->BindAction(TEXT("Equip"), IE_Pressed, this, &ASlashCharacter::EKeyPressed);
	PlayerInputComponent->BindAction(TEXT("Attack"), IE_Pressed, this, &ASlashCharacter::Attack);
	PlayerInputComponent->BindAction(TEXT("AttackHeavily"), IE_Pressed, this, &ASlashCharacter::AttackHeavily);
	PlayerInputComponent->BindAction(TEXT("Dodge"), IE_Pressed, this, &ASlashCharacter::Dodge);
}

float ASlashCharacter::TakeDamage(float DamageAmount, struct FDamageEvent const& DamageEvent,
                                  class AController* EventInstigator, AActor* DamageCauser)
{
	HandleDamage(DamageAmount);
	if (SlashOverlay && Attribute)
	{
		SlashOverlay->SetHealthBarPercent(Attribute->GetHealthPercent());
	}
	return Super::TakeDamage(DamageAmount, DamageEvent, EventInstigator, DamageCauser);
}
