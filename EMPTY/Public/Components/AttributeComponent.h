// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "AttributeComponent.generated.h"


UCLASS( ClassGroup=(Custom), meta=(BlueprintSpawnableComponent) )
class EMPTY_API UAttributeComponent : public UActorComponent
{
	GENERATED_BODY()

public:	
	UAttributeComponent();
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
	void RegenStamina(float DeltaTime);

private:
	UPROPERTY(EditAnywhere, Category = "Actor Attribute")
	float MaxHealth = 100.f;
	UPROPERTY(EditAnywhere, Category = "Actor Attribute")
	float Health = 100.f;
	UPROPERTY(EditAnywhere, Category = "Actor Attribute")
	float MaxStamina = 100.f;
	UPROPERTY(EditAnywhere, Category = "Actor Attribute")
	float Stamina = 100.f;

	UPROPERTY(EditAnywhere, Category = "Actor Attribute")
	int32 Gold;

	UPROPERTY(EditAnywhere, Category = "Actor Attribute")
	int32 Souls;

	// TODO: 可以添加一个当玩家处于战斗状态时才消耗精力，没有战斗时就不消耗
	UPROPERTY(EditAnywhere, Category = "Actor Attribute")
	int32 DodgeCost = 14;
	UPROPERTY(EditAnywhere, Category = "Actor Attribute")
	int32 AttackCost = 25;
	UPROPERTY(EditAnywhere, Category = "Actor Attribute")
	int32 JumpCost = 20;

	UPROPERTY(EditAnywhere, Category = "Actor Attribute")
	float StaminaRegenRate = 8.f;

protected:
	virtual void BeginPlay() override;

public:
	/**
	 * 计算生命值 
	 */
	FORCEINLINE float GetMaxHealth() const {return MaxHealth;}
	FORCEINLINE float GetHealth() const {return Health;}
	FORCEINLINE float GetMaxStamina() const {return MaxStamina;}
	FORCEINLINE float GetStamina() const {return Stamina;}
	
	void ReceiveDamage(float Damage);
	void UseStamina(float StaminaCost);
	float GetHealthPercent() const;
	float GetStaminaPercent() const;
	bool IsAlive() const;
	bool IsEnoughStamina(const float& StaminaCost) const;
	bool IsNotFullOfStamina() const;

	void AddGold(int32 AmountOfGold);
	void AddSouls(int32 AmountOfSouls);
	FORCEINLINE int32 GetGold() const {return Gold;}
	FORCEINLINE int32 GetSouls() const {return Souls;}
	FORCEINLINE float GetDodgeCost() const {return DodgeCost;}
	FORCEINLINE float GetAttackCost() const {return AttackCost;}
	FORCEINLINE float GetJumpCost() const {return JumpCost;}
};
