#include "SignalOrbit.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSignalCameraCollisionTest, "Signal.Camera.Orbit.Collision",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSignalCameraCollisionTest::RunTest(const FString& Parameters)
{
	using namespace SignalCamera;
	const double Blocked = SafeDistance(300.0, true, false, 0.6, 2.0);
	TestEqual(TEXT("Clearance from first safe sphere centre"), Blocked, 178.0);
	TestEqual(TEXT("Initial penetration stops at pivot"), SafeDistance(300.0, true, true, 0.6, 2.0), 0.0);
	TestEqual(TEXT("Zero-length path"), SafeDistance(0.0, false, false, 1.0, 2.0), 0.0);
	TestEqual(TEXT("Clear path"), SafeDistance(300.0, false, false, 1.0, 2.0), 300.0);
	const auto AppliedGap = [](bool bHit, bool bOverlap, double Time)
	{
		const double Contact = SafeDistance(300.0, bHit, bOverlap, Time, 0.0);
		return Contact - SafeDistance(300.0, bHit, bOverlap, Time, 5.0);
	};
	TestEqual(TEXT("Clear sweep reserves no gap"), AppliedGap(false, false, 1.0), 0.0);
	TestEqual(TEXT("Wall reserves the full configured gap"), AppliedGap(true, false, 0.6), 5.0);
	TestEqual(TEXT("Gap cannot extend past the pivot"), AppliedGap(true, false, 0.005), 1.5);
	TestEqual(TEXT("Start overlap has no available gap"), AppliedGap(true, true, 0.0), 0.0);
	TestEqual(TEXT("Immediate compression"), RecoverDistance(300.0, Blocked, 10.0, 0.0), Blocked);
	TestEqual(TEXT("Recovery disabled"), RecoverDistance(Blocked, 300.0, 0.0, 0.0), 300.0);

	for (const int32 FPS : {30, 60, 120})
	{
		double Current = Blocked;
		for (int32 Step = 0; Step < FPS / 10; ++Step)
		{
			const double Next = RecoverDistance(Current, 300.0, 10.0, 1.0 / FPS);
			TestTrue(TEXT("Recovery stays within the clear path"), Next > Current && Next <= 300.0);
			Current = Next;
		}
		TestNearlyEqual(TEXT("Distance after 100 ms"), Current, 255.118708177, 1e-6);
		TestEqual(TEXT("Wall returns mid-recovery"), RecoverDistance(Current, 110.0, 10.0, 1.0 / FPS), 110.0);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSignalCameraMovementTest, "Signal.Camera.Orbit.Movement",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSignalCameraMovementTest::RunTest(const FString& Parameters)
{
	using namespace SignalCamera;
	TestEqual(TEXT("Still at zero threshold"), SpeedWeight(0.0, 0.0, 200.0), 0.0);
	TestEqual(TEXT("Below threshold"), SpeedWeight(9.0, 10.0, 200.0), 0.0);
	TestEqual(TEXT("Half speed effect"), SpeedWeight(105.0, 10.0, 200.0), 0.5);
	TestEqual(TEXT("Full effect"), SpeedWeight(200.0, 10.0, 200.0), 1.0);
	TestEqual(TEXT("Running caps the effect"), SpeedWeight(600.0, 10.0, 200.0), 1.0);
	TestEqual(TEXT("Equal thresholds switch immediately"), SpeedWeight(10.0, 10.0, 10.0), 1.0);
	TestEqual(TEXT("Inverted thresholds remain bounded"), SpeedWeight(10.0, 10.0, 5.0), 1.0);
	TestEqual(TEXT("Camera cut seeds moving FOV"), SpeedOffset(0.0, 10.0, 8.0, 0.0, true), 10.0);
	TestEqual(TEXT("Zero rate snaps to idle"), SpeedOffset(10.0, 0.0, 0.0, 0.0, false), 0.0);
	TestEqual(TEXT("Interrupted blend starts from current value"), SpeedOffset(4.0, 0.0, 8.0, 0.0, false), 4.0);

	for (const int32 FPS : {30, 60, 120})
	{
		double Distance = 0.0;
		double FOV = 0.0;
		for (int32 Step = 0; Step < FPS / 2; ++Step)
		{
			Distance = SpeedOffset(Distance, 60.0, 8.0, 1.0 / FPS, false);
			FOV = SpeedOffset(FOV, 10.0, 8.0, 1.0 / FPS, false);
		}
		TestNearlyEqual(TEXT("Pullback after half a second"), Distance, 58.901061667, 1e-6);
		TestNearlyEqual(TEXT("FOV after half a second"), 90.0 + FOV, 99.816843611, 1e-6);
		for (int32 Step = 0; Step < FPS * 2; ++Step)
		{
			Distance = SpeedOffset(Distance, 0.0, 8.0, 1.0 / FPS, false);
			FOV = SpeedOffset(FOV, 0.0, 8.0, 1.0 / FPS, false);
		}
		TestEqual(TEXT("Returns to idle distance"), Distance, 0.0);
		TestEqual(TEXT("Returns to idle FOV"), FOV, 0.0);
	}
	TestEqual(TEXT("No second smoothing on a clear pullback"), ResolveLensDistance(300.0, 300.0, 320.0, 10.0, 0.01), 320.0);
	TestEqual(TEXT("Wall limits moving camera immediately"), ResolveLensDistance(320.0, 320.0, 175.0, 10.0, 0.01), 175.0);
	const double Reopening = ResolveLensDistance(175.0, 320.0, 360.0, 10.0, 0.01);
	TestTrue(TEXT("Recovery remains gradual after the wall clears"), Reopening > 175.0 && Reopening < 360.0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSignalCameraDitherTest, "Signal.Camera.Orbit.Dithering",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSignalCameraDitherTest::RunTest(const FString& Parameters)
{
	using namespace SignalCamera;
	TestEqual(TEXT("Instant fade"), DitherOpacity(1.0f, 0.15f, 0.0f, 0.0), 0.15f);
	TestEqual(TEXT("Paused"), DitherOpacity(0.5f, 1.0f, 4.0f, 0.0), 0.5f);
	TestEqual(TEXT("No overshoot on a long frame"), DitherOpacity(0.5f, 0.15f, 4.0f, 1.0), 0.15f);
	for (const int32 FPS : {30, 60, 120})
	{
		float Value = 1.0f;
		for (int32 Step = 0; Step < FPS / 10; ++Step)
		{
			Value = DitherOpacity(Value, 0.15f, 4.0f, 1.0 / FPS);
		}
		TestNearlyEqual(TEXT("Opacity after 100 ms"), Value, 0.6f, 1e-5f);
		Value = DitherOpacity(Value, 1.0f, 4.0f, 0.05);
		TestNearlyEqual(TEXT("Reversal continues from current opacity"), Value, 0.8f, 1e-5f);
		TestEqual(TEXT("Fully restored"), DitherOpacity(Value, 1.0f, 4.0f, 0.1), 1.0f);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSignalCameraShoulderTest, "Signal.Camera.Orbit.Shoulder",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSignalCameraShoulderTest::RunTest(const FString& Parameters)
{
	SignalCamera::FShoulderBlend Blend;
	TestEqual(TEXT("First frame seeds the authored side"), Blend.Advance(45.0, 0.25, 0.0, true), 45.0);
	TestEqual(TEXT("Swap crosses centre"), Blend.Advance(-45.0, 0.25, 0.125, false), 0.0);
	TestEqual(TEXT("Interrupted swap starts from current side"), Blend.Advance(45.0, 0.25, 0.0, false), 0.0);
	TestEqual(TEXT("Halfway back"), Blend.Advance(45.0, 0.25, 0.125, false), 22.5);
	TestEqual(TEXT("Original side restored"), Blend.Advance(45.0, 0.25, 0.125, false), 45.0);
	TestEqual(TEXT("Cut seeds the new target"), Blend.Advance(-45.0, 0.25, 0.0, true), -45.0);
	TestEqual(TEXT("Zero duration snaps"), Blend.Advance(45.0, 0.0, 0.0, false), 45.0);
	return true;
}
#endif
