#include "VRGrabSelection.h"
#include "Components/PrimitiveComponent.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "Engine/OverlapResult.h"
#include "CollisionQueryParams.h"

USceneComponent* UVRGrabSelection::ResolveGrabComponent(UPrimitiveComponent* Collider, UClass* GrabClass)
{
    // Use the same nearest-branch ownership for overlaps and explicit trace hits.
    // This also supports a grab on the collider itself or below an intermediate
    // scene component, plus the prototype's legacy unattached-component fallback.
    auto Candidates = GetGrabComponentsForHit(Collider, GrabClass);
    USceneComponent* Best = nullptr;
    for (auto* Candidate : Candidates)
        if (auto* Scene = Cast<USceneComponent>(Candidate); IsValid(Scene) &&
            (!Best || Scene->GetPathName() < Best->GetPathName())) Best = Scene;
    return Best;
}

USceneComponent* UVRGrabSelection::FindGrabComponentNearGrip(UPrimitiveComponent* Grip, float Radius,
    TSubclassOf<USceneComponent> GrabComponentClass, USceneComponent* Fallback)
{
    if (!IsValid(Grip) || !Grip->GetWorld() || !GrabComponentClass || !FMath::IsFinite(Radius) || Radius <= 0)
        return Fallback;
    const FVector Position = Grip->GetComponentLocation();
    TArray<FOverlapResult> Overlaps;
    FCollisionQueryParams Params(SCENE_QUERY_STAT(VRGrabSelection), false, Grip->GetOwner());
    Grip->GetWorld()->OverlapMultiByObjectType(Overlaps, Position, FQuat::Identity,
        FCollisionObjectQueryParams(ECC_PhysicsBody), FCollisionShape::MakeSphere(Radius), Params);
    USceneComponent* Best = nullptr;
    double BestDistance = TNumericLimits<double>::Max();
    double BestCenterDistance = TNumericLimits<double>::Max();
    for (const FOverlapResult& Overlap : Overlaps)
    {
        UPrimitiveComponent* Collider = Overlap.GetComponent();
        USceneComponent* Grab = ResolveGrabComponent(Collider, GrabComponentClass);
        if (!Grab) continue;
        FVector ClosestPoint;
        const double Distance = Collider->GetClosestPointOnCollision(Position, ClosestPoint);
        if (Distance < 0 || Distance > Radius) continue;
        // Physics reports zero for points inside a shape. Use geometry centers only to
        // break ties between overlapping shapes, never the independent grab pivots.
        const double CenterDistance = FVector::DistSquared(Position, Collider->Bounds.Origin);
        if (Distance < BestDistance || (Distance == BestDistance &&
            (CenterDistance < BestCenterDistance || (CenterDistance == BestCenterDistance &&
                (!Best || Grab->GetPathName() < Best->GetPathName())))))
        {
            Best = Grab;
            BestDistance = Distance;
            BestCenterDistance = CenterDistance;
        }
    }
    return Best ? Best : Fallback;
}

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
