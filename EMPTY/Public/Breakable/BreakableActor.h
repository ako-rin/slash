// Fill out your copyright notice in the Description page of Project Settings.
// 创建可破坏 Actor 便于在 Actor 破破坏之后可以自定义一些功能

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Interfaces/HitInterface.h"
#include "BreakableActor.generated.h"

class UGeometryCollectionComponent;
class UCapsuleComponent;
class USoundBase;

UCLASS()
class EMPTY_API ABreakableActor : public AActor, public IHitInterface
{
	GENERATED_BODY()
	
public:	
	ABreakableActor();
	virtual void Tick(float DeltaTime) override;

	virtual void GetHit_Implementation(const FVector& ImpactPoint, const AActor* Hitter) override;

	// UFUNCTION(BlueprintCallable)
	// void SettingstNoCollisionAfterBreak();

	UPROPERTY(EditAnywhere, Category = Sound)
	USoundBase* BreakSound;

	UPROPERTY(VisibleAnywhere)
	float LifeSpan = 3.f;
	
protected:
	virtual void BeginPlay() override;

	UFUNCTION()
	void OnBreakEvent(const FChaosBreakEvent& BreakEvent);


private:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, meta = (AllowPrivateAccess = "true"))
	UGeometryCollectionComponent* GeometryCollection;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, meta = (AllowPrivateAccess = "true"))
	UCapsuleComponent* Capsule;

	// 获取到蓝图类
	// TreasureClasses 存储的是 class 数组
	// 参与反射系统的类可以通过 Myclass::StaticClass() 来获取
	// TSubclassOf 表示可选择的项局限在 ATreasure 的类及其子类中
	// 传入的应该还是 UClass 类型，但是往往包含其已绑定的属性如 Mesh、骨骼等
	// CPP 中的 StaticClass 传入的是空无一物的东西
	UPROPERTY(EditAnywhere)
	TArray<TSubclassOf<class ATreasure>> TreasureClasses;

	bool bBroken = false;
};
