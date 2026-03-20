// Fill out your copyright notice in the Description page of Project Settings.


#include "Items/Weapons/Weapon.h"
#include "Kismet/GameplayStatics.h"
#include "Characters/BaseCharacter.h"
#include "Components/SphereComponent.h"
#include "Components/BoxComponent.h"
#include "Components/SceneComponent.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Interfaces/HitInterface.h"
#include "NiagaraComponent.h"

AWeapon::AWeapon()
{
	WeaponBox = CreateDefaultSubobject<UBoxComponent>(TEXT("Weapon Box"));
	WeaponBox->SetCollisionResponseToAllChannels(ECR_Overlap);
	WeaponBox->SetGenerateOverlapEvents(true);
	WeaponBox->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	WeaponBox->SetupAttachment(GetRootComponent());

	BoxTraceStart = CreateDefaultSubobject<USceneComponent>(TEXT("Box Trace Start"));
	BoxTraceStart->SetupAttachment(GetRootComponent());
	BoxTraceEnd = CreateDefaultSubobject<USceneComponent>(TEXT("Box Trace End"));
	BoxTraceEnd->SetupAttachment(GetRootComponent());
}


void AWeapon::BeginPlay()
{
	Super::BeginPlay();
	WeaponBox->OnComponentBeginOverlap.AddDynamic(this, &AWeapon::OnBoxBeginOverlap);
	// WeaponBox->OnComponentEndOverlap.AddDynamic(this, &AWeapon::OnBoxEndOverlap);
}

void AWeapon::Equip(USceneComponent* InParent, FName InSocketName, AActor* NewOwner, APawn* NewInstigator)
{
	SetOwner(NewOwner);
	SetInstigator(NewInstigator);

	FAttachmentTransformRules AttachmentRules(EAttachmentRule::SnapToTarget, true);
	ItemMesh->AttachToComponent(InParent, AttachmentRules, InSocketName);
	ItemState = EItemState::EIS_Equipped;

	// 捡起（装备）武器时播放 Shink 声音
	if (EquipSound)
	{
		// WorldContextObject 会自动溯源到 World 对象，因此这个参量传谁都行
		UGameplayStatics::PlaySoundAtLocation(this, EquipSound, GetActorLocation());
	}

	BaseCharacter = Cast<ABaseCharacter>(NewOwner);
	
}

void AWeapon::DisableSphereCollision()
{
	// 捡起（装备）武器时禁用 Sphere 碰撞检测
	if (Sphere)
	{
		Sphere->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	}
}

void AWeapon::DisableNiagara()
{
	if (NiagaraComponent)
	{
		NiagaraComponent->Deactivate();
	}
}

void AWeapon::OnSphereBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
                                   UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep,
                                   const FHitResult& SweepResult)
{
	Super::OnSphereBeginOverlap(OverlappedComponent, OtherActor, OtherComp, OtherBodyIndex, bFromSweep, SweepResult);
}

void AWeapon::OnSphereEndOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
                                 UPrimitiveComponent* OtherComp, int32 OtherBodyIndex)
{
	Super::OnSphereEndOverlap(OverlappedComponent, OtherActor, OtherComp, OtherBodyIndex);
}

void AWeapon::OnBoxBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
                                UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep,
                                const FHitResult& SweepResult)
{
	const FVector Start = BoxTraceStart->GetComponentLocation();
	const FVector End = BoxTraceEnd->GetComponentLocation();

	// 委托是同步的，只有上一次委托触发完成才有下一次。
	TArray<AActor*> ActorToIgnore;
	ActorToIgnore.Add(this);
	ActorToIgnore.Add(GetOwner());

	for (AActor* Actor : IgnoreActor)
	{
		ActorToIgnore.Add(Actor);
	}
	FHitResult BoxHitResult;
	TArray<TEnumAsByte<EObjectTypeQuery>> ObjectTypes = BaseCharacter->GetAttackObjectTypeArray();
	UKismetSystemLibrary::BoxTraceSingleForObjects(
		this,
		Start,
		End,
		BoxTraceExtent,
		BoxTraceStart->GetComponentRotation(),
		ObjectTypes,
		false,
		ActorToIgnore,
		EDrawDebugTrace::ForDuration,
		BoxHitResult,
		true
	);
	// UKismetSystemLibrary::BoxTraceSingle(
	// 	this,
	// 	Start,
	// 	End,
	// 	FVector(5.f, 5.f, 5.f),
	// 	BoxTraceStart->GetComponentRotation(),
	// 	TraceTypeQuery1,
	// 	false,
	// 	ActorToIgnore,
	// 	EDrawDebugTrace::ForDuration, // 可以开启调试球体
	// 	BoxHitResult,
	// 	true
	// );
	IgnoreActor.AddUnique(BoxHitResult.GetActor());

	if (AActor* HitActor = BoxHitResult.GetActor())
	{
		UGameplayStatics::ApplyDamage(
			HitActor,
			Damage,
			GetInstigator()->GetController(),
			this, // 武器造成上海
			UDamageType::StaticClass() // StaticClass 是获取 Class 类型
		);

		// 通过尝试转换成实现了接口的类，再来调用实现了接口的方法
		if (IHitInterface* HitInterface = Cast<IHitInterface>(HitActor))
		{
			// Execute_GetHit 是自动生成的，调用 Execute_GetHit 确保蓝图函数也能被触发
			// 使用反射系统。如果是调用 GetHit_Implementation ，那样就会自动略过蓝图的实现而直接调用 CPP 的实现
			// 这样就会导致一个BUG： 如果是蓝图实现了 GetHit 这个接口，而 CPP 没有，则会导致没有正确实现逻辑。
			HitInterface->Execute_GetHit(HitActor, BoxHitResult.ImpactPoint, GetOwner());
		}
		// 虽然有防止多次触发机制
		// 但还是会偶然间会有二次触发的问题。
		// 解决办法：1. 弄短探测距离
		//			2. 攻击时人物不能移动
		// 魂三中，在攻击过程到开始攻击判定有一个调整方位的间隙，可以接收一个方向进行砍击动作方位的改变
		// 且攻击时不能移动，因此 2 是必要的
		// 魂三的攻击动画是有向前走，因此不会感觉太突兀

		// TODO：
		// 1. 将角色的攻击动作更加平滑（增加向前走）
		// 2. 将角色的移动移植为增强输入，并实现位置窗口的砍击方位改变
		// 3. 实现联机，能够实现角色边攻击边走
		// 4. 实现双手共持

		// 即使设置攻击不能移动依然会有二次触发攻击：
		// 攻击敌人背部敌人向前走，但是我的剑正在绕圈敌人又会再一次撞到我的剑上
		// 确实能够正确将敌人对象设置为 Ignore 中但还是会又一次触发伤害
		//
		// 猜想：有可能清空忽略数组过快，清空一瞬间但仍然在检测碰撞
		// 然后就又触发一次攻击？
		// 验证：单独设置一个清空数组函数，并放在攻击通知后面一些
		// 结果：确实是数组清空过快，解决偶然或特定站位触发双击

		CreateFields(BoxHitResult.ImpactPoint);
	}
}

void AWeapon::OnBoxEndOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
                              UPrimitiveComponent* OtherComp, int32 OtherBodyIndex)
{
}
