// Fill out your copyright notice in the Description page of Project Settings.


#include "HUD/HealthBarComponent.h"
#include "Components/ProgressBar.h"
#include "HUD/HealthBar.h"

void UHealthBarComponent::SetHealthPercent(float Percent)
{

	// Cast 会不断溯源父类直到找到需要转换的类型
	// 如果每次设置健康条都进行转换，可能是个代价很高的操作
	// 因此可以定义一个成员变量来存储 HealthBar ，来避免频繁转换
	// UHealthBarComponent 可以在属性中自己选定那个控件，GetUserWidgetObject 就是返回选择的控件变量
	// 因此也不用 PROPERTY 来开放给蓝图进行绑定，因为这个组件默认可以自己选择
	if (HealthBarWidget == nullptr)
	{
		HealthBarWidget = Cast<UHealthBar>(GetUserWidgetObject());
		UE_LOG(LogTemp, Warning, TEXT("Widget Name: %s"), *HealthBarWidget->GetName());	}
	
	if (HealthBarWidget && HealthBarWidget->HealthBar)
	{
		// HealthBarWidget 是 Widget 的 C++ 类，用来绑定蓝图的 HealthBar
		// HealthBar 就是其用于绑定的变量
		HealthBarWidget->HealthBar->SetPercent(Percent);
	}
}
