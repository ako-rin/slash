// Fill out your copyright notice in the Description page of Project Settings.

#include "Characters/BaseCharacter.h"
#include "Components/BoxComponent.h"
#include "Items/Weapons/Weapon.h"
#include "Kismet/GameplayStatics.h"
#include "Components/AttributeComponent.h"
#include "Components/CapsuleComponent.h"
#include "Items/Soul.h"

ABaseCharacter::ABaseCharacter()
{
	PrimaryActorTick.bCanEverTick = true;

	Attribute = CreateDefaultSubobject<UAttributeComponent>(TEXT("Attribute"));
}

void ABaseCharacter::BeginPlay()
{
	Super::BeginPlay();
}

void ABaseCharacter::Attack()
{
	if (CombatTarget && CombatTarget->ActorHasTag(FName("Dead")))
	{
		CombatTarget = nullptr;
	}
}

void ABaseCharacter::Dead()
{
	static const FName DeadTag(TEXT("Dead"));
	if (Tags.Contains(DeadTag)) return;
	Tags.Add(DeadTag);
	
	GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	GetMesh()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	SetWeaponCollisionEnabled(ECollisionEnabled::NoCollision);
	
	UWorld* World = GetWorld();

	FTransform Transform = GetActorTransform();
	if (World && Attribute)
	{
		// ASoul* Soul = World->SpawnActor<ASoul>(SoulClass, GetActorLocation(), GetActorRotation());

		ASoul* Soul = World->SpawnActorDeferred<ASoul>(
			SoulClass,
			Transform,
			this,
			GetInstigator(),
			ESpawnActorCollisionHandlingMethod::AlwaysSpawn
		);
		
		if (Soul)
		{
			Soul->SetSouls(Attribute->GetSouls());
			UGameplayStatics::FinishSpawningActor(Soul, Transform);
		}
		else
		{
			UE_LOG(LogTemp, Warning, TEXT("Can't Get Soul Instance!"));
		}
		
	}
}



void ABaseCharacter::PlayAttackMontage(const FName& SectionName)
{
	UAnimInstance* AnimInstance = GetMesh()->GetAnimInstance();
	if (AnimInstance && AttackMontage)
	{
		AnimInstance->Montage_Play(AttackMontage);
		AnimInstance->Montage_JumpToSection(SectionName, AttackMontage);
	}
}

void ABaseCharacter::PlayEquipMontage(const FName& SectionName)
{
	UAnimInstance* AnimInstance = GetMesh()->GetAnimInstance();
	if (AnimInstance && EquipMontage)
	{
		AnimInstance->Montage_Play(EquipMontage);
		AnimInstance->Montage_JumpToSection(SectionName, EquipMontage);
	}
}

void ABaseCharacter::PlayHitReactMontage(const FName& SectionName)
{
	UAnimInstance* AnimInstance = GetMesh()->GetAnimInstance();
	if (AnimInstance && HitReactMontage)
	{
		AnimInstance->Montage_Play(HitReactMontage);
		AnimInstance->Montage_JumpToSection(SectionName, HitReactMontage);
	}
}

void ABaseCharacter::PlayDeadMontage(const FName& SectionName)
{
	UAnimInstance* AnimInstance = GetMesh()->GetAnimInstance();
	if (AnimInstance && DeadMontage)
	{
		AnimInstance->Montage_Play(DeadMontage);
		AnimInstance->Montage_JumpToSection(SectionName, DeadMontage);
	}
}

void ABaseCharacter::PlayDodgeMontage(const FName& SectionName)
{
	UAnimInstance* AnimInstance = GetMesh()->GetAnimInstance();
	if (AnimInstance && DodgeMontage)
	{
		AnimInstance->Montage_Play(DodgeMontage);
		AnimInstance->Montage_JumpToSection(SectionName, DodgeMontage);
	}
}

void ABaseCharacter::PlayMontage(UAnimMontage* Montage, const FName& SectionName)
{
	UAnimInstance* AnimInstance = GetMesh()->GetAnimInstance();
	if (AnimInstance && Montage)
	{
		AnimInstance->Montage_Play(Montage);
		AnimInstance->Montage_JumpToSection(SectionName, Montage);
	}
}

// 移动到敌人位置，但不直接移动到敌人位置否则可能会让剑碰不到碰撞箱
FVector ABaseCharacter::GetTranslationWarpTarget(const AActor* Target)
{
	if (Target)
	{
		const FVector CombatTargetLocation = Target->GetActorLocation();
		const FVector Location = GetActorLocation();

		FVector TargetToMe = (Location - CombatTargetLocation).GetSafeNormal();
		TargetToMe *= WarpTargetDistance;

		// 返回需要移动到离攻击者距离前 WarpTargetDistance 处的距离
		return CombatTargetLocation + TargetToMe;;
	}
	else
	{
		UE_LOG(LogTemp, Warning, TEXT("Can't Get Target Actor!"));
		return FVector();
	}
}

// 转向目标位置
FVector ABaseCharacter::GetRotationWarpTarget(const AActor* Target)
{
	if (Target)
	{
		return Target->GetActorLocation();
	}
	else
	{
		UE_LOG(LogTemp, Warning, TEXT("Can't Get Target Actor!"));
		return FVector();
	}
}

void ABaseCharacter::ClearWeaponBoxIgnoreArray()
{
	if (EquippedWeapon) EquippedWeapon->IgnoreActor.Empty();
}


void ABaseCharacter::PlaHitySound(const FVector& ImpactPoint) const
{
	if (HitSound)
	{
		UGameplayStatics::PlaySoundAtLocation(
			this,
			HitSound,
			ImpactPoint
		);
	}
}

void ABaseCharacter::PlayHitParticle(const FVector& ImpactPoint) const
{
	if (HitParticle)
	{
		UGameplayStatics::SpawnEmitterAtLocation(
			this,
			HitParticle,
			ImpactPoint
		);
	}
}

FName ABaseCharacter::GetDirectionalHitReactName(const FVector& ImpactPoint)
{

	const FVector Forward = GetActorForwardVector();
	const FVector ToHit = (ImpactPoint - GetActorLocation()).GetSafeNormal2D();
	const double Theta = GetForwardToVectorsAngle(Forward, ToHit);
	// if (GEngine)
	// {
	// 	GEngine->AddOnScreenDebugMessage(1, 6.f, FColor::Green, FString::Printf(TEXT("%f"), Theta));
	// }


	// // DEBUG:
	// DRAW_SPHERE(ImpactPoint);
	//
	// // Forward 获取到的是单位向量，需要加上自身位置才是，Actor 自己正在处于位置的单位方向向量
	// UKismetSystemLibrary::DrawDebugArrow(this, GetActorLocation(), GetActorLocation() + Forward * 20, 15.f,
	//                                      FLinearColor::Green, 15.f, 2.f);
	// UKismetSystemLibrary::DrawDebugArrow(this, GetActorLocation(), GetActorLocation() + ToHit * 20, 15.f,
	//                                      FLinearColor::Red, 15.f, 2.f);
	// UKismetSystemLibrary::DrawDebugArrow(this, GetActorLocation(), GetActorLocation() + CrossProduct * 20, 15.f,
	//                                      FLinearColor::Blue, 15.f, 2.f);

	FName SectionName("FromBack");
	if (Theta < 45 && Theta >= -45)
	{
		SectionName = FName("FromFront");
	}
	else if (Theta < -45 && Theta >= -135)
	{
		SectionName = FName("FromLeft");
	}
	else if (Theta < 135 && Theta >= 45)
	{
		SectionName = FName("FromRight");
	}
	return SectionName;
}

double ABaseCharacter::GetForwardToVectorsAngle(const FVector& Forward, const FVector& Vector)
{
	// const FVector Forward = GetActorForwardVector();
	// 直接用 GetSafeNormal2D 获取 XY平面的向量就不用自己手动删去 Z 轴

	// 计算角度，两向量点积相乘
	const double CosTheta = FVector::DotProduct(Forward, Vector);
	double Theta = FMath::Acos(CosTheta);
	// 将弧度转化为角度
	Theta = FMath::RadiansToDegrees(Theta);
	// 由于点积运算得到的角度不带正负，需要用叉乘来计算 Z 轴方向
	// 以此区分是从左边打的还是从右边打的
	// 下面计算的叉乘规定了从左边打为正角度
	FVector CrossProduct = FVector::CrossProduct(Forward, Vector);
	if (CrossProduct.Z < 0)
	{
		Theta *= -1;
	}
	return Theta;
}

void ABaseCharacter::AttackEnd()
{
}

void ABaseCharacter::DodgeEnd()
{
}

void ABaseCharacter::Disarm()
{
}

void ABaseCharacter::Arm()
{
}

void ABaseCharacter::FinishEquipping()
{
}

bool ABaseCharacter::CanAttack() const
{
	return false;
}

bool ABaseCharacter::CanDisarm() const
{
	return false;
}

void ABaseCharacter::HandleDamage(float DamageAmount)
{
	if (Attribute)
	{
		Attribute->ReceiveDamage(DamageAmount);
	}
}

void ABaseCharacter::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
}

void ABaseCharacter::SetWeaponCollisionEnabled(ECollisionEnabled::Type CollisionEnabled)
{
	if (EquippedWeapon && EquippedWeapon->GetWeaponBox())
	{
		UBoxComponent* WeaponBox = EquippedWeapon->GetWeaponBox();
		WeaponBox->SetCollisionEnabled(CollisionEnabled);
	}
}

TArray<TEnumAsByte<EObjectTypeQuery>> ABaseCharacter::GetAttackObjectTypeArray()
{
	return AttackObjectType;
}
