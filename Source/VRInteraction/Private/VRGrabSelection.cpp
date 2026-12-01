#include "VRGrabSelection.h"
#include "Components/PrimitiveComponent.h"
#include "GameFramework/Actor.h"

TArray<UActorComponent*> UVRGrabSelection::GetGrabComponentsForHit(UPrimitiveComponent* HitComponent,
    TSubclassOf<UActorComponent> ComponentClass)
{
    if (!IsValid(HitComponent) || !IsValid(HitComponent->GetOwner()) || !ComponentClass) return {};
    TArray<UActorComponent*> Candidates;
    HitComponent->GetOwner()->GetComponents(ComponentClass, Candidates);
    // A result actor can contain independent path/object collision and grab pairs.
    // Their grab pivots need not be near their fitted, offset collision geometry,
    // especially after scaling. Do not select a sibling view just because its pivot
    // is closer to the hand than the pivot of the component actually hit.
    for (const USceneComponent* Branch = HitComponent; Branch; Branch = Branch->GetAttachParent())
    {
        TArray<UActorComponent*> Matching;
        for (auto* Candidate : Candidates)
            if (auto* Scene = Cast<USceneComponent>(Candidate); IsValid(Scene) &&
                (Scene == Branch || Scene->IsAttachedTo(Branch))) Matching.Add(Scene);
        if (!Matching.IsEmpty()) return Matching;
    }
    // Retain legacy support for actors whose interaction components are unattached.
    return Candidates;
}
