// Fill out your copyright notice in the Description page of Project Settings.


#include "Enemy/Enemy.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Animation/AnimInstance.h"
#include "Kismet/GameplayStatics.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/AttributeComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "HUD/HealthBarComponent.h"
#include "AIController.h"
#include "NavigationPath.h"
#include "Navigation/PathFollowingComponent.h"
#include "Perception/PawnSensingComponent.h"

#include "Empty/debug_macro.h"
#include "Items/Weapons/Weapon.h"
#include "Items/Soul.h"

AEnemy::AEnemy()
{
	PrimaryActorTick.bCanEverTick = true;

	GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::Type::QueryAndPhysics);
	GetCapsuleComponent()->SetCollisionObjectType(ECC_Player);
	GetCapsuleComponent()->SetCollisionResponseToAllChannels(ECR_Block);
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Visibility, ECR_Ignore);
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Vehicle, ECR_Ignore);
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Destructible, ECR_Overlap);
	GetCapsuleComponent()->SetGenerateOverlapEvents(false); // 敌人胶囊体无需触发委托
	
	GetMesh()->SetCollisionEnabled(ECollisionEnabled::Type::QueryOnly);
	GetMesh()->SetCollisionObjectType(ECC_Player);
	GetMesh()->SetCollisionResponseToAllChannels(ECR_Block);
	GetMesh()->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
	GetMesh()->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
	GetMesh()->SetCollisionResponseToChannel(ECC_Vehicle, ECR_Ignore);
	GetMesh()->SetCollisionResponseToChannel(ECC_Enemy, ECR_Ignore);
	GetMesh()->SetCollisionResponseToChannel(ECC_Player, ECR_Ignore);
	GetMesh()->SetGenerateOverlapEvents(true);

	HealthBarComponent = CreateDefaultSubobject<UHealthBarComponent>(TEXT("HealthBar Component"));
	HealthBarComponent->SetupAttachment(GetRootComponent());

	GetCharacterMovement()->bOrientRotationToMovement = true;
	bUseControllerRotationYaw = false;
	bUseControllerRotationPitch = false;
	bUseControllerRotationRoll = false;

	PawnSensing = CreateDefaultSubobject<UPawnSensingComponent>(TEXT("Pawn Sensing"));
	PawnSensing->SightRadius = 4000.f;
	PawnSensing->SetPeripheralVisionAngle(65.f);
}

void AEnemy::Destroyed()
{
	if (EquippedWeapon) EquippedWeapon->Destroy();
	Super::Destroyed();
}

void AEnemy::BeginPlay()
{
	Super::BeginPlay();

	AttackObjectType.Add(UEngineTypes::ConvertToObjectType(ECC_Player));
	AttackObjectType.Add(UEngineTypes::ConvertToObjectType(ECC_WorldDynamic));
	AttackObjectType.Add(UEngineTypes::ConvertToObjectType(ECC_WorldStatic));
	
	if (PawnSensing)
	{
		PawnSensing->OnSeePawn.AddDynamic(this, &AEnemy::PawnSeen);
	}

	// 这里不能先定义父类 WidgetComponent ，因为这是父类不能转换成子类
	// 父类指针转换成子类指针能成功是因为，本身就是子类的对象但是用了父类指针去指它
	if (HealthBarComponent)
	{
		HealthBarComponent->SetHealthPercent(Attribute->GetHealthPercent());
		HealthBarComponent->SetVisibility(false);
	}

	EnemyController = Cast<AAIController>(GetController());
	MoveToTarget(PatrolTarget);

	// 在一开始时就给的敌人分配武器
	UWorld* World = GetWorld();
	if (World && WeaponClass)
	{
		AWeapon* DefaultWeapon = World->SpawnActor<AWeapon>(WeaponClass); // 默认在自己的位置上生成
		DefaultWeapon->Equip(GetMesh(), FName("WeaponSocket"), this, this);
		EquippedWeapon = DefaultWeapon;
		EquippedWeapon->DisableSphereCollision();
		EquippedWeapon->DisableNiagara();
	}
}

void AEnemy::GetHit_Implementation(const FVector& ImpactPoint, const AActor* Hitter)
{
	ShowHealthBar();
	ClearPatrolTimer();
	ClearAttackTimer();
	
	if (Attribute && !Attribute->IsAlive())
	{
		Dead();
	}
	else if (Attribute && Attribute->IsAlive())
	{
		PlayHitReactMontage(GetDirectionalHitReactName(Hitter->GetActorLocation()));
	}

	PlaHitySound(ImpactPoint);
	PlayHitParticle(ImpactPoint); // 播放受击特效

	SetWeaponCollisionEnabled(ECollisionEnabled::NoCollision);
	StopAnimMontage(AttackMontage); // 受击停止播放攻击蒙太奇
}

void AEnemy::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (EnemyState == EEnemyState::EES_Dead) return;

	if (EnemyState > EEnemyState::EES_Patrolling)
	{
		CheckCombatTarget();
	}
	else
	{
		CheckPatrolTarget();
	}
}

bool AEnemy::InTargetRange(AActor* TargetActor, double Radius) const
{
	if (TargetActor == nullptr) return false;
	const double DistanceToTarget = (TargetActor->GetActorLocation() - GetActorLocation()).Size();
	return DistanceToTarget <= Radius;
}

void AEnemy::MoveToTarget(AActor* Target) const
{
	if (EnemyController == nullptr || Target == nullptr) return;
	// FAIMoveRequest 是结构体，用于打包输入
	// MoveTo 第一个参量是所需输入的结构体，第二个参量是用于返回的结果
	// 不要将不能到达的 Actor 作为 PatrolTarget ，会崩溃
	FAIMoveRequest MoveRequest;
	MoveRequest.SetGoalActor(Target);
	MoveRequest.SetAcceptanceRadius(AcceptanceRadius);
	FNavPathSharedPtr NavPath; // 获取结果
	EnemyController->MoveTo(MoveRequest, &NavPath);

	// TArray<FNavPathPoint> PathPoints = NavPath->GetPathPoints();
	// // 这里直接对指针进行取数
	// for (auto& Point: PathPoints)
	// {
	// 	const FVector& Location = Point.Location; // 左值引用防止拷贝
	// 	DrawDebugSphere(GetWorld(), Location, 12.f, 12, FColor::Green, false, 10.f);
	// }
}

AActor* AEnemy::ChoosePatrolTarget()
{
	TArray<AActor*> ValidTargets;
	for (AActor* Target : PatrolTargets)
	{
		if (Target != PatrolTarget)
		{
			ValidTargets.AddUnique(Target);
		}
	}
	const int32 NumPatrolTargets = ValidTargets.Num();

	if (NumPatrolTargets > 0)
	{
		const int32 TargetSelection = FMath::RandRange(0, NumPatrolTargets - 1);
		return ValidTargets[TargetSelection];
	}
	return nullptr;
}

// PawnSeen 这个委托大概每 0.5s 调用一次，不如 Tick 频繁
// TODO:
// Pawn sensing 已经被弃用了
// 后续可以迁移到 AI Perception
void AEnemy::PawnSeen(APawn* SeenPawn)
{
	if (EnemyState == EEnemyState::EES_Chasing) return;
	// Optional: 如果看到的 Pawn 已死亡直接忽略
	// if (SeenPawn->ActorHasTag(FName("Dead"))) return;

	bool bShouldChaseTarget =
		EnemyState != EEnemyState::EES_Dead &&
		EnemyState != EEnemyState::EES_Chasing &&
		EnemyState < EEnemyState::EES_Attacking &&
		SeenPawn->ActorHasTag(FName("SlashCharacter"));

	if (bShouldChaseTarget)
	{
		CombatTarget = SeenPawn;
		ClearPatrolTimer();
		ChaseTarget();
	}
}

void AEnemy::HideHealthBar()
{
	if (HealthBarComponent) HealthBarComponent->SetVisibility(false);
}

void AEnemy::ShowHealthBar()
{
	if (HealthBarComponent) HealthBarComponent->SetVisibility(true);
}

void AEnemy::LoseInterest()
{
	CombatTarget = nullptr;
	HideHealthBar();
}

void AEnemy::StartPatrolling()
{
	EnemyState = EEnemyState::EES_Patrolling;
	GetCharacterMovement()->MaxWalkSpeed = PatrollingSpeed;
	MoveToTarget(PatrolTarget);
}

void AEnemy::ChaseTarget()
{
	EnemyState = EEnemyState::EES_Chasing;
	GetCharacterMovement()->MaxWalkSpeed = ChasingSpeed;
	MoveToTarget(CombatTarget);
}

bool AEnemy::IsOutsideCombatRadius() const
{
	return !InTargetRange(CombatTarget, CombatRadius);
}

bool AEnemy::IsOutsideAttackRadius() const
{
	return !InTargetRange(CombatTarget, AttackRadius);
}

bool AEnemy::CanAttack() const
{
	// 当前正在敌人的攻击范围内，且是第一次判定，此时可以攻击
	bool bCanAttack =
		!IsOutsideAttackRadius() &&
		EnemyState != EEnemyState::EES_Attacking &&
		EnemyState != EEnemyState::EES_Dead &&
		EnemyState != EEnemyState::EES_LockedInAnimation;
	return bCanAttack;
}

void AEnemy::StartAttackTimer()
{
	// 开始攻击，并设定计时器，给予玩家攻击窗口
	EnemyState = EEnemyState::EES_Attacking;
	const float AttackTime = FMath::RandRange(AttackMin, AttackMax);
	GetWorldTimerManager().SetTimer(AttackTimer, this, &AEnemy::Attack, AttackTime);
}

void AEnemy::ClearAttackTimer()
{
	GetWorldTimerManager().ClearTimer(AttackTimer);
}

void AEnemy::ClearPatrolTimer()
{
	GetWorldTimerManager().ClearTimer(PatrolTimer);
}

void AEnemy::CheckCombatTarget()
{
	if (IsOutsideCombatRadius())
	{
		ClearAttackTimer();
		LoseInterest();
		if (EnemyState != EEnemyState::EES_LockedInAnimation)
		{
			StartPatrolling();
		}
		// TODO: 如果超出目视范围且是处于战斗状态，应该一直追逐或有其它逻辑
	}
	else if (IsOutsideAttackRadius() && EnemyState != EEnemyState::EES_Chasing)
	{
		// 超出内圈攻击范围，就继续追逐
		// 如果在内圈中就是 EES_Attacking ，此时再超出内圈就又会触发到这里，因此又会进行追逐
		
		// BUG: 出去攻击范围再进来就会重置而不播放全部攻击动画
		// 出去之后就清除了计时器，虽然应当是立即追逐目标，但是还是要放完当前的动画才去追逐，这部分逻辑符合预期
		// 但是重置动画就是 BUG
		
		ClearAttackTimer();
		if (EnemyState != EEnemyState::EES_LockedInAnimation)
		{
			ChaseTarget();
		}
	}
	else if (CanAttack())
	{
		StartAttackTimer();
	}
}

void AEnemy::CheckPatrolTarget()
{
	if (InTargetRange(PatrolTarget, PatrolRadius))
	{
		PatrolTarget = ChoosePatrolTarget();
		// 设置定时器，定时之后回调函数
		const float WaitTime = FMath::RandRange(WaitMin, WaitMax);
		GetWorldTimerManager().SetTimer(PatrolTimer, this, &AEnemy::PatrolTimerFinished, WaitTime);
	}
}

void AEnemy::PatrolTimerFinished()
{
	MoveToTarget(PatrolTarget);
}

void AEnemy::Attack()
{
	Super::Attack();

	if (CombatTarget == nullptr) return;
	
	EnemyState = EEnemyState::EES_LockedInAnimation;
	// 如果不增加一个 EES_LockedInAnimation 状态来锁住，只用 Attacking 状态来做的话
	// 因为在进入其它分支时会清空计时器，导致不能正确播放攻击动画->无法重置状态
	if (AttackMontageSections.Num() <= 0) return;
	const int32 MaxSectionIndex = AttackMontageSections.Num() - 1;
	const int32 Selection = FMath::RandRange(0, MaxSectionIndex);
	
	PlayAttackMontage(AttackMontageSections[Selection]);
}

void AEnemy::AttackEnd()
{
	ABaseCharacter::AttackEnd();

	EnemyState = EEnemyState::EES_Idle;
	CheckCombatTarget();
}

void AEnemy::Dead()
{
	Super::Dead();
	UE_LOG(LogTemp, Warning, TEXT("DEAD!"));
	ClearAttackTimer(); // 若没清除，则会在计时结束后强行播放攻击动画

	if (DeadMontageSections.Num() <= 0)
	{
		UE_LOG(LogTemp, Warning, TEXT("Need Death/Dead Montage!"));
		return;	
	}
	
	const int32 MaxSectionIndex = DeadMontageSections.Num() - 1;
	const int32 Selection = FMath::RandRange(0, MaxSectionIndex);
	PlayDeadMontage(AttackMontageSections[Selection]);
	
	EnemyState = EEnemyState::EES_Dead;

	if (HealthBarComponent) HealthBarComponent->SetVisibility(false);
	SetLifeSpan(LifeSpan);
	// 倒计时结束后执行 Destroyed
	
}

void AEnemy::HandleDamage(float DamageAmount)
{
	Super::HandleDamage(DamageAmount);
	
	if (HealthBarComponent)
	{
		HealthBarComponent->SetHealthPercent(Attribute->GetHealthPercent());
	}
}

// TakeDamage 继承自 Actor 类
float AEnemy::TakeDamage(float DamageAmount, struct FDamageEvent const& DamageEvent, class AController* EventInstigator,
                         AActor* DamageCauser)
{
	// 父类自动计算出了受击伤害，但是这里不仅需要计算伤害，还需要更新健康条
	// return Super::TakeDamage(DamageAmount, DamageEvent, EventInstigator, DamageCauser);

	HandleDamage(DamageAmount);
	// 这里不能直接用 DamageCauser ，这里的 DamageCauser 是武器而不是 Pawn
	CombatTarget = EventInstigator->GetPawn();

	if (!IsOutsideAttackRadius())
	{
		EnemyState = EEnemyState::EES_Chasing;
		// 在敌人受击时后退正好退出攻击范围，正好就直接转换为 Chasing 状态，但是也有可能没出范围
		// 因此需要将 Attacking 改成 Chasing 好点
		
	}
	else if (IsOutsideAttackRadius())
	{
		ChaseTarget();
	}
	return DamageAmount;
}

void AEnemy::SetAliveState(EDeathPose State)
{
	DeathPose = State;
}
