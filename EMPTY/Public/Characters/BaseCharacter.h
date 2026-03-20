#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "Interfaces/HitInterface.h"
#include "BaseCharacter.generated.h"

class UAnimMontage;
class UAttributeComponent;
class AWeapon;
class USoundBase;

UCLASS()
class EMPTY_API ABaseCharacter : public ACharacter, public IHitInterface
{
	GENERATED_BODY()

public:
	ABaseCharacter();
	virtual void Tick(float DeltaTime) override;

	UFUNCTION(BlueprintCallable)
	void SetWeaponCollisionEnabled(ECollisionEnabled::Type CollisionEnabled);

	TArray<TEnumAsByte<EObjectTypeQuery>> GetAttackObjectTypeArray();

protected:
	virtual void BeginPlay() override;
	virtual void Attack();
	virtual void Dead();
	
	/**
	 * 用于蒙太奇及动画蓝图中
	 */
	virtual void PlayAttackMontage(const FName& SectionName);
	virtual void PlayEquipMontage(const FName& SectionName);
	virtual void PlayHitReactMontage(const FName& SectionName);
	virtual void PlayDeadMontage(const FName& SectionName);
	virtual void PlayDodgeMontage(const FName& SectionName);
	virtual void PlayMontage(UAnimMontage* Montage, const FName& SectionName); // 通用蒙太奇播放，实际上 ACharacter 就已经有类似的函数了

	UFUNCTION(BlueprintCallable)
	virtual FVector GetTranslationWarpTarget(const AActor* Target);
	UFUNCTION(BlueprintCallable)
	virtual FVector GetRotationWarpTarget(const AActor* Target);
	
	UFUNCTION(BlueprintCallable)
	virtual void ClearWeaponBoxIgnoreArray(); // 清空忽略数组，用于下一次的攻击检测

	/**
	 * 用于播放特效、音效等
	 */
	void PlaHitySound(const FVector& ImpactPoint) const;
	void PlayHitParticle(const FVector& ImpactPoint) const;
	
	/**
	 * 返回需要播放的对应受击动画节点名称
	 * 节点名称有：
	 * 
	 * - FromBack
	 * - FromFront
	 * - FromLeft
	 * - FromRight
	 *
	 * 需要满足上述四种节点才能调用该函数
	 */ 
	virtual FName GetDirectionalHitReactName(const FVector& ImpactPoint);
	virtual double GetForwardToVectorsAngle(const FVector& Forward, const FVector& Vector);
	
	// 用于攻击动画结束时调用的函数
	// 注意：攻击结束判定需要与此函数错开
	UFUNCTION(BlueprintCallable)
	virtual void AttackEnd();

	UFUNCTION(BlueprintCallable)
	virtual void DodgeEnd();

	// 用于收回武器时通知调用的函数
	UFUNCTION(BlueprintCallable)
	virtual void Disarm();

	// 用于持有武器时通知调用的函数
	UFUNCTION(BlueprintCallable)
	virtual void Arm();

	// 用于装备动画结束通知调用的函数
	UFUNCTION(BlueprintCallable)
	virtual void FinishEquipping();
	
	/**
	* 判断函数
	*/
	virtual bool CanAttack() const;
	virtual bool CanDisarm() const;

	// 用于处理受伤受击
	virtual void HandleDamage(float DamageAmount);

/***************************************************************************/
	
protected:
	
	/**
	 * Properties 各种变量
	 */
	
	UPROPERTY(VisibleAnywhere, Category = Weapon)
	AWeapon* EquippedWeapon;
	
	/**
	 * 用于蒙太奇及动画蓝图中
	 */
	UPROPERTY(EditDefaultsOnly, Category = Montages)
	UAnimMontage* AttackMontage;

	UPROPERTY(EditDefaultsOnly, Category = Montages)
	UAnimMontage* EquipMontage;

	UPROPERTY(EditDefaultsOnly, Category = Montages)
	UAnimMontage* HitReactMontage;
	
	UPROPERTY(EditDefaultsOnly, Category = Montages)
	UAnimMontage* DeadMontage;

	UPROPERTY(EditAnywhere, Category = Montage)
	UAnimMontage* DodgeMontage;

	UPROPERTY(EditAnywhere, Category = Montages)
	TArray<FName> AttackMontageSections;
	
	UPROPERTY(EditAnywhere, Category = Montages)
	TArray<FName> DeadMontageSections;


	/**
	 * 指定可攻击对象，用于武器检测对象
	 */
	UPROPERTY(VisibleAnywhere)
	TArray<TEnumAsByte<EObjectTypeQuery>> AttackObjectType;

	/**
	 * 保存攻击对象，对于敌人是要攻击的对象
	 * TODO: 对于玩家是锁定的目标
	 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, meta = (AllowPrivateAccess = true), Category = Combat)
	AActor* CombatTarget;
	
	UPROPERTY(EditAnywhere,  Category = Combat)
	double WarpTargetDistance = 75.f;
	
	/**
	 * 基本属性
	 */
	UPROPERTY(VisibleAnywhere, Category = Attribute)
	UAttributeComponent* Attribute;
	
	UPROPERTY(EditAnywhere, Category = Combat)
	USoundBase* HitSound;

	UPROPERTY(EditAnywhere, Category = Combat)
	UParticleSystem* HitParticle;

	UPROPERTY(EditAnywhere, Category = Combat)
	TSubclassOf<class ASoul> SoulClass;
	
};
