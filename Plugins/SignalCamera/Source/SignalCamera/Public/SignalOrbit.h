#pragma once

#include <cmath>

namespace SignalCamera
{
	// Distances are measured along the full pivot-to-lens segment, including shoulder offset.
	inline double SafeDistance(double Requested, bool bBlocked, bool bStartPenetrating, double HitTime, double Clearance)
	{
		if (bStartPenetrating || Requested <= 0.0)
		{
			return 0.0;
		}
		if (!bBlocked)
		{
			return Requested;
		}
		// HitTime already describes the swept sphere centre. Do not subtract the radius again.
		const double Safe = Requested * HitTime - Clearance;
		return Safe < 0.0 ? 0.0 : (Safe > Requested ? Requested : Safe);
	}

	inline double RecoverDistance(double Previous, double Safe, double Rate, double Seconds)
	{
		if (Safe <= Previous || Rate <= 0.0)
		{
			return Safe;
		}
		return Safe - (Safe - Previous) * std::exp(-Rate * Seconds);
	}

	// Only a previously compressed camera needs collision recovery. An unobstructed
	// pullback has already been smoothed by the speed effect.
	inline double ResolveLensDistance(double Previous, double PreviousRequested, double Safe, double Rate, double Seconds)
	{
		return Previous >= PreviousRequested ? Safe : RecoverDistance(Previous, Safe, Rate, Seconds);
	}

	inline double SpeedWeight(double Speed, double Minimum, double Full)
	{
		if (Speed <= 0.0 || Speed < Minimum)
		{
			return 0.0;
		}
		// Equal or inverted thresholds give a single switch at the minimum.
		return Speed >= Full ? 1.0 : (Speed - Minimum) / (Full - Minimum);
	}

	inline double SpeedOffset(double Previous, double Target, double Rate, double Seconds, bool bReset)
	{
		if (bReset || Rate <= 0.0)
		{
			return Target;
		}
		const double Remaining = (Previous - Target) * std::exp(-Rate * Seconds);
		return std::abs(Remaining) < 0.0001 ? Target : Target + Remaining;
	}

	// A constant opacity rate keeps fades reversible without restarting a timer.
	inline float DitherOpacity(float Current, float Target, float Rate, double Seconds)
	{
		if (Rate <= 0.0f)
		{
			return Target;
		}
		const float Step = static_cast<float>(Rate * Seconds);
		if (std::abs(Target - Current) <= Step)
		{
			return Target;
		}
		return Current < Target ? Current + Step : Current - Step;
	}

	struct FShoulderBlend
	{
		double Current = 0.0;
		double Start = 0.0;
		double Target = 0.0;
		double Elapsed = 0.0;

		double Advance(double Desired, double Duration, double Seconds, bool bReset)
		{
			if (bReset || Duration <= 0.0)
			{
				Current = Start = Target = Desired;
				Elapsed = 0.0;
				return Current;
			}
			if (Target != Desired)
			{
				Start = Current;
				Target = Desired;
				Elapsed = 0.0;
			}
			Elapsed += Seconds;
			const double Alpha = Elapsed >= Duration ? 1.0 : Elapsed / Duration;
			Current = Start + (Target - Start) * Alpha * Alpha * (3.0 - 2.0 * Alpha);
			return Current;
		}
	};
}
