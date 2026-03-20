// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Characters/BaseCharacter.h"
#include "Characters/CharacterTypes.h"
#include "Enemy.generated.h"

UCLASS()
class EMPTY_API AEnemy : public ABaseCharacter
{
	GENERATED_BODY()

public:
	AEnemy();
	/** <AActor>  */
	virtual void Destroyed() override;
	virtual void Tick(float DeltaTime) override;
	/** <AActor>  */
	
	// 只要使用 GameStatic::ApplyDamage 就会自动调用受伤 Actor 的 TakeDamage 函数
	virtual float TakeDamage(float DamageAmount, struct FDamageEvent const& DamageEvent,
	                         class AController* EventInstigator, AActor* DamageCauser) override;

	void SetAliveState(EDeathPose State);

protected:
	virtual void BeginPlay() override;

	UPROPERTY(BlueprintReadOnly)
	EDeathPose DeathPose;

	bool InTargetRange(AActor* TargetActor, double Radius) const;
	void MoveToTarget(AActor* Target) const;
	AActor* ChoosePatrolTarget();
	
	UFUNCTION()
	void PawnSeen(APawn* SeenPawn);

	void PatrolTimerFinished();

	/** <BaseCharacter>  */
	virtual void Attack() override;
	virtual void Dead() override;
	virtual void HandleDamage(float DamageAmount) override;
	/** <BaseCharacter>  */
	
private:

	UPROPERTY(EditAnywhere, Category = Combat)
	float LifeSpan = 5.f; // 尸体的声明周期

	UPROPERTY(EditAnywhere, Category = Combat)
	double CombatRadius = 500.f;

	UPROPERTY(EditAnywhere, Category = Combat)
	double AttackRadius = 170.f; 

	// 经过实验。敌人大约会在自己期望的范围多 200cm 左右的距离
	UPROPERTY(EditAnywhere, Category = Combat)
	double PatrolRadius = 200.f;


	UPROPERTY(EditAnywhere, Category = Combat)
	double AcceptanceRadius = 60.f;
	

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, meta=(AllowPrivateAccess = true))
	EEnemyState EnemyState = EEnemyState::EES_Patrolling;
	
	FTimerHandle PatrolTimer;

	UPROPERTY(VisibleAnywhere, Category = Attribute)
	class UHealthBarComponent* HealthBarComponent;

	UPROPERTY(VisibleAnywhere)
	class UPawnSensingComponent* PawnSensing;

	UPROPERTY(EditAnywhere)
	TSubclassOf<class AWeapon> WeaponClass;
	
	/**
	 * Navigation
	 */
	// 现已弃用，需要移植到其它的组件
	class AAIController* EnemyController;

	UPROPERTY(EditInstanceOnly, Category = "AI Navigation") // EditInstanceOnly 仅在实例细节侧边栏中可编辑
	AActor* PatrolTarget;

	UPROPERTY(EditInstanceOnly, Category = "AI Navigation")
	TArray<AActor*> PatrolTargets;

	UPROPERTY(EditAnywhere, Category = "AI Navigation")
	float WaitMin = 5.f;
	UPROPERTY(EditAnywhere, Category = "AI Navigation")
	float WaitMax = 10.f;

	/*
	 * AI 行为
	 */
	void HideHealthBar();
	void ShowHealthBar();
	void LoseInterest();
	void StartPatrolling();
	void ChaseTarget();

	
	bool IsOutsideCombatRadius() const;
	bool IsOutsideAttackRadius() const;

	bool CanAttack() const override;
	
	/**
	 * 用于蓝图
	 */
	void AttackEnd() override;
	
	/** 交战 Engaged */

	void StartAttackTimer();
	void ClearAttackTimer();
	void ClearPatrolTimer();
	
	FTimerHandle AttackTimer;
	UPROPERTY(EditAnywhere, Category = Combat)
	float AttackMin = 0.5f;
	UPROPERTY(EditAnywhere, Category = Combat)
	float AttackMax = 1.f;

	/*****************************************************/

	UPROPERTY(EditAnywhere, Category = Combat)
	float PatrollingSpeed =  125.f;
	UPROPERTY(EditAnywhere, Category = Combat)
	float ChasingSpeed = 300.f;



public:
	virtual void GetHit_Implementation(const FVector& ImpactPoint, const AActor* Hitter) override;
	void CheckCombatTarget();
	void CheckPatrolTarget();
};
