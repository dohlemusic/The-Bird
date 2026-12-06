#pragma once
#include <cmath>

namespace bird
{
// Cleans up a potentiometer reading in <0, 1> before it drives a sensitive
// parameter (e.g. a delay length of 100k+ samples, where 0.1% of ADC noise is
// already an audible pitch wobble).
// A one-pole low pass averages the noise down, then a dead band keeps the
// output perfectly still until the knob is actually turned.
class KnobSmoother
{
public:
	// smoothing: low pass coefficient per update() in (0, 1], lower is smoother
	// deadband: how far the smoothed value must move before the output follows
	KnobSmoother(float smoothing = 0.1f, float deadband = 0.015f)
		: mSmoothing(smoothing), mDeadband(deadband)
	{
	}

	float update(float value)
	{
		if(!mInitialised)
		{
			mSmoothed = mOutput = value;
			mInitialised = true;
			return mOutput;
		}

		mSmoothed += (value - mSmoothed) * mSmoothing;

		// Follow only the part of the movement beyond the dead band, so the
		// output glides along with the knob instead of jumping in steps
		const float diff = mSmoothed - mOutput;
		if(fabsf(diff) > mDeadband)
		{
			mOutput += diff > 0.f ? diff - mDeadband : diff + mDeadband;
		}
		return mOutput;
	}

	float get() const
	{
		return mOutput;
	}

private:
	float mSmoothing;
	float mDeadband;
	float mSmoothed = 0.f;
	float mOutput = 0.f;
	bool mInitialised = false;
};

} // namespace bird
