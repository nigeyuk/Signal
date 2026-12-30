#pragma once

#include "Camera/CameraComponent.h"
#include "SignalOrbit.h"
#include "SignalCameraComponent.generated.h"

class APlayerController;
class UCurveFloat;
/** Attach directly to a character's capsule as its only active camera. */
UCLASS(ClassGroup = Camera, meta = (BlueprintSpawnableComponent, DisplayName = "Signal Camera"))
class SIGNALCAMERA_API USignalCameraComponent : public UCameraComponent
{
	GENERATED_BODY()

public:
	explicit USignalCameraComponent(const FObjectInitializer& ObjectInitializer);
	virtual void GetCameraView(float DeltaTime, FMinimalViewInfo& DesiredView) override;
	virtual void NotifyCameraCut() override;
	virtual void Deactivate() override;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Signal|Framing", meta = (ClampMin = "0", Units = "cm"))
	float OrbitDistance = 300.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Signal|Framing", meta = (Units = "cm"))
	float PivotHeight = 50.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Signal|Framing", meta = (ClampMin = "0", Units = "cm"))
	float ShoulderOffset = 45.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Signal|Framing", meta = (ClampMin = "0", Units = "s"))
	float ShoulderBlendTime = 0.25f;

	/** Horizontal speed below which the camera returns to its idle framing. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Signal|Speed Effects", meta = (ClampMin = "0", Units = "cm/s"))
	float MinEffectSpeed = 10.0f;

	/** Horizontal speed at which the movement effects reach full strength. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Signal|Speed Effects", meta = (ClampMin = "0", Units = "cm/s"))
	float FullEffectSpeed = 200.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Signal|Speed Effects")
	bool bModifyCameraDistance = true;

	/** Extra distance relative to the base orbit at the start of the speed range. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Signal|Speed Effects", meta = (EditCondition = "bModifyCameraDistance", Units = "cm"))
	float MinSpeedDistanceOffset = 0.0f;

	/** Extra distance relative to the base orbit at full effect speed. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Signal|Speed Effects", meta = (EditCondition = "bModifyCameraDistance", Units = "cm"))
	float MaxSpeedDistanceOffset = 60.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Signal|Speed Effects", meta = (EditCondition = "bModifyCameraDistance", ClampMin = "0"))
	float SpeedDistanceInterpRate = 8.0f;

	/** Optional curve mapping normalised speed (0-1) to distance blend weight (0-1). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Signal|Speed Effects", meta = (EditCondition = "bModifyCameraDistance"))
	TObjectPtr<UCurveFloat> SpeedDistanceCurve;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Signal|Speed Effects")
	bool bModifyFOV = true;

	/** Offset relative to the idle FOV at the start of the speed range. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Signal|Speed Effects", meta = (EditCondition = "bModifyFOV", Units = "deg"))
	float MinSpeedFOVOffset = 0.0f;

	/** Target horizontal FOV at full effect speed, before other camera modifiers. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Signal|Speed Effects", meta = (EditCondition = "bModifyFOV", ClampMin = "5", ClampMax = "170", Units = "deg"))
	float MovingFOV = 100.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Signal|Speed Effects", meta = (EditCondition = "bModifyFOV", ClampMin = "0"))
	float SpeedFOVInterpRate = 8.0f;

	/** Optional curve mapping normalised speed (0-1) to FOV blend weight (0-1). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Signal|Speed Effects", meta = (EditCondition = "bModifyFOV"))
	TObjectPtr<UCurveFloat> SpeedFOVCurve;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Signal|Collision", meta = (ClampMin = "1", Units = "cm"))
	float ProbeRadius = 12.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Signal|Collision", meta = (ClampMin = "0", Units = "cm"))
	float Clearance = 2.0f;

	/** Recovery rate in inverse seconds. Zero restores the full safe distance immediately. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Signal|Collision", meta = (ClampMin = "0"))
	float RecoveryRate = 10.0f;

	/** Fade tagged occluders on the Visibility channel, independently of camera collision. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Signal|Dithering")
	bool bEnableDithering = false;

	/** Match any of these actor tags. An empty list disables world-object fading. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Signal|Dithering", meta = (EditCondition = "bEnableDithering"))
	TArray<FName> DitherTags;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Signal|Dithering", meta = (ClampMin = "0", ClampMax = "1", EditCondition = "bEnableDithering"))
	float DitherMinOpacity = 0.15f;

	/** Opacity units per second. Zero applies the target immediately. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Signal|Dithering", meta = (ClampMin = "0", EditCondition = "bEnableDithering"))
	float DitherSpeed = 4.0f;

	/** Radius of the separate visibility sweep between the pivot and actual camera. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Signal|Dithering", meta = (ClampMin = "0", Units = "cm", EditCondition = "bEnableDithering"))
	float DitherSweepRadius = 12.0f;

	/** Near-camera detection radius, also used for character mesh bounds. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Signal|Dithering", meta = (ClampMin = "0", Units = "cm", EditCondition = "bEnableDithering"))
	float DitherOverlapRadius = 30.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Signal|Dithering", meta = (EditCondition = "bEnableDithering"))
	bool bDitherOwner = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Signal|Dithering", meta = (EditCondition = "bEnableDithering && bDitherOwner"))
	bool bDitherAttachedActors = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Signal|Dithering", meta = (EditCondition = "bEnableDithering && bDitherOwner && bDitherAttachedActors"))
	TArray<TSubclassOf<AActor>> OwnerDitherAttachedActorIgnoreClasses;

	/** Exclude these component classes from proximity tests, not from the resulting fade. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Signal|Dithering", meta = (EditCondition = "bEnableDithering && bDitherOwner"))
	TArray<TSubclassOf<UPrimitiveComponent>> OwnerDitherBoundsIgnoreComponentClasses;

	/** Immediately restore all material slots this camera is fading. */
	UFUNCTION(BlueprintCallable, Category = "Signal|Dithering")
	void ResetDithering();

	/** Show the visibility path and the number of matched actors and material slots. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Signal|Debug")
	bool bShowDithering = false;

	/** Draw a thin green sweep line and the probe radius in cm. Development builds only. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Signal|Debug", meta = (DisplayName = "Show Probe Radius"))
	bool bShowProbeRadius = false;

	/** Show the configured gap, sweep result and applied clearance in amber. Development builds only. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Signal|Debug", meta = (DisplayName = "Show Probe Clearance"))
	bool bShowProbeClearance = false;

	/** Boolean action bound on Started. Change the key in the mapping context, or set this to None for manual swaps. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Signal|Input")
	TObjectPtr<class UInputAction> SwapShoulderAction;

	UFUNCTION(BlueprintCallable, Category = "Signal|Camera")
	void SwapShoulder();

	/** Call after a scripted teleport or an instant view change. */
	UFUNCTION(BlueprintCallable, Category = "Signal|Camera")
	void ResetCameraHistory();

protected:
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
	virtual void OnUnregister() override;
	virtual void OnUpdateTransform(EUpdateTransformFlags UpdateTransformFlags, ETeleportType Teleport) override;

private:
	void UpdateShoulderBinding(class UEnhancedInputComponent* Input);
	void UpdateDithering(const FVector& Pivot, const FVector& Lens, double Seconds);
	TSharedPtr<struct FSignalDitherState> DitherState;

	UPROPERTY(Transient)
	FMinimalViewInfo CachedView;

	TWeakObjectPtr<APlayerController> LastController;
	TWeakObjectPtr<UEnhancedInputComponent> ShoulderInput;
	uint32 ShoulderBindingHandle = 0;
	SignalCamera::FShoulderBlend Shoulder;
	uint64 LastFrame = 0;
	double LensDistance = 0.0;
	double LastRequestedDistance = 0.0;
	double SpeedDistanceOffset = 0.0;
	double SpeedFOVOffset = 0.0;
	bool bHasView = false;
	bool bRightShoulder = true;
};
