#include "TankVerb.h"

#include <cstring>

TankVerb::TankVerb() : mCurrentNumDelays(NUM_DELAYS),
					   mMaxDelayNumber(NUM_DELAYS),
					   mMaxRoomSize(MAX_DELAY_LENGTH),
					   mCurrentRoomSize(MAX_DELAY_LENGTH)
{
	setLength(MAX_DELAY_LENGTH);
}

void TankVerb::setNumDelays(unsigned int num_delays)
{
	if (num_delays > mMaxDelayNumber)
	{
		return;
	}

	mCurrentNumDelays = num_delays;
}

void TankVerb::setCutoff(float cutoffFrequency)
{
	for (auto &delay : mDelays)
	{
		delay.setCutoff(cutoffFrequency);
	}
}

void TankVerb::setLength(unsigned length)
{
	if (length >= mMaxRoomSize)
	{
		length = mMaxRoomSize - 1;
	}

	mCurrentRoomSize = length;

	const unsigned scaleFactor = mMaxDelayNumber > 1u ? (length - mMinLength) / (mMaxDelayNumber - 1u) : 1u;
	for (int i = 0; i < mMaxDelayNumber; ++i)
	{
		mDelays[i].setLength(mCurrentRoomSize - i * scaleFactor);
	}
}

void TankVerb::setGain(float gain)
{
	for (unsigned int i = 0u; i < mMaxDelayNumber; ++i)
	{
		mDelays[i].setGain(gain);
	}
}

void TankVerb::setSpread(float spread)
{
	if (spread > 1.0)
		spread = 1.0;
	if (spread < 0.0)
		spread = 0.0;

	mMinLength = spread * mCurrentRoomSize;
}

void TankVerb::update(const float *const input, float *output, unsigned count)
{
	if (input == nullptr || output == nullptr || count != AUDIO_BLOCK_SIZE)
	{
		return;
	}

	memset(output, 0.f, AUDIO_BLOCK_SIZE * sizeof(float));
	const float denominator = 1.f / static_cast<float>(mCurrentNumDelays);
	for (size_t d = 0; d < mCurrentNumDelays; ++d)
	{
		mDelays[d].update(input, tmp, AUDIO_BLOCK_SIZE);

		for (size_t i = 0; i < AUDIO_BLOCK_SIZE; ++i)
		{
			output[i] += 1.25f * tmp[i] * denominator;
		}
	}
}
