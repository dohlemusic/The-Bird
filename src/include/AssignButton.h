#pragma once
#include <Arduino.h>

namespace bird
{
// Momentary push button that reports each press once (rising edge),
// no matter how long it is held. Call update() regularly; the interval
// between calls doubles as debounce.
class AssignButton
{
public:
	AssignButton(int pin, int mode)
	{
		mPin = pin;
		pinMode(pin, mode);
	}

	void update()
	{
		const bool pressed = digitalRead(mPin) == HIGH;
		mJustPressed = pressed && !mLastState;
		mLastState = pressed;
	}

	// True only for the update() in which the button went down
	bool wasPressed()
	{
		return mJustPressed;
	}

	bool getState()
	{
		return mLastState;
	}

private:
	int mPin;
	bool mLastState = false;
	bool mJustPressed = false;
};

} // namespace bird
