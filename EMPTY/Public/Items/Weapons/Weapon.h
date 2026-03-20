// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Items/Item.h"
#include "Weapon.generated.h"

class USoundBase;
class UBoxComponent;
class USceneComponent;
/**
 * 
 */
UCLASS()
class EMPTY_API AWeapon : public AItem
{
	GENERATED_BODY()

public:
	AWeapon();
	
	/**
	 * 装备武器，将武器装入角色的插槽中，并将所有者及发起者设置为对应的 Character
	 * 所有者是 Actor
	 * 发起者是 Pawn
	 * 事件发起者是 Pawn->Controller
	 * @param InParent 
	 * @param InSocketName
	 * @param NewOwner
	 * @param NewInstigator
	 */
	void Equip(USceneComponent* InParent, FName InSocketName, AActor* NewOwner, APawn* NewInstigator);

	void DisableSphereCollision();
	void DisableNiagara();
	
	virtual void BeginPlay() override;

protected:
	// 重新继承有 `UFUNCTION()` 标记的函数，子类就不能再写 `UFUNCTION()`
	virtual void OnSphereBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
	                                  UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep,
	                                  const FHitResult& SweepResult) override;
	virtual void OnSphereEndOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
	                                UPrimitiveComponent* OtherComp, int32 OtherBodyIndex) override;

	UFUNCTION()
	virtual void OnBoxBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
	                               UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep,
	                               const FHitResult& SweepResult);
	UFUNCTION()
	virtual void OnBoxEndOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
	                             UPrimitiveComponent* OtherComp, int32 OtherBodyIndex);

	// BlueprintImplementableEvent 表示武器中创建事件接口，由蓝图实现功能
	// 就是在蓝图直接引入一个事件，在 CPP 中编写触发时机，在蓝图中编写功能
	// TODO:
	// 目前是蓝图实现，后续可以自己改成 CPP 来实现
	UFUNCTION(BlueprintImplementableEvent)
	void CreateFields(const FVector& FieldLocation);

	UPROPERTY(VisibleAnywhere)
	class ABaseCharacter* BaseCharacter;
	
private:
	// USoundCue 和 USoundMeta 都是继承自 USoundBase ，为了兼容性，说不定以后会用 SoundCue 来创建蓝图。
	UPROPERTY(EditAnywhere, Category = "Weapon Properties")
	USoundBase* EquipSound;

	UPROPERTY(EditAnywhere, Category = "Weapon Properties")
	float Damage = 25.f;
	
	/*
	 * 击中扫描检测
	 */
	UPROPERTY(VisibleAnywhere, Category = "Weapon Sweeper")
	UBoxComponent* WeaponBox;
	UPROPERTY(VisibleAnywhere, Category = "Weapon Sweeper")
	USceneComponent* BoxTraceStart;
	UPROPERTY(VisibleAnywhere, Category = "Weapon Sweeper")
	USceneComponent* BoxTraceEnd;

	UPROPERTY(EditAnywhere, Category = "Weapon Properties")
	FVector BoxTraceExtent = FVector(5.f);


public:
	UPROPERTY(VisibleAnywhere)
	TArray<AActor*> IgnoreActor;
	// UPROPERTY(VisibleAnywhere)
	// TArray<AActor*> TESTIgnoreActor;
	
public:
	FORCEINLINE UBoxComponent* GetWeaponBox() { return WeaponBox; }

	
};
