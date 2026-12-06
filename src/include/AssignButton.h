#pragma once
#include "api/Common.h"
#include <Arduino.h>
#include <DspCommon.h>
#include <algorithm>

namespace bird{
// A special button used to learn knob assignment and remap foot pedal range read by ADC to full <0, 1> range

class AssignButton
{
public:
	enum class ButtonState {RELEASED, LEARN_KNOB, LEARN_RANGE};

	// learnRangeWaitMs: how long the button has to be held to switch to learning the pedal range
	AssignButton(int pin, int mode, unsigned long learnRangeWaitMs = 500)
	{
		mPin = pin;
		mLearnRangeWaitMs = learnRangeWaitMs;
		pinMode(pin, mode);
	}

	float update(float footPedalADCReadout)
	{
		const bool pressed = digitalRead(mPin) == HIGH;
		if(pressed)
		{
			if(mLastState == ButtonState::RELEASED)
			{
				mMillissSinceFirstPress = millis();
				mLastState = ButtonState::LEARN_KNOB;
				return remapFootPedal(footPedalADCReadout);
			}

			if(mLastState == ButtonState::LEARN_KNOB && millis() - mMillissSinceFirstPress > mLearnRangeWaitMs)
			{
				mLastState = ButtonState::LEARN_RANGE;
				// Start from an empty range so the learned one can be narrower than <0, 1>
				mPedalMin = 1.f;
				mPedalMax = 0.f;
				footPedalRangeMapped = true;
				updatePedalRange(footPedalADCReadout);
				return remapFootPedal(footPedalADCReadout);
			}
			
			if(mLastState == ButtonState::LEARN_RANGE)
			{
				updatePedalRange(footPedalADCReadout);
				return remapFootPedal(footPedalADCReadout);
			}

		}
		else {
			mMillissSinceFirstPress = 0;
			mLastState = ButtonState::RELEASED;
		}
		return remapFootPedal(footPedalADCReadout);
	}

	ButtonState getState()
	{
		return mLastState;
	}

	float remapFootPedal(float pedalReadout)
	{
		// A range this narrow (pedal barely moved while learning) can't be remapped without
		// dividing by ~0, so the raw readout is used until a usable range is learned
		if(footPedalRangeMapped && mPedalMax - mPedalMin >= kMinPedalRange) {
			const float remapped = remap(pedalReadout, mPedalMin, mPedalMax, 0.f, 1.f);
			return std::clamp(remapped, 0.f, 1.f);
		}

		return pedalReadout;
	}

	// Forgets the learned pedal range; the raw readout is used until a new one is learned
	void reset()
	{
		mMillissSinceFirstPress = 0;
		footPedalRangeMapped = false;
		mPedalMin = 0.f;
		mPedalMax = 1.f;
	}

private:
	void updatePedalRange(float footPedalADCReadout)
	{
		if(footPedalADCReadout > mPedalMax)
		{
			mPedalMax = footPedalADCReadout;
		}

		if(footPedalADCReadout < mPedalMin)
		{
			mPedalMin = footPedalADCReadout;
		}
	}

	static constexpr float kMinPedalRange = 0.05f; // smallest learned range (in <0, 1>) that gets remapped

	int mPin;
	ButtonState mLastState = ButtonState::RELEASED;
	unsigned long mLearnRangeWaitMs; // if the button is held this long, the mode gets switched to learning pedal range
	float mPedalMin = 0.f;
	float mPedalMax = 1.f;
	unsigned long mMillissSinceFirstPress = 0;
	bool footPedalRangeMapped = false;
};
}