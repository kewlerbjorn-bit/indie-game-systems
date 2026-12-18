
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "HorrorBellGate.generated.h"

class USceneComponent;
class UStaticMeshComponent;
class USoundBase;

UCLASS()
class EXPHORROR_API AHorrorBellGate : public AActor
{
    GENERATED_BODY()

public:
    AHorrorBellGate();

    virtual void BeginPlay() override;
    virtual void Tick(float DeltaTime) override;

    UFUNCTION(BlueprintCallable, Category = "Bell Gate")
    void OpenGate();

    UFUNCTION(BlueprintPure, Category = "Bell Gate")
    bool IsGateOpen() const { return bGateOpen; }

protected:
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
    TObjectPtr<USceneComponent> SceneRoot;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
    TObjectPtr<UStaticMeshComponent> GateMesh;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bell Gate",
        meta = (ClampMin = "10.0"))
    float OpenDistance = 300.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bell Gate",
        meta = (ClampMin = "1.0"))
    float OpenSpeed = 120.0f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bell Gate|Audio")
    TObjectPtr<USoundBase> GateOpeningSound = nullptr;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bell Gate|Audio",
        meta = (ClampMin = "0.0"))
    float GateOpeningSoundVolume = 1.0f;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Bell Gate|State")
    bool bGateOpen = false;

private:
    FVector ClosedRelativeLocation = FVector::ZeroVector;
    bool bIsOpening = false;
};
