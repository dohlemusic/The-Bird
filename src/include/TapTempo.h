#pragma once
#include <Arduino.h>

namespace bird
{
// Momentary tap tempo switch. Call update() regularly; the interval between
// calls doubles as debounce and sets the timing resolution.
// The tempo is the average of the last few tap intervals. A pause longer than
// the timeout starts a new tap sequence instead of producing a huge interval.
class TapTempo
{
public:
	TapTempo(int pin, int mode, unsigned long timeoutMs = 2000)
	{
		mPin = pin;
		mTimeoutMs = timeoutMs;
		pinMode(pin, mode);
	}

	void update()
	{
		const bool pressed = digitalRead(mPin) == HIGH;
		const bool justPressed = pressed && !mLastState;
		mLastState = pressed;
		mNewTempo = false;

		if(!justPressed)
		{
			return;
		}

		const unsigned long now = millis();
		const unsigned long interval = now - mLastTapMs;
		mLastTapMs = now;

		if(!mHasTapped || interval > mTimeoutMs)
		{
			// First tap of a new sequence: nothing to measure yet
			mHasTapped = true;
			mNumIntervals = 0;
			return;
		}

		mIntervals[mNextInterval] = interval;
		mNextInterval = (mNextInterval + 1) % MAX_INTERVALS;
		if(mNumIntervals < MAX_INTERVALS)
		{
			++mNumIntervals;
		}

		unsigned long sum = 0;
		for(int i = 0; i < mNumIntervals; ++i)
		{
			// The mNumIntervals most recent entries, walking back from the newest
			sum += mIntervals[(mNextInterval - 1 - i + MAX_INTERVALS) % MAX_INTERVALS];
		}
		mIntervalMs = sum / mNumIntervals;
		mNewTempo = true;
	}

	// True only for the update() in which a tap produced a new tempo
	bool hasNewTempo()
	{
		return mNewTempo;
	}

	// Averaged time between taps in milliseconds
	unsigned long getIntervalMs()
	{
		return mIntervalMs;
	}

private:
	static constexpr int MAX_INTERVALS = 4;

	int mPin;
	unsigned long mTimeoutMs;
	bool mLastState = false;
	bool mHasTapped = false;
	bool mNewTempo = false;
	unsigned long mLastTapMs = 0;
	unsigned long mIntervals[MAX_INTERVALS] = {0};
	int mNumIntervals = 0;
	int mNextInterval = 0;
	unsigned long mIntervalMs = 0;
};

} // namespace bird
