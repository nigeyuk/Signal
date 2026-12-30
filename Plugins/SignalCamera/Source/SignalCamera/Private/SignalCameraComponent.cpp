#include "SignalCameraComponent.h"

#include "Camera/PlayerCameraManager.h"
#include "CollisionQueryParams.h"
#include "CollisionShape.h"
#include "Components/CapsuleComponent.h"
#include "CoreGlobals.h"
#include "Curves/CurveFloat.h"
#include "DrawDebugHelpers.h"
#include "Engine/HitResult.h"
#include "Engine/World.h"
#include "EnhancedInputComponent.h"
#include "GameFramework/Character.h"
#include "GameFramework/PlayerController.h"
#include "InputAction.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	double MovementOffset(double Speed, double Minimum, double Weight, const UCurveFloat* Curve,
		double MinOffset, double MaxOffset)
	{
		if (Speed <= 0.0 || Speed < Minimum)
		{
			return 0.0;
		}
		const double Alpha = Curve ? FMath::Clamp(Curve->GetFloatValue(static_cast<float>(Weight)), 0.0f, 1.0f) : Weight;
		return FMath::Lerp(MinOffset, MaxOffset, Alpha);
	}
}

#if ENABLE_DRAW_DEBUG && !UE_BUILD_SHIPPING
namespace
{
	void DrawProbeDebug(const UWorld* World, const USignalCameraComponent& Camera, const FVector& Pivot,
		const FVector& Offset, const FRotator& Look, const FHitResult& Hit, float Radius, double SafeDistance)
	{
		const FVector Direction = Offset.GetSafeNormal();
		const double ContactDistance = SignalCamera::SafeDistance(Offset.Size(), Hit.bBlockingHit,
			Hit.bStartPenetrating, Hit.Time, 0.0);
		const FVector ProbeEnd = Pivot + Direction * ContactDistance;
		const FVector Label = Pivot + Look.RotateVector(FVector(0.0, 20.0, 0.0));

		if (Camera.bShowProbeRadius)
		{
			DrawDebugLine(World, Pivot, ProbeEnd, FColor::Green, false, 0.0f, SDPG_Foreground);
			DrawDebugString(World, Label + Look.RotateVector(FVector(0.0, 0.0, 18.0)),
				FString::Printf(TEXT("Probe radius: %.1f cm"), Radius), nullptr, FColor::Green, 0.0f, true);
		}

		if (Camera.bShowProbeClearance)
		{
			const FColor Amber(255, 180, 0);
			const double Applied = ContactDistance - SafeDistance;
			if (Hit.bBlockingHit && !Hit.bStartPenetrating && Applied > 0.0)
			{
				// Measure to the collision limit, not the lens, which may still be recovering.
				const FVector SafeEnd = Pivot + Direction * SafeDistance;
				DrawDebugLine(World, ProbeEnd, SafeEnd, Amber, false, 0.0f, SDPG_Foreground, 2.0f);
				DrawDebugPoint(World, ProbeEnd, 5.0f, Amber, false, 0.0f, SDPG_Foreground);
				DrawDebugPoint(World, SafeEnd, 5.0f, Amber, false, 0.0f, SDPG_Foreground);
			}
			const TCHAR* State = Hit.bStartPenetrating ? TEXT("start overlap")
				: Hit.bBlockingHit ? TEXT("hit") : TEXT("clear");
			const FString Text = FString::Printf(TEXT("Clearance: %.1f cm set | %s | %.1f cm applied"),
				Camera.Clearance, State, Applied);
			DrawDebugString(World, Label, Text, nullptr, Amber, 0.0f, true);
		}
	}
}
#endif

USignalCameraComponent::USignalCameraComponent(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	// The solver reads control rotation itself, without applying input a second time.
	bUsePawnControlRotation = false;
	bLockToHmd = false;
	FieldOfView = 90.0f;
	static ConstructorHelpers::FObjectFinderOptional<UInputAction> DefaultAction(
		TEXT("/Game/Input/Actions/IA_SwapShoulder.IA_SwapShoulder"), LOAD_NoWarn);
	SwapShoulderAction = DefaultAction.Get();
	DitherTags.Add(TEXT("Dither"));
	// The camera may stop being queried when the view target switches without a cut.
	PrimaryComponentTick.bCanEverTick = true;
}

void USignalCameraComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	// Possession can create or replace the pawn's input component after the camera registers.
	const ACharacter* Character = Cast<ACharacter>(GetOwner());
	const APlayerController* Controller = Character ? Character->GetController<APlayerController>() : nullptr;
	const bool bCanBind = IsActive() && SwapShoulderAction && Controller &&
		Controller->IsLocalPlayerController() && Controller->GetViewTarget() == Character;
	UpdateShoulderBinding(bCanBind ? Cast<UEnhancedInputComponent>(Character->InputComponent) : nullptr);

	if (DitherState && (!bEnableDithering || !LastController.IsValid() ||
		LastController->GetViewTarget() != GetOwner() || GFrameCounter > LastFrame + 1))
	{
		ResetDithering();
	}
}

void USignalCameraComponent::UpdateShoulderBinding(UEnhancedInputComponent* Input)
{
	UEnhancedInputComponent* Previous = ShoulderInput.Get();
	if (Previous == Input)
	{
		return;
	}
	if (Previous)
	{
		Previous->RemoveBindingByHandle(ShoulderBindingHandle);
	}
	ShoulderInput = Input;
	ShoulderBindingHandle = Input ? Input->BindAction(SwapShoulderAction.Get(), ETriggerEvent::Started,
		this, &USignalCameraComponent::SwapShoulder).GetHandle() : 0;
}

void USignalCameraComponent::SwapShoulder()
{
	bRightShoulder = !bRightShoulder;
}

void USignalCameraComponent::ResetCameraHistory()
{
	ResetDithering();
	bHasView = false;
	LastController.Reset();
}

void USignalCameraComponent::NotifyCameraCut()
{
	ResetCameraHistory();
	Super::NotifyCameraCut();
}

void USignalCameraComponent::Deactivate()
{
	UpdateShoulderBinding(nullptr);
	ResetCameraHistory();
	Super::Deactivate();
}

void USignalCameraComponent::OnUnregister()
{
	UpdateShoulderBinding(nullptr);
	ResetCameraHistory();
	Super::OnUnregister();
}

void USignalCameraComponent::OnUpdateTransform(EUpdateTransformFlags UpdateTransformFlags, ETeleportType Teleport)
{
	if (Teleport != ETeleportType::None)
	{
		ResetCameraHistory();
	}
	Super::OnUpdateTransform(UpdateTransformFlags, Teleport);
}

void USignalCameraComponent::GetCameraView(float DeltaTime, FMinimalViewInfo& DesiredView)
{
	const ACharacter* Character = Cast<ACharacter>(GetOwner());
	APlayerController* Controller = Character ? Character->GetController<APlayerController>() : nullptr;
	UWorld* World = GetWorld();
	if (!IsActive() || !World || World->GetNetMode() == NM_DedicatedServer ||
		!Controller || !Controller->IsLocalPlayerController() || Controller->GetViewTarget() != Character ||
		!Character->GetCapsuleComponent())
	{
		ResetCameraHistory();
		Super::GetCameraView(DeltaTime, DesiredView);
		return;
	}

	// The camera manager may request the same view more than once. Never advance the blend twice.
	if (bHasView && LastController.Get() == Controller && LastFrame == GFrameCounter)
	{
		DesiredView = CachedView;
		return;
	}

	const bool bReset = !bHasView || LastController.Get() != Controller || LastFrame + 1 != GFrameCounter ||
		(Controller->PlayerCameraManager && Controller->PlayerCameraManager->bGameCameraCutThisFrame);
	const double Seconds = FMath::Max(DeltaTime, 0.0f);
	const FRotator Look = Controller->GetControlRotation();
	const FVector Pivot = Character->GetCapsuleComponent()->GetComponentLocation() + FVector(0.0, 0.0, PivotHeight);
	const double Side = Shoulder.Advance(bRightShoulder ? ShoulderOffset : -ShoulderOffset, ShoulderBlendTime, Seconds, bReset);
	const double Speed = Character->GetVelocity().Size2D();
	const double Minimum = FMath::Max(MinEffectSpeed, 0.0f);
	const double Weight = SignalCamera::SpeedWeight(Speed, Minimum, FullEffectSpeed);
	const double DistanceTarget = bModifyCameraDistance
		? MovementOffset(Speed, Minimum, Weight, SpeedDistanceCurve, MinSpeedDistanceOffset, MaxSpeedDistanceOffset)
		: 0.0;
	const double FOVTarget = bModifyFOV
		? MovementOffset(Speed, Minimum, Weight, SpeedFOVCurve, MinSpeedFOVOffset, MovingFOV - FieldOfView)
		: 0.0;
	SpeedDistanceOffset = SignalCamera::SpeedOffset(SpeedDistanceOffset, DistanceTarget, SpeedDistanceInterpRate, Seconds, bReset);
	SpeedFOVOffset = SignalCamera::SpeedOffset(SpeedFOVOffset, FOVTarget, SpeedFOVInterpRate, Seconds, bReset);
	const double Distance = FMath::Max(0.0, OrbitDistance + SpeedDistanceOffset);
	const FVector Offset = Look.RotateVector(FVector(-Distance, Side, 0.0));
	const double Requested = Offset.Size();
	const float Radius = FMath::Max(ProbeRadius, 1.0f);

	FHitResult Hit;
	if (Requested > UE_KINDA_SMALL_NUMBER)
	{
		const FCollisionQueryParams Params(SCENE_QUERY_STAT(SignalCamera), false, Character);
		World->SweepSingleByChannel(Hit, Pivot, Pivot + Offset, FQuat::Identity, ECC_Camera,
			FCollisionShape::MakeSphere(Radius), Params);
	}

	const double Safe = SignalCamera::SafeDistance(Requested, Hit.bBlockingHit, Hit.bStartPenetrating, Hit.Time,
		FMath::Max(Clearance, 0.0f));
#if ENABLE_DRAW_DEBUG && !UE_BUILD_SHIPPING
	if (bShowProbeRadius || bShowProbeClearance)
	{
		DrawProbeDebug(World, *this, Pivot, Offset, Look, Hit, Radius, Safe);
	}
#endif
	LensDistance = bReset ? Safe : SignalCamera::ResolveLensDistance(LensDistance, LastRequestedDistance, Safe, RecoveryRate, Seconds);
	LastRequestedDistance = Requested;
	const FVector Lens = Pivot + Offset.GetSafeNormal() * LensDistance;
	SetWorldLocationAndRotation(Lens, Look);
	Super::GetCameraView(DeltaTime, DesiredView);
	if (SpeedFOVOffset != 0.0 && DesiredView.ProjectionMode == ECameraProjectionMode::Perspective)
	{
		DesiredView.FOV = FMath::Clamp(DesiredView.FOV + static_cast<float>(SpeedFOVOffset), 5.0f, 170.0f);
		if (!DesiredView.bUseFirstPersonParameters)
		{
			DesiredView.FirstPersonFOV = DesiredView.FOV;
		}
	}
	UpdateDithering(Pivot, DesiredView.Location, Seconds);
	CachedView = DesiredView;
	LastController = Controller;
	LastFrame = GFrameCounter;
	bHasView = true;
}
