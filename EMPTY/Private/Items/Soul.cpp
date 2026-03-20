// Fill out your copyright notice in the Description page of Project Settings.


#include "Items/Soul.h"
#include "Interfaces/PickupInterface.h"

void ASoul::OnSphereBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	Super::OnSphereBeginOverlap(OverlappedComponent, OtherActor, OtherComp, OtherBodyIndex, bFromSweep, SweepResult);
	if (IPickupInterface* PickupInterface = Cast<IPickupInterface>(OtherActor))
	{
		PickupInterface->Execute_AddSouls(OtherActor, this);

		// 敌人没有实现 pickup 接口，这样就能防止敌人与 Soul 直接接触让 Soul 直接消失

		
		// TODO: 如果后续敌人也实现了 PickUp 接口，那敌人死亡后生成的 Soul 又立马与敌人重叠，然后马上就触发 Destroy，最后导致报错
		// 改成判断重叠类型或者关闭敌人重叠框更安全
		// BUG: 刚一生成 Soul ，还没来得及赋值就被角色捡走导致没有正确增加 Soul 数量
		// BUG解决: 从 World->SpawnActor 改用 World->SpawnActorDeferred ，改用后者能够确保生成的对象完成初始化再生成实体
		
		SpawnPickupNigara();
		SpawnPickupSound();
		Destroy();
	}
}

void ASoul::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
}

void ASoul::BeginPlay()
{
	Super::BeginPlay();
}
