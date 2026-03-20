// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "PickupInterface.generated.h"

// This class does not need to be modified.
UINTERFACE(MinimalAPI)
class UPickupInterface : public UInterface
{
	GENERATED_BODY()
};

/**
 * 
 */
class EMPTY_API IPickupInterface
{
	GENERATED_BODY()

public:
	
	UFUNCTION(BlueprintNativeEvent)
	void SetOverlappingItem(class AItem* Itenm);

	UFUNCTION(BlueprintNativeEvent)
	void AddSouls(class ASoul* Soul);
	
	UFUNCTION(BlueprintNativeEvent)
	void AddGold(class ATreasure* Treasure);

	// Add interface functions to this class. This is the class that will be inherited to implement this interface.
public:
};
