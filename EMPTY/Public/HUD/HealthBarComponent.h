// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/WidgetComponent.h"
#include "HealthBarComponent.generated.h"

/**
 * 用来控制 HealthBar 用户组件
 * HealthBar - 显示
 * HealthBarComponent - 实现功能
 * =
 * UerWidget - 显示
 * Controller - 实现功能
 */
UCLASS()
class EMPTY_API UHealthBarComponent : public UWidgetComponent
{
	GENERATED_BODY()

public:
	void SetHealthPercent(float Percent);

private:
	class UHealthBar* HealthBarWidget;
	
};
