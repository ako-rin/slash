// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Items/Item.h"
#include "Soul.generated.h"

/**
 * 
 */
UCLASS()
class EMPTY_API ASoul : public AItem
{
	GENERATED_BODY()

protected:
	virtual void OnSphereBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult) override;

private:

	UPROPERTY(EditAnywhere, Category = "Soul Propertity")
	int32 Souls;

public:
	FORCEINLINE int32 GetSouls() const {return Souls;}
	FORCEINLINE void SetSouls(const int32& AmountOfSouls ) {Souls = AmountOfSouls;}

	virtual void Tick(float DeltaSeconds) override;
	virtual void BeginPlay() override;
};
