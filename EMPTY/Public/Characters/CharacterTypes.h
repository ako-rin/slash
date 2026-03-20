#pragma once

constexpr ECollisionChannel ECC_Enemy = ECC_GameTraceChannel1;
constexpr ECollisionChannel ECC_Player = ECC_GameTraceChannel2;

UENUM(BlueprintType)
enum class ECharacterState: uint8
{
	// ECS = E Character State UE5 命名规范
	ECS_Unequipped UMETA(DisplayName = "Unequipped"), 
	ECS_EquippedOneHandedWeapon UMETA(DisplayName = "Equipped One-Handed Weapon"),
	ECS_EquippedTwoHandedWeapon UMETA(DisplayName = "Equipped Two-Handed Weapon")
};

UENUM(BlueprintType)
enum class EActionState: uint8
{
	EAS_Unoccupied UMETA(DisplayName = "Unoccupied"),
	EAS_Dodging UMETA(DisplayName = "Dodging"),
	EAS_HitReaction UMETA(DisplayName = "HitReaction"),
	EAS_Attacking UMETA(DisplayName = "Attacking"),
	EAS_EquippingWeapon UMETA(DisplayName = "EquippingWeqpon"),
	EAS_Dead UMETA(DisplayName = "Dead")
};

UENUM(BlueprintType)
enum class EDeathPose: uint8
{
	EDP_Death UMETA(DisplayName = "Death")
};

UENUM(BlueprintType)
enum class EEnemyState: uint8
{
	EES_Idle UMETA(DisplayName = "Idle"),
	EES_Dead UMETA(DisplayName = "Dead"),
	EES_Patrolling UMETA(DisplayName = "Patrolling"),
	EES_Chasing UMETA(DisplayName = "Chasing"),
	EES_Attacking UMETA(DisplayName = "Attacking"),
	EES_LockedInAnimation UMETA(DisplayName = "During Animation")
};