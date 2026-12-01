#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "VRGrabSelection.generated.h"

class UPrimitiveComponent;

/** Resolve interaction ownership from the physical component hit by the hand. */
UCLASS()
class VRINTERACTION_API UVRGrabSelection : public UBlueprintFunctionLibrary
{
    GENERATED_BODY()
public:
    /** Prefer the hit component's attachment branch before considering other grabs on its actor. */
    UFUNCTION(BlueprintPure, Category="VR|Grabbing", meta=(DeterminesOutputType="ComponentClass"))
    static TArray<UActorComponent*> GetGrabComponentsForHit(UPrimitiveComponent* HitComponent,
        TSubclassOf<UActorComponent> ComponentClass);
};
