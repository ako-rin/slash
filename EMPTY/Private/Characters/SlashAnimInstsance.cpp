// Fill out your copyright notice in the Description page of Project Settings.
// 在编写动画类时，最好先关闭 UE 编辑器，防止变量访问到野指针

#include "Characters/SlashAnimInstsance.h"
#include "Characters/SlashCharacter.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/KismetMathLibrary.h"

void USlashAnimInstsance::NativeInitializeAnimation()
{
	Super::NativeInitializeAnimation();

	// 类型转换，将 Pawn 类型转换为 ASlashCharacter
	// 父类指针指向子类时，需要进行转换 
	// 虽然说父类指针可以直接指向子类，但是不能再用子类的特有功能及变量
	// Cast 做的事就是探明后半部分的地址是属于 ASlashCharacter 的
 	SlashCharacter = Cast<ASlashCharacter>(TryGetPawnOwner());
	if (SlashCharacter)
	{
		// 获取移动组件的指针
		SlashCharacterMovement = SlashCharacter->GetCharacterMovement();
	}
}

void USlashAnimInstsance::NativeUpdateAnimation(float DeltaSeconds)
{
	Super::NativeUpdateAnimation(DeltaSeconds);
	if (SlashCharacterMovement)
	{
		// SlashCharacterMovement->Velocity 获取速度向量
		// UKismetMathLibrary 是一个静态类可以直接调用不用创建实例
		// VSizeXY 是返回 X-Y 平面下投影向量的模长
		GroundSpeed = UKismetMathLibrary::VSizeXY(SlashCharacterMovement->Velocity);
		IsFalling = SlashCharacterMovement->IsFalling();
		CharacterState = SlashCharacter->GetCharacterState();
		ActionState = SlashCharacter->GetActionState();
		
	}
	
}

// 可以直接定义通知函数，将通知函数设置为反射系统可见
// void USlashAnimInstsance::AnimNotify_AttackEnd()
// {
// 	if (SlashCharacter)
// 	{
// 		SlashCharacter->AttackEnd();		
// 	}
// }
