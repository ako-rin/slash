// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "HitInterface.generated.h"

// This class does not need to be modified.
UINTERFACE(MinimalAPI)
class UHitInterface : public UInterface
{
	GENERATED_BODY()
};

/**
 * 
 */
class EMPTY_API IHitInterface
{
	GENERATED_BODY()

	// Add interface functions to this class. This is the class that will be inherited to implement this interface.
public:

	// 如果设置成蓝图事件那就无法调用 CPP 上定义的功能
	// 可以使用 BlueprintNativeEvent ，既能在 CPP 上实现功能也能在蓝图上实现所需的功能
	// BlueprintNativeEvent 会自动创建虚拟的函数，实现这个接口函数需要用: GetHit_Implementation （自动就有）
	// 这样就有两种版本的 GetHit ，一个是 CPP 的，另一个是蓝图的。
	// 引擎一般会优先调用蓝图实现的 GetHit, 如果蓝图没有实现则调用 CPP 的实现。
	// 可以在蓝图中调用 CPP 的实现，这样就能让 CPP 的功能也起作用，蓝图中可以点击调用 “父函数” 来获取到 CPP 的实现
	UFUNCTION(BlueprintNativeEvent)
	void GetHit(const FVector& ImpactPoint, const AActor* Hitter);
};
