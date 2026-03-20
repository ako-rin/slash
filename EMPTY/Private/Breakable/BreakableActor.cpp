// Fill out your copyright notice in the Description page of Project Settings.


#include "Breakable/BreakableActor.h"
#include "GeometryCollection/GeometryCollectionComponent.h"
#include "Characters/CharacterTypes.h"
#include "Items/Treasure.h"
#include "Components/CapsuleComponent.h"
#include "Kismet/GameplayStatics.h"

// Sets default values
ABreakableActor::ABreakableActor()
{
	PrimaryActorTick.bCanEverTick = false;

	GeometryCollection = CreateDefaultSubobject<UGeometryCollectionComponent>(TEXT("GeometryCollectionComponent"));
	SetRootComponent(GeometryCollection);

	GeometryCollection->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	GeometryCollection->SetCollisionResponseToAllChannels(ECR_Block);
	GeometryCollection->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
	GeometryCollection->SetCollisionResponseToChannel(ECC_Player, ECR_Ignore);
	GeometryCollection->SetGenerateOverlapEvents(true);

	Capsule = CreateDefaultSubobject<UCapsuleComponent>(TEXT("Capsule"));
	Capsule->SetupAttachment(GetRootComponent());
	Capsule->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	Capsule->SetCollisionResponseToAllChannels(ECR_Ignore);
	Capsule->SetCollisionResponseToChannel(ECC_Player, ECR_Block);
	Capsule->SetCollisionResponseToChannel(ECC_Enemy, ECR_Block);
	Capsule->SetCollisionResponseToChannel(ECC_Pawn, ECR_Block);
	Capsule->SetGenerateOverlapEvents(false);
}

void ABreakableActor::BeginPlay()
{
	Super::BeginPlay();

	GeometryCollection->OnChaosBreakEvent.AddDynamic(this, &ABreakableActor::OnBreakEvent);
	
}

void ABreakableActor::OnBreakEvent(const FChaosBreakEvent& BreakEvent)
{
	if (BreakSound)
	{
		UGameplayStatics::PlaySoundAtLocation(
			this,
			BreakSound,
			GetActorLocation()
		);
	}
	SetLifeSpan(LifeSpan);
}

void ABreakableActor::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

}

void ABreakableActor::GetHit_Implementation(const FVector& ImpactPoint, const AActor* Hitter)
{
	// 要实现罐子被击碎之后不再对角色进行碰撞，需要先对罐子对象设置为静态，再设置通道对pawn忽略
	// TODO:
	// 合理怀疑是源码中，若物品对象模式为 Destruction 时，只在初始化时设置 collision channel
	// 后面碎成碎片后依旧保持初始化时的碰撞Channel设置，而忽略破碎后的 channel 设置
	// 同时也怀疑碎片并不会实时同步碰撞通道，设置了 WorldStatic 后就触发了某种机制，让碎片重新同步了一下设置的碰撞通道 
	// 后续需要阅读源码进行验证我上面的猜想

	if (bBroken) return;
	
	bBroken = true;
	UWorld* World = GetWorld();
	if (World && TreasureClasses.Num() > 0)
	{

		int32 Selection = FMath::RandRange(0, TreasureClasses.Num() - 1);
		
		FVector Location = GetActorLocation();
		Location.Z += 60.f;
		// SpawnActor 会返回生成这个对象的指针
		// SpawnActor 是一个模板函数,模板不指定则默认返回 AActor 类型
		// 通过在蓝图中指定 TreasureClass 指定的 BP 类,就能将这个生成这个蓝图 Actor
		World->SpawnActor<ATreasure>(TreasureClasses[Selection], Location, GetActorRotation());
	}
	if (Capsule)
	{
		Capsule->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	}
}

// void ABreakableActor::SetNoCollisionAfterBreak()
// {
//
// 	// 触发了无限递归的 BUG
// 	// 分析原因： 由于是在 On Chaos Break Event 中回调这个函数
// 	// 而 On Chaos Break Event 不一定只触发一次
// 	// 而这个函数中修改了状态可能会触发 物理状态重建 ，从而引起更多的 break 通知或连锁回调
// 	if (GeometryCollection)
// 	{
// 		// GeometryCollection->SetCollisionObjectType(ECC_WorldStatic);
// 		// GeometryCollection->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
// 	}
// }
//

