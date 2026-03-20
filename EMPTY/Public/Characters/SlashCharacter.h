// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "BaseCharacter.h"
#include "Items/Item.h"
#include "Items/Soul.h"
#include "Characters/CharacterTypes.h"
#include "Interfaces/PickupInterface.h"
#include "SlashCharacter.generated.h"

class USpringArmComponent;
class UCameraComponent;
class AItem;
class UAnimMontage;

UCLASS()
class EMPTY_API ASlashCharacter : public ABaseCharacter, public IPickupInterface
{
	GENERATED_BODY()

public:
	ASlashCharacter();
	virtual void Tick(float DeltaTime) override;
	virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;
	// 只要使用 GameStatic::ApplyDamage 就会自动调用受伤 Actor 的 TakeDamage 函数
	virtual float TakeDamage(float DamageAmount, struct FDamageEvent const& DamageEvent,
							 class AController* EventInstigator, AActor* DamageCauser) override;
	
protected:
	virtual void BeginPlay() override;

	/**
	 * Callback Function for Input
	 */
	void MoveForward(float Value);
	void Turn(float Value);
	void LookUp(float Value);
	void MoveRight(float Value);

	virtual void Jump() override; // 父类 ACharacter 自带的有 Jump 函数
	void EKeyPressed();
	virtual void Attack() override;
	void AttackHeavily();
	FName GetDodgeSectionName();
	void Dodge();
	bool CanDodge() const;

	virtual void DodgeEnd() override;	
	
	/*
	 * Play Montage Function
	 */
	virtual bool CanAttack() const override;
	virtual bool CanDisarm() const override;
	bool CanArm() const;

	UFUNCTION(BlueprintCallable)
	void HitReactEnd();

	virtual void Dead() override;

public:
	// 开放给动画类，说不定会改用C++来处理通知
	virtual void AttackEnd() override;
	virtual void Disarm() override;
	virtual void Arm() override;
	virtual void FinishEquipping() override;

	UFUNCTION()
	void SetRecoverStamina();
	
private:
	UPROPERTY(VisibleAnywhere)
	USpringArmComponent* CameraBoom;
	UPROPERTY(VisibleAnywhere)
	UCameraComponent* ViewCamera;

	UPROPERTY(VisibleAnywhere)
	bool bEnableRecoverStamina = false;

	/*
	 * 给委托调用，绑定重叠的武器
	 */
	UPROPERTY(VisibleAnywhere)
	AItem* OverlappingItem;

	UPROPERTY(EditAnywhere)
	float RecoveryTime = 2.f;
	
	FTimerHandle RecoverStaminaTimer;

private:
	UPROPERTY(BlueprintReadWrite, meta = (AllowPrivateAccess = "true"))
	ECharacterState CharacterState = ECharacterState::ECS_Unequipped;

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, meta = (AllowPrivateAccess = "true"))
	EActionState ActionState = EActionState::EAS_Unoccupied;

	UPROPERTY(VisibleAnywhere)
	class USlashOverlay* SlashOverlay;

	void InitializeSlashOverlay();

protected:
	
	
public:
	FORCEINLINE ECharacterState GetCharacterState() const {return CharacterState;}
	FORCEINLINE EActionState GetActionState() const {return ActionState;}
	
	virtual void GetHit_Implementation(const FVector& ImpactPoint, const AActor* Hitter) override;
	virtual void SetOverlappingItem_Implementation(class AItem* Itenm) override;
	virtual void AddSouls_Implementation(class ASoul* Soul) override;
	virtual void AddGold_Implementation(class ATreasure* Treasure) override;
};
