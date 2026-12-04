#include "TankVerb.h"

#include <cstring>

TankVerb::TankVerb() : mCurrentNumDelays(NUM_DELAYS),
					   mMaxDelayNumber(NUM_DELAYS),
					   mMaxRoomSize(0),
					   mCurrentRoomSize(0)
{
}

bool TankVerb::init(float *memory, size_t samplesPerDelay)
{
	for (size_t i = 0; i < mDelays.size(); ++i)
	{
		if (!mDelays[i].init(memory + i * samplesPerDelay, samplesPerDelay))
		{
			return false;
		}
	}

	mMaxRoomSize = samplesPerDelay;
	setLength(samplesPerDelay);
	return true;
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
	if (mMaxRoomSize == 0)
	{
		return; // not initialised yet
	}

	if (length >= mMaxRoomSize)
	{
		length = mMaxRoomSize - 1;
	}
	mCurrentRoomSize = length;
	updateLengths();
}

void TankVerb::updateLengths()
{
	if (mMaxRoomSize == 0)
	{
		return; // not initialised yet
	}

	const float room = static_cast<float>(mCurrentRoomSize);
	const float minLength = mSpread * room;
	const float step = mMaxDelayNumber > 1u ? (room - minLength) / static_cast<float>(mMaxDelayNumber - 1u) : 0.f;
	for (unsigned int i = 0u; i < mMaxDelayNumber; ++i)
	{
		mDelays[i].setLength(room - static_cast<float>(i) * step);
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
	if (spread > 0.95)
		spread = 1.0;
	if (spread < 0.0)
		spread = 0.0;

	mSpread = spread;
	updateLengths();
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
			output[i] += tmp[i] * denominator;
		}
	}
}
