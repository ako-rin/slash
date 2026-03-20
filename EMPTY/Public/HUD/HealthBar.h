// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "HealthBar.generated.h"

/**
 * 继承自 UUserWidget 用于显示健康条
 */
UCLASS()
class EMPTY_API UHealthBar : public UUserWidget
{
	GENERATED_BODY()

public:
	// 由于进度条可以设置为变量，因此可以直接引用过来并修改其属性
	// 此处的变量命名必须与蓝图的变量名相同
	UPROPERTY(meta = (BindWidget))
	class UProgressBar* HealthBar;
};
