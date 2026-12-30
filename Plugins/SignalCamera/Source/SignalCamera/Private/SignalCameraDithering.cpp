#include "SignalCameraComponent.h"

#include "CollisionQueryParams.h"
#include "CollisionShape.h"
#include "Components/MeshComponent.h"
#include "DrawDebugHelpers.h"
#include "Engine/OverlapResult.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/StrongObjectPtr.h"

namespace
{
	const FName DitherParameter(TEXT("SignalDitherOpacity"));

	struct FDitherSlot
	{
		TWeakObjectPtr<UMeshComponent> Mesh;
		TWeakObjectPtr<UMaterialInstanceDynamic> Instance;
		TStrongObjectPtr<UMaterialInterface> OriginalOverride;
		int32 Index = INDEX_NONE;
		float OriginalOpacity = 1.0f;

		bool IsCurrent() const
		{
			return Mesh.IsValid() && Instance.IsValid() && Mesh->GetMaterial(Index) == Instance.Get();
		}

		void Restore() const
		{
			if (IsCurrent())
			{
				// Null restores the mesh asset's default rather than pinning an implicit override.
				Mesh->SetMaterial(Index, OriginalOverride.Get());
			}
		}
	};

	struct FDitherActor
	{
		TArray<FDitherSlot> Slots;
		float Opacity = 1.0f;

		void Capture(AActor& Actor)
		{
			TInlineComponentArray<UMeshComponent*> Meshes(&Actor);
			for (UMeshComponent* Mesh : Meshes)
			{
				if (!IsValid(Mesh) || !Mesh->IsRegistered())
				{
					continue;
				}
				for (int32 Index = 0; Index < Mesh->GetNumMaterials(); ++Index)
				{
					UMaterialInterface* Material = Mesh->GetMaterial(Index);
					float OriginalOpacity = 1.0f;
					if (!IsValid(Material) || Material->GetBlendMode() != BLEND_Masked ||
						!Material->GetScalarParameterValue(DitherParameter, OriginalOpacity))
					{
						continue;
					}

					// Never mutate a shared material. UE cannot use a dynamic instance as a parent.
					UMaterialInstanceDynamic* Existing = Cast<UMaterialInstanceDynamic>(Material);
					UMaterialInterface* Parent = Existing ? Existing->Parent.Get() : Material;
					if (!IsValid(Parent))
					{
						continue;
					}
					UMaterialInstanceDynamic* Instance = UMaterialInstanceDynamic::Create(Parent, Mesh);
					if (!Instance)
					{
						continue;
					}
					if (Existing)
					{
						Instance->CopyParameterOverrides(Existing);
					}
					FDitherSlot& Slot = Slots.AddDefaulted_GetRef();
					Slot.Mesh = Mesh;
					Slot.Index = Index;
					Slot.Instance = Instance;
					Slot.OriginalOpacity = OriginalOpacity;
					if (Mesh->OverrideMaterials.IsValidIndex(Index))
					{
						Slot.OriginalOverride.Reset(Mesh->OverrideMaterials[Index].Get());
					}
					Mesh->SetMaterial(Index, Instance);
				}
			}
		}

		void Restore() const
		{
			for (const FDitherSlot& Slot : Slots)
			{
				Slot.Restore();
			}
		}
	};

	template<typename T>
	bool IsExcluded(const T& Object, const TArray<TSubclassOf<T>>& Classes)
	{
		for (const TSubclassOf<T>& Class : Classes)
		{
			if (Class && Object.IsA(Class))
			{
				return true;
			}
		}
		return false;
	}

	bool IsNearMesh(const USignalCameraComponent& Camera, AActor& Actor, const FVector& Lens, double Radius)
	{
		TInlineComponentArray<UMeshComponent*> Meshes(&Actor);
		for (const UMeshComponent* Mesh : Meshes)
		{
			if (IsValid(Mesh) && Mesh->IsRegistered() && Mesh->IsVisible() &&
				!IsExcluded<UPrimitiveComponent>(*Mesh, Camera.OwnerDitherBoundsIgnoreComponentClasses) &&
				Mesh->Bounds.GetBox().ComputeSquaredDistanceToPoint(Lens) <= FMath::Square(Radius))
			{
				return true;
			}
		}
		return false;
	}

	void FindOccluders(const USignalCameraComponent& Camera, UWorld& World, const FVector& Pivot, const FVector& Lens,
		const TArray<AActor*>& Attached, TSet<AActor*>& Targets)
	{
		if (Camera.DitherTags.IsEmpty())
		{
			return;
		}
		FCollisionQueryParams Query(SCENE_QUERY_STAT(SignalCameraDither), false, Camera.GetOwner());
		Query.AddIgnoredActors(Attached);
		// Ask for touches so the first Visibility blocker does not hide subsequent occluders.
		// The query response is local; no component collision settings are changed.
		const FCollisionResponseParams TouchAll(ECR_Overlap);
		const auto AddTarget = [&](AActor* Actor, const UPrimitiveComponent* Component)
		{
			if (!IsValid(Actor) || Actor->IsHidden() || !IsValid(Component) ||
				Component->GetCollisionResponseToChannel(ECC_Visibility) != ECR_Block ||
				Component->GetCollisionResponseToChannel(ECC_Camera) != ECR_Ignore)
			{
				return;
			}
			for (const FName Tag : Camera.DitherTags)
			{
				if (!Tag.IsNone() && Actor->ActorHasTag(Tag))
				{
					Targets.Add(Actor);
					break;
				}
			}
		};

		if (!Pivot.Equals(Lens))
		{
			TArray<FHitResult> Hits;
			World.SweepMultiByChannel(Hits, Pivot, Lens, FQuat::Identity, ECC_Visibility,
				FCollisionShape::MakeSphere(FMath::Max(0.0f, Camera.DitherSweepRadius)), Query, TouchAll);
			for (const FHitResult& Hit : Hits)
			{
				AddTarget(Hit.GetActor(), Hit.GetComponent());
			}
		}
		if (Camera.DitherOverlapRadius > 0.0f)
		{
			TArray<FOverlapResult> Overlaps;
			World.OverlapMultiByChannel(Overlaps, Lens, FQuat::Identity, ECC_Visibility,
				FCollisionShape::MakeSphere(Camera.DitherOverlapRadius), Query, TouchAll);
			for (const FOverlapResult& Overlap : Overlaps)
			{
				AddTarget(Overlap.GetActor(), Overlap.GetComponent());
			}
		}
	}
}

struct FSignalDitherState
{
	TMap<TWeakObjectPtr<AActor>, FDitherActor> Actors;
};

void USignalCameraComponent::ResetDithering()
{
	if (DitherState)
	{
		for (const auto& Entry : DitherState->Actors)
		{
			Entry.Value.Restore();
		}
		DitherState.Reset();
	}
}

void USignalCameraComponent::UpdateDithering(const FVector& Pivot, const FVector& Lens, double Seconds)
{
	UWorld* World = GetWorld();
	AActor* Owner = GetOwner();
	if (!bEnableDithering || !World || !IsValid(Owner) || DitherMinOpacity >= 1.0f)
	{
		ResetDithering();
		return;
	}

	TArray<AActor*> Attached;
	Owner->GetAttachedActors(Attached, true, true);
	TSet<AActor*> Targets;
	FindOccluders(*this, *World, Pivot, Lens, Attached, Targets);
	if (bDitherOwner)
	{
		TArray<AActor*> Group;
		Group.Add(Owner);
		if (bDitherAttachedActors)
		{
			for (AActor* Actor : Attached)
			{
				if (IsValid(Actor) && !IsExcluded(*Actor, OwnerDitherAttachedActorIgnoreClasses))
				{
					Group.Add(Actor);
				}
			}
		}
		for (AActor* Actor : Group)
		{
			if (IsNearMesh(*this, *Actor, Lens, FMath::Max(0.0f, DitherOverlapRadius)))
			{
				for (AActor* Member : Group)
				{
					Targets.Add(Member);
				}
				break;
			}
		}
	}

	if (!Targets.IsEmpty() && !DitherState)
	{
		DitherState = MakeShared<FSignalDitherState>();
	}
#if ENABLE_DRAW_DEBUG && !UE_BUILD_SHIPPING
	int32 ActiveSlots = 0;
#endif
	if (DitherState)
	{
		for (AActor* Actor : Targets)
		{
			if (!DitherState->Actors.Contains(Actor))
			{
				DitherState->Actors.Add(Actor).Capture(*Actor);
			}
		}
		for (auto It = DitherState->Actors.CreateIterator(); It; ++It)
		{
			FDitherActor& Entry = It.Value();
			AActor* Actor = It.Key().Get();
			const bool bOccluding = Actor && Targets.Contains(Actor);
			const float Target = bOccluding ? FMath::Clamp(DitherMinOpacity, 0.0f, 1.0f) : 1.0f;
			const float Next = SignalCamera::DitherOpacity(Entry.Opacity, Target, DitherSpeed, Seconds);
			if (!Actor || (!bOccluding && Next >= 1.0f))
			{
				Entry.Restore();
				It.RemoveCurrent();
				continue;
			}
			Entry.Slots.RemoveAll([](const FDitherSlot& Slot) { return !Slot.IsCurrent(); });
			if (Next != Entry.Opacity)
			{
				for (const FDitherSlot& Slot : Entry.Slots)
				{
					// The slider specifies actual opacity, not a multiplier on the authored value.
					Slot.Instance->SetScalarParameterValue(DitherParameter, FMath::Min(Slot.OriginalOpacity, Next));
				}
				Entry.Opacity = Next;
			}
#if ENABLE_DRAW_DEBUG && !UE_BUILD_SHIPPING
			ActiveSlots += Entry.Slots.Num();
#endif
		}
		if (DitherState->Actors.IsEmpty())
		{
			DitherState.Reset();
		}
	}

#if ENABLE_DRAW_DEBUG && !UE_BUILD_SHIPPING
	if (bShowDithering)
	{
		const FColor Color = FColor::Magenta;
		DrawDebugLine(World, Pivot, Lens, Color, false, 0.0f, SDPG_Foreground);
		if (DitherOverlapRadius > 0.0f)
		{
			DrawDebugSphere(World, Lens, DitherOverlapRadius, 16, Color, false, 0.0f, SDPG_Foreground);
		}
		DrawDebugString(World, Pivot + FVector(0.0, 0.0, 40.0),
			FString::Printf(TEXT("Dither: %d targets | %d active slots"), Targets.Num(), ActiveSlots),
			nullptr, Color, 0.0f, true);
	}
#endif
}
